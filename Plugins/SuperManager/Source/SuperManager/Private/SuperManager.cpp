// Copyright Epic Games, Inc. All Rights Reserved.

#include "SuperManager.h"

#include "ActorSelectionLock/ActorSelectionLockUI.h"
#include "ContentBrowser/ContentBrowserMenuExtension.h"
#include "CustomStyle/SuperManagerStyle.h"
#include "SlateWidgets/AdvanceDeletionTab.h"

void FSuperManagerModule::StartupModule()
{
	FSuperManagerStyle::InitializeIcons();

	AdvanceDeletionTab = MakeShared<FAdvanceDeletionTab>();
	AdvanceDeletionTab->Register();

	ContentBrowserMenu = MakeShared<FContentBrowserMenuExtension>(AdvanceDeletionTab.ToSharedRef());
	ContentBrowserMenu->Register();

	if (!IsRunningCommandlet())
	{
		SelectionLock = MakeShared<FActorSelectionLockUI>();
		SelectionLock->Register();
	}
}

void FSuperManagerModule::ShutdownModule()
{
	if (SelectionLock)
	{
		SelectionLock->Unregister();
		SelectionLock.Reset();
	}
	ContentBrowserMenu->Unregister();
	ContentBrowserMenu.Reset();
	AdvanceDeletionTab->Unregister();
	AdvanceDeletionTab.Reset();
	FSuperManagerStyle::ShutDown();
}

IMPLEMENT_MODULE(FSuperManagerModule, SuperManager)
