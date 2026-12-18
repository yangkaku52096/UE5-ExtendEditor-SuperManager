#pragma once

#include "CoreMinimal.h"

class FSpawnTabArgs;
class SAdvanceDeletionTab;
class SDockTab;

class FAdvanceDeletionTab : public TSharedFromThis<FAdvanceDeletionTab>
{
public:
	void Register();
	void Unregister();
	void Open(TArray<FString> FolderPaths);

private:
	TSharedRef<SDockTab>		  SpawnTab(const FSpawnTabArgs& SpawnTabArgs);
	const FName					  AssetCleanupTabId = TEXT("AdvanceDeletion");
	TWeakPtr<SAdvanceDeletionTab> AdvanceDeletionWidget;
};
