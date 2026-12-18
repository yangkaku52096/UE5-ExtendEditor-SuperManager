#include "ContentBrowser/ContentBrowserMenuExtension.h"

#include "AssetActions/AssetCleanupService.h"
#include "ContentBrowserModule.h"
#include "CustomStyle/SuperManagerStyle.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/MultiBox/MultiBoxExtender.h"
#include "SlateWidgets/AdvanceDeletionTab.h"

#define LOCTEXT_NAMESPACE "FSuperManagerModule"

void FContentBrowserMenuExtension::Register()
{
	FContentBrowserModule&					  ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
	FContentBrowserMenuExtender_SelectedPaths Extender = FContentBrowserMenuExtender_SelectedPaths::CreateSP(
		this, &FContentBrowserMenuExtension::ExtendMenu
	);
	CBMenuExtenderHandle = Extender.GetHandle();
	ContentBrowserModule.GetAllPathViewContextMenuExtenders().Add(MoveTemp(Extender));
}

void FContentBrowserMenuExtension::Unregister()
{
	if (FContentBrowserModule* ContentBrowserModule = FModuleManager::GetModulePtr<FContentBrowserModule>(TEXT("ContentBrowser")))
	{
		ContentBrowserModule->GetAllPathViewContextMenuExtenders().RemoveAll(
			[this](const FContentBrowserMenuExtender_SelectedPaths& Extender) {
				return Extender.GetHandle() == CBMenuExtenderHandle;
			}
		);
	}
	CBMenuExtenderHandle.Reset();
}

TSharedRef<FExtender> FContentBrowserMenuExtension::ExtendMenu(const TArray<FString>& SelectedPaths)
{
	TSharedRef<FExtender> MenuExtender = MakeShared<FExtender>();
	if (!SelectedPaths.IsEmpty())
	{
		// Bind the folder snapshot to this menu, independent of later selections.
		MenuExtender->AddMenuExtension(
			TEXT("Delete"),
			EExtensionHook::After,
			nullptr,
			FMenuExtensionDelegate::CreateSP(this, &FContentBrowserMenuExtension::AddEntries, SelectedPaths)
		);
	}
	return MenuExtender;
}

void FContentBrowserMenuExtension::AddEntries(FMenuBuilder& MenuBuilder, TArray<FString> SelectedPaths)
{
	const FUIAction DeleteUnusedAssetsAction(FExecuteAction::CreateStatic(&FAssetCleanupService::DeleteUnusedAssets, SelectedPaths));

	MenuBuilder.AddMenuEntry(
		LOCTEXT("DeleteUnusedAssetsLabel", "Delete Unused Assets"),
		LOCTEXT("DeleteUnusedAssetsTooltip", "Fix redirectors in the selected folders, then find unused assets for deletion."),
		FSuperManagerStyle::GetIcon(TEXT("SuperManager.DeleteUnusedAssets")),
		DeleteUnusedAssetsAction
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("DeleteEmptyFoldersLabel", "Delete Empty Folders"),
		LOCTEXT("DeleteEmptyFoldersTooltip", "Fix redirectors in the selected folders, then delete empty subfolders."),
		FSuperManagerStyle::GetIcon(TEXT("SuperManager.DeleteEmptyFolders")),
		FUIAction(FExecuteAction::CreateStatic(&FAssetCleanupService::DeleteEmptyFolders, SelectedPaths))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("AdvanceDeletionTabLabel", "Advance Deletion"),
		LOCTEXT("AdvanceDeletionTabTooltip", "Open the Advance Deletion tab."),
		FSuperManagerStyle::GetIcon(TEXT("SuperManager.AdvanceDeletion")),
		FUIAction(FExecuteAction::CreateSP(Tab, &FAdvanceDeletionTab::Open, SelectedPaths))
	);
}

#undef LOCTEXT_NAMESPACE
