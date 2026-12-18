#pragma once

#include "CoreMinimal.h"

class FAdvanceDeletionTab;
class FExtender;
class FMenuBuilder;

class FContentBrowserMenuExtension : public TSharedFromThis<FContentBrowserMenuExtension>
{
public:
	explicit FContentBrowserMenuExtension(TSharedRef<FAdvanceDeletionTab> InTab)
		: Tab(InTab) {}
	void Register();
	void Unregister();

private:
	TSharedRef<FExtender> ExtendMenu(const TArray<FString>& SelectedPaths);
	void				  AddEntries(FMenuBuilder& MenuBuilder, TArray<FString> SelectedPaths);

	TSharedRef<FAdvanceDeletionTab> Tab;
	FDelegateHandle					CBMenuExtenderHandle;
};
