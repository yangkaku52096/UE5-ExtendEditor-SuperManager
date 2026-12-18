#include "ActorSelectionLock/ActorSelectionLockUI.h"

#include "ActorSelectionLock/ActorSelectionLockSubsystem.h"
#include "ActorTreeItem.h"
#include "DebugHeader.h"
#include "Editor.h"
#include "Framework/Commands/Commands.h"
#include "Framework/Commands/UICommandList.h"
#include "GameFramework/Actor.h"
#include "ISceneOutlinerColumn.h"
#include "LevelEditor.h"
#include "SceneOutlinerModule.h"
#include "SceneOutlinerPublicTypes.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"

#define LOCTEXT_NAMESPACE "SuperManagerSelectionLock"

namespace
{
#pragma region Commands

	class FSelectionLockCommands : public TCommands<FSelectionLockCommands>
	{
	public:
		FSelectionLockCommands()
			: TCommands(TEXT("SuperManagerSelectionLock"), LOCTEXT("Context", "SuperManager Selection Lock"), NAME_None, FAppStyle::GetAppStyleSetName())
		{
		}

		virtual void RegisterCommands() override
		{
			UI_COMMAND(LockSelected, "Lock Selected Actors", "Prevent selection of these actors until unlocked or the map changes.", EUserInterfaceActionType::Button, FInputChord(EModifierKey::Control | EModifierKey::Alt, EKeys::L));
			UI_COMMAND(UnlockAll, "Unlock All Actors", "Clear all SuperManager selection locks in this map.", EUserInterfaceActionType::Button, FInputChord(EModifierKey::Control | EModifierKey::Alt, EKeys::U));
		}

		TSharedPtr<FUICommandInfo> LockSelected;
		TSharedPtr<FUICommandInfo> UnlockAll;
	};

#pragma endregion

#pragma region Outliner

	class FSelectionLockColumn : public ISceneOutlinerColumn
	{
	public:
		explicit FSelectionLockColumn(ISceneOutliner&) {}

		static FName  GetID() { return TEXT("SuperManagerSelectionLock"); }
		virtual FName GetColumnID() override { return GetID(); }

		virtual SHeaderRow::FColumn::FArguments ConstructHeaderRowColumn() override
		{
			return SHeaderRow::Column(GetID())
				.FixedWidth(28.f)
				.HAlignHeader(HAlign_Center)
				.HAlignCell(HAlign_Center)
					[SNew(SImage)
						 .Image(FAppStyle::GetBrush("Level.LockedIcon16x"))
						 .ToolTipText(LOCTEXT("ColumnTooltip", "Actor selection lock (current map session only)"))];
		}

		virtual const TSharedRef<SWidget> ConstructRowWidget(FSceneOutlinerTreeItemRef Item, const STableRow<FSceneOutlinerTreeItemPtr>& Row) override
		{
			const FActorTreeItem* ActorItem = Item->CastTo<FActorTreeItem>();
			if (!ActorItem)
			{
				return SNullWidget::NullWidget;
			}

			// Rows can outlive their actors and the editor subsystem.
			const TWeakObjectPtr<AActor>					   Actor = ActorItem->Actor;
			const TWeakObjectPtr<UActorSelectionLockSubsystem> Locks = UActorSelectionLockSubsystem::Get();
			return SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "NoBorder")
				.ContentPadding(0)
				.IsEnabled_Lambda([Locks, Actor]() { return Locks.IsValid() && Locks->CanLockActor(Actor.Get()); })
				.ToolTipText_Lambda([Locks, Actor]() {
					return Locks.IsValid() && Locks->IsLocked(Actor.Get())
						? LOCTEXT("UnlockActor", "Unlock actor selection")
						: LOCTEXT("LockActor", "Lock actor selection");
				})
				.OnClicked_Lambda([Locks, Actor]() {
					if (Locks.IsValid())
					{
						Locks->ToggleLock(Actor.Get());
					}
					return FReply::Handled();
				})
					[SNew(SImage)
						 .Image_Lambda([Locks, Actor]() {
							 return Locks.IsValid() && Locks->IsLocked(Actor.Get())
								 ? FAppStyle::GetBrush("Level.LockedIcon16x")
								 : FAppStyle::GetBrush("Level.UnlockedIcon16x");
						 })];
		}
	};

#pragma endregion
} // namespace

#pragma region Registration

void FActorSelectionLockUI::Register()
{
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FActorSelectionLockUI::RegisterSelectionLock));
}

void FActorSelectionLockUI::RegisterSelectionLock()
{
	FSelectionLockCommands::Register();
	const FSelectionLockCommands&	 Commands = FSelectionLockCommands::Get();
	FLevelEditorModule&				 LevelEditor = FModuleManager::LoadModuleChecked<FLevelEditorModule>("LevelEditor");
	const TSharedRef<FUICommandList> Actions = LevelEditor.GetGlobalLevelEditorActions();

	Actions->MapAction(Commands.LockSelected, FExecuteAction::CreateLambda([]() {
						   if (UActorSelectionLockSubsystem* Locks = UActorSelectionLockSubsystem::Get())
						   {
							   Locks->LockSelection();
						   }
					   }),
					   FCanExecuteAction::CreateLambda([]() {
						   const UActorSelectionLockSubsystem* Locks = UActorSelectionLockSubsystem::Get();
						   return Locks && Locks->CanLockSelection();
					   }));

	Actions->MapAction(Commands.UnlockAll, FExecuteAction::CreateLambda([]() {
						   if (UActorSelectionLockSubsystem* Locks = UActorSelectionLockSubsystem::Get())
						   {
							   Locks->UnlockAll();
							   DebugHelper::ShowNotifyInfo(TEXT("Cleared all actor selection locks."));
						   }
					   }),
					   FCanExecuteAction::CreateLambda([]() {
						   const UActorSelectionLockSubsystem* Locks = UActorSelectionLockSubsystem::Get();
						   return Locks && !GEditor->PlayWorld && Locks->HasLocks();
					   }));

	FToolMenuOwnerScoped Owner(this);
	for (const FName MenuName : { FName("LevelEditor.ActorContextMenu"), FName("LevelEditor.MainMenu.Select") })
	{
		UToolMenu*		  Menu = UToolMenus::Get()->ExtendMenu(MenuName);
		FToolMenuSection& Section = Menu->FindOrAddSection("SuperManagerSelectionLock", LOCTEXT("Section", "SuperManager"));
		Section.AddMenuEntryWithCommandList(Commands.LockSelected, Actions, {}, {}, FSlateIcon(FAppStyle::GetAppStyleSetName(), "Level.LockedIcon16x"));
		Section.AddMenuEntryWithCommandList(Commands.UnlockAll, Actions, {}, {}, FSlateIcon(FAppStyle::GetAppStyleSetName(), "Level.UnlockedIcon16x"));
	}

	FSceneOutlinerModule& Outliner = FModuleManager::LoadModuleChecked<FSceneOutlinerModule>("SceneOutliner");
	Outliner.RegisterDefaultColumnType<FSelectionLockColumn>(FSceneOutlinerColumnInfo(
		ESceneOutlinerColumnVisibility::Visible, 5, FCreateSceneOutlinerColumn(), true, TOptional<float>(),
		LOCTEXT("Column", "Selection Lock")
	));
}

void FActorSelectionLockUI::Unregister()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	if (FSceneOutlinerModule* Outliner = FModuleManager::GetModulePtr<FSceneOutlinerModule>("SceneOutliner"))
	{
		Outliner->UnRegisterColumnType<FSelectionLockColumn>();
	}
	if (FSelectionLockCommands::IsRegistered())
	{
		if (FLevelEditorModule* LevelEditor = FModuleManager::GetModulePtr<FLevelEditorModule>("LevelEditor"))
		{
			const TSharedRef<FUICommandList> Actions = LevelEditor->GetGlobalLevelEditorActions();
			Actions->UnmapAction(FSelectionLockCommands::Get().LockSelected);
			Actions->UnmapAction(FSelectionLockCommands::Get().UnlockAll);
		}
		FSelectionLockCommands::Unregister();
	}
}

#pragma endregion

#undef LOCTEXT_NAMESPACE
