// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"
#include "Templates/SharedPointer.h"

class FActorSelectionLockUI;
class FAdvanceDeletionTab;
class FContentBrowserMenuExtension;

class FSuperManagerModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	TSharedPtr<FAdvanceDeletionTab>			 AdvanceDeletionTab;
	TSharedPtr<FContentBrowserMenuExtension> ContentBrowserMenu;
	TSharedPtr<FActorSelectionLockUI>		 SelectionLock;
};
