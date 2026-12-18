#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"

struct FARFilter;

class FAssetCleanupService
{
public:
	static void					 DeleteUnusedAssets(TArray<FString> FolderPaths);
	static void					 DeleteEmptyFolders(TArray<FString> FolderPaths);
	static bool					 GetAssetDataUnderFolders(const TArray<FString>& FolderPaths, bool bFixUpRedirectors, TArray<TSharedPtr<FAssetData>>& OutAssets);
	static bool					 DeleteSingleAssetForAssetList(const FAssetData& AssetDataToDelete);
	static TSet<FSoftObjectPath> DeleteAssetsForAssetList(const TArray<FAssetData>& AssetsToDelete);
	static void					 SyncAssetInContentBrowser(const FAssetData& AssetData);

private:
	static bool QueryFolderAssets(const TArray<FString>& FolderPaths, bool bFixUpRedirectors, TArray<FAssetData>& OutAssets);
	static bool FixUpFolderRedirectors(const FARFilter& FolderFilter);
};
