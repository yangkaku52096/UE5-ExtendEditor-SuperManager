#include "SlateWidgets/AdvanceDeletionTab.h"

#include "AssetActions/AssetCleanupService.h"
#include "Framework/Docking/TabManager.h"
#include "SlateWidgets/AdvanceDeletionWidget.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "FSuperManagerModule"

void FAdvanceDeletionTab::Register()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
								AssetCleanupTabId,
								FOnSpawnTab::CreateSP(this, &FAdvanceDeletionTab::SpawnTab)
	)
		.SetDisplayName(LOCTEXT("AdvanceDeletionTabLabel", "Advance Deletion"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);
}

TSharedRef<SDockTab> FAdvanceDeletionTab::SpawnTab(const FSpawnTabArgs& /*SpawnTabArgs*/)
{
	const TSharedRef<SAdvanceDeletionTab> Widget = SNew(SAdvanceDeletionTab);
	AdvanceDeletionWidget = Widget;

	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		.Label(LOCTEXT("AdvanceDeletionTabLabel", "Advance Deletion"))
			[Widget];
}

void FAdvanceDeletionTab::Unregister()
{
	const TSharedRef<FGlobalTabmanager>& TabManager = FGlobalTabmanager::Get();
	TabManager->UnregisterNomadTabSpawner(AssetCleanupTabId);
	if (TSharedPtr<SDockTab> AssetCleanupTab = TabManager->FindExistingLiveTab(AssetCleanupTabId))
	{
		AssetCleanupTab->RequestCloseTab();
	}
	AdvanceDeletionWidget.Reset();
}

void FAdvanceDeletionTab::Open(TArray<FString> FolderPaths)
{
	TArray<TSharedPtr<FAssetData>> Assets;
	if (!FAssetCleanupService::GetAssetDataUnderFolders(FolderPaths, false, Assets))
	{
		return;
	}

	FGlobalTabmanager::Get()->TryInvokeTab(AssetCleanupTabId);
	if (const TSharedPtr<SAdvanceDeletionTab> Widget = AdvanceDeletionWidget.Pin())
	{
		Widget->SetAssetsForFolders(MoveTemp(Assets), MoveTemp(FolderPaths));
	}
}

#undef LOCTEXT_NAMESPACE
