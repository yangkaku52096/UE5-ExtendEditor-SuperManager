#include "AssetActions/AssetCleanupService.h"

#include "AssetActions/UnusedAssetFilter.h"
#include "AssetRegistry/ARFilter.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetToolsModule.h"
#include "ContentBrowserModule.h"
#include "DebugHeader.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "IContentBrowserSingleton.h"
#include "Misc/MessageDialog.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ObjectTools.h"
#include "UObject/ObjectRedirector.h"

#define LOCTEXT_NAMESPACE "FSuperManagerModule"

#pragma region FolderCleanup

void FAssetCleanupService::DeleteUnusedAssets(TArray<FString> FolderPaths)
{
	TArray<FAssetData> Assets;
	if (!QueryFolderAssets(FolderPaths, true, Assets))
	{
		return;
	}
	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	if (Assets.IsEmpty())
	{
		DebugHelper::ShowMsgDialog(EAppMsgType::Ok, TEXT("No assets found in the selected folders."), false);
		return;
	}

	TArray<UObject*> AssetsToDelete;
	TArray<FString>	 FailedAssetPaths;
	for (const FAssetData& AssetData : Assets)
	{
		if (!SuperManager::IsUnusedAssetCandidate(AssetData, AssetRegistry))
		{
			continue;
		}

		if (UObject* Asset = AssetData.GetAsset())
		{
			AssetsToDelete.Add(Asset);
		}
		else
		{
			FailedAssetPaths.Add(AssetData.GetObjectPathString());
		}
	}

	if (!AssetsToDelete.IsEmpty())
	{
		const int32 DeletedCount = ObjectTools::DeleteObjects(AssetsToDelete, true);
		if (DeletedCount > 0)
		{
			DebugHelper::ShowNotifyInfo(FString::Printf(TEXT("Deleted %d asset(s)."), DeletedCount));
		}
	}
	else if (FailedAssetPaths.IsEmpty())
	{
		DebugHelper::ShowNotifyInfo(TEXT("No assets in the selected folders were eligible for deletion."));
	}

	if (!FailedAssetPaths.IsEmpty())
	{
		DebugHelper::ShowMsgDialog(EAppMsgType::Ok, FString::Printf(TEXT("Could not load these assets for deletion:\n\n%s"), *FString::Join(FailedAssetPaths, TEXT("\n"))));
	}
}

void FAssetCleanupService::DeleteEmptyFolders(TArray<FString> FolderPaths)
{
	IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	if (AssetRegistry.IsGathering())
	{
		DebugHelper::ShowMsgDialog(EAppMsgType::Ok, TEXT("Asset discovery is still running. Try again when it finishes."), false);
		return;
	}

	IPlatformFile& PlatformFile = IPlatformFile::GetPlatformPhysical();
	auto		   IsSafeDirectory = [&PlatformFile](const FString& Directory) {
		  // A folder or any of its parents may be a junction or symbolic link.
		  for (FString Path = Directory; !Path.IsEmpty(); Path = FPaths::GetPath(Path))
		  {
			  if (PlatformFile.IsSymlink(*Path) != ESymlinkResult::NonSymlink)
			  {
				  return false;
			  }
		  }
		  return PlatformFile.DirectoryExists(*Directory);
	};

	const IAssetTools& AssetTools = FAssetToolsModule::GetModule().Get();
	FARFilter		   FolderFilter;
	FolderFilter.bRecursivePaths = true;
	TSet<FString> SelectedDirectories;
	for (const FString& SelectedPath : FolderPaths)
	{
		FString Directory;
		if (AssetTools.AllPassWritableFolderFilter({ SelectedPath })
			&& FPackageName::TryConvertLongPackageNameToFilename(SelectedPath / TEXT("/"), Directory))
		{
			Directory = FPaths::ConvertRelativePathToFull(Directory);
			FPaths::NormalizeDirectoryName(Directory);
			if (IsSafeDirectory(Directory))
			{
				FolderFilter.PackagePaths.Emplace(*SelectedPath);
				SelectedDirectories.Add(MoveTemp(Directory));
			}
		}
	}

	if (SelectedDirectories.IsEmpty())
	{
		DebugHelper::ShowNotifyInfo(TEXT("No selected folders could be scanned."));
		return;
	}

	if (FMessageDialog::Open(EAppMsgType::YesNo, EAppReturnType::No, LOCTEXT("ConfirmDeleteEmptyFolders", "Fix redirectors in the selected folders, then delete empty subfolders? Fixing redirectors may save packages that reference them.")) != EAppReturnType::Yes)
	{
		return;
	}

	if (!FixUpFolderRedirectors(FolderFilter))
	{
		return;
	}

	// This operation keeps the selected folders, even when they overlap.
	TSet<FString>	VisitedDirectories = SelectedDirectories;
	TArray<FString> Directories = SelectedDirectories.Array();
	for (int32 Index = 0; Index < Directories.Num(); ++Index)
	{
		const FString Directory = Directories[Index];
		PlatformFile.IterateDirectory(*Directory, [&PlatformFile, &VisitedDirectories, &Directories](const TCHAR* Path, bool bIsDirectory) {
			if (bIsDirectory && PlatformFile.IsSymlink(Path) == ESymlinkResult::NonSymlink)
			{
				FString ChildDirectory(Path);
				FPaths::NormalizeDirectoryName(ChildDirectory);
				if (!VisitedDirectories.Contains(ChildDirectory))
				{
					VisitedDirectories.Add(ChildDirectory);
					Directories.Add(MoveTemp(ChildDirectory));
				}
			}
			return true;
		});
	}

	Directories.RemoveAll([&SelectedDirectories](const FString& Directory) {
		return SelectedDirectories.Contains(Directory);
	});
	if (Directories.IsEmpty())
	{
		DebugHelper::ShowNotifyInfo(TEXT("No subfolders found in the selected folders."));
		return;
	}

	// Process children first so a parent that becomes empty can also be removed.
	Directories.Sort([](const FString& Left, const FString& Right) { return Left.Len() > Right.Len(); });
	int32 DeletedCount = 0;
	for (const FString& Directory : Directories)
	{
		FString PackagePath;
		if (IsSafeDirectory(Directory)
			&& FPackageName::TryConvertFilenameToLongPackageName(Directory, PackagePath)
			&& AssetTools.AllPassWritableFolderFilter({ PackagePath })
			&& !AssetRegistry.HasAssets(FName(*PackagePath), true)
			&& PlatformFile.DeleteDirectory(*Directory))
		{
			// DeleteDirectory is non-recursive and fails when any file or subfolder remains.
			AssetRegistry.RemovePath(PackagePath);
			++DeletedCount;
		}
	}

	DebugHelper::ShowNotifyInfo(FString::Printf(TEXT("Deleted %d empty folder(s)."), DeletedCount));
}

#pragma endregion

#pragma region FolderQueries

bool FAssetCleanupService::QueryFolderAssets(const TArray<FString>& FolderPaths, bool bFixUpRedirectors, TArray<FAssetData>& OutAssets)
{
	if (FolderPaths.IsEmpty())
	{
		return false;
	}

	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	if (AssetRegistry.IsGathering())
	{
		DebugHelper::ShowMsgDialog(EAppMsgType::Ok, TEXT("Asset discovery is still running. Try again when it finishes."), false);
		return false;
	}

	FARFilter FolderFilter;
	FolderFilter.bRecursivePaths = true;
	for (const FString& FolderPath : FolderPaths)
	{
		FolderFilter.PackagePaths.Emplace(*FolderPath);
	}

	if (bFixUpRedirectors && !FixUpFolderRedirectors(FolderFilter))
	{
		return false;
	}

	if (!AssetRegistry.GetAssets(FolderFilter, OutAssets))
	{
		DebugHelper::ShowMsgDialog(EAppMsgType::Ok, TEXT("Could not query assets in the selected folders."));
		return false;
	}

	return true;
}

bool FAssetCleanupService::FixUpFolderRedirectors(const FARFilter& FolderFilter)
{
	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	FARFilter			  RedirectorFilter = FolderFilter;
	RedirectorFilter.ClassPaths.Add(UObjectRedirector::StaticClass()->GetClassPathName());

	TArray<FAssetData> RedirectorAssets;
	if (!AssetRegistry.GetAssets(RedirectorFilter, RedirectorAssets))
	{
		DebugHelper::ShowMsgDialog(EAppMsgType::Ok, TEXT("Could not query redirectors in the selected folders."));
		return false;
	}

	TArray<UObjectRedirector*> Redirectors;
	for (const FAssetData& RedirectorAsset : RedirectorAssets)
	{
		if (UObjectRedirector* Redirector = Cast<UObjectRedirector>(RedirectorAsset.GetAsset()))
		{
			Redirectors.Add(Redirector);
		}
	}

	if (!Redirectors.IsEmpty())
	{
		FAssetToolsModule::GetModule().Get().FixupReferencers(
			Redirectors, true, ERedirectFixupMode::PromptForDeletingRedirectors
		);
	}
	return true;
}

#pragma endregion

#pragma region ProcessDataForAdvanceDeletionTab

bool FAssetCleanupService::DeleteSingleAssetForAssetList(const FAssetData& AssetDataToDelete)
{
	const int32 DeletedCount = ObjectTools::DeleteAssets({ AssetDataToDelete }, true);
	return DeletedCount > 0
		&& !IAssetRegistry::GetChecked().GetAssetByObjectPath(AssetDataToDelete.GetSoftObjectPath()).IsValid();
}

TSet<FSoftObjectPath> FAssetCleanupService::DeleteAssetsForAssetList(const TArray<FAssetData>& AssetsToDelete)
{
	if (AssetsToDelete.IsEmpty() || ObjectTools::DeleteAssets(AssetsToDelete, true) == 0)
	{
		return {};
	}

	// The confirmation dialog can delete only part of the requested batch.
	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	TSet<FSoftObjectPath> DeletedAssetPaths;
	for (const FAssetData& AssetData : AssetsToDelete)
	{
		const FSoftObjectPath AssetPath = AssetData.GetSoftObjectPath();
		if (!AssetRegistry.GetAssetByObjectPath(AssetPath).IsValid())
		{
			DeletedAssetPaths.Add(AssetPath);
		}
	}
	return DeletedAssetPaths;
}

void FAssetCleanupService::SyncAssetInContentBrowser(const FAssetData& AssetData)
{
	FContentBrowserModule& ContentBrowserModule = FModuleManager::GetModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
	ContentBrowserModule.Get().SyncBrowserToAssets({ AssetData });
}

bool FAssetCleanupService::GetAssetDataUnderFolders(const TArray<FString>& FolderPaths, bool bFixUpRedirectors, TArray<TSharedPtr<FAssetData>>& OutAssets)
{
	TArray<FAssetData> Assets;
	if (!QueryFolderAssets(FolderPaths, bFixUpRedirectors, Assets))
	{
		return false;
	}
	OutAssets.Reset(Assets.Num());
	for (FAssetData& Asset : Assets)
	{
		OutAssets.Add(MakeShared<FAssetData>(MoveTemp(Asset)));
	}
	return true;
}

#pragma endregion

#undef LOCTEXT_NAMESPACE
