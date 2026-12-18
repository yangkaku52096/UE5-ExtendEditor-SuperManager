#include "ActorSelectionLock/ActorSelectionLockSubsystem.h"

#include "DebugHeader.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "Selection.h"

#pragma region Lifecycle

UActorSelectionLockSubsystem* UActorSelectionLockSubsystem::Get()
{
	return GEditor ? GEditor->GetEditorSubsystem<UActorSelectionLockSubsystem>() : nullptr;
}

void UActorSelectionLockSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	USelection::SelectObjectEvent.AddUObject(this, &UActorSelectionLockSubsystem::OnSelectionChanged);
	USelection::SelectionChangedEvent.AddUObject(this, &UActorSelectionLockSubsystem::OnSelectionChanged);
	FEditorDelegates::MapChange.AddUObject(this, &UActorSelectionLockSubsystem::OnMapChange);
	GEngine->OnLevelActorDeleted().AddUObject(this, &UActorSelectionLockSubsystem::OnActorDeleted);
}

void UActorSelectionLockSubsystem::Deinitialize()
{
	USelection::SelectObjectEvent.RemoveAll(this);
	USelection::SelectionChangedEvent.RemoveAll(this);
	FEditorDelegates::MapChange.RemoveAll(this);
	if (GEngine)
	{
		GEngine->OnLevelActorDeleted().RemoveAll(this);
	}
	UnlockAll();
	Super::Deinitialize();
}

void UActorSelectionLockSubsystem::OnMapChange(uint32 Flags)
{
	if (Flags & (MapChangeEventFlags::WorldTornDown | MapChangeEventFlags::NewMap))
	{
		UnlockAll();
	}
}

void UActorSelectionLockSubsystem::OnActorDeleted(AActor* Actor)
{
	LockedActors.Remove(Actor);
}

#pragma endregion

#pragma region LockState

bool UActorSelectionLockSubsystem::CanLockActor(AActor* Actor) const
{
	return GEditor && !GEditor->PlayWorld && IsValid(Actor) && !Actor->IsTemplate()
		&& Actor->GetWorld() == GEditor->GetEditorWorldContext().World() && !Actor->GetRootSelectionParent();
}

bool UActorSelectionLockSubsystem::IsLocked(AActor* Actor) const
{
	return IsValid(Actor) && LockedActors.Contains(Actor);
}

bool UActorSelectionLockSubsystem::HasLocks() const
{
	for (const TWeakObjectPtr<AActor>& Actor : LockedActors)
	{
		if (Actor.IsValid())
		{
			return true;
		}
	}
	return false;
}

bool UActorSelectionLockSubsystem::CanLockSelection() const
{
	for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
	{
		AActor* Actor = Cast<AActor>(*It);
		if (CanLockActor(Actor) && !IsLocked(Actor))
		{
			return true;
		}
	}
	return false;
}

void UActorSelectionLockSubsystem::LockSelection()
{
	int32 Count = 0;
	for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
	{
		AActor* Actor = Cast<AActor>(*It);
		if (CanLockActor(Actor) && !IsLocked(Actor))
		{
			LockedActors.Add(Actor);
			++Count;
		}
	}
	if (Count > 0)
	{
		RemoveLockedActorsFromSelection();
		DebugHelper::ShowNotifyInfo(FString::Printf(TEXT("Locked selection for %d actors."), Count));
	}
}

void UActorSelectionLockSubsystem::ToggleLock(AActor* Actor)
{
	if (!CanLockActor(Actor))
	{
		return;
	}
	if (!LockedActors.Remove(Actor))
	{
		LockedActors.Add(Actor);
		RemoveLockedActorsFromSelection();
	}
}

void UActorSelectionLockSubsystem::UnlockAll()
{
	FTSTicker::RemoveTicker(PendingFilter);
	PendingFilter.Reset();
	LockedActors.Reset();
}

#pragma endregion

#pragma region SelectionFiltering

void UActorSelectionLockSubsystem::OnSelectionChanged(UObject* Object)
{
	if (bFiltering || LockedActors.IsEmpty() || PendingFilter.IsValid() || !GEditor || GEditor->PlayWorld)
	{
		return;
	}
	if (Object && Object != GEditor->GetSelectedActors() && !IsLocked(Cast<AActor>(Object)))
	{
		return;
	}

	// Finish the editor's selection batch before changing the same selection set.
	PendingFilter = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(
		this, &UActorSelectionLockSubsystem::FilterSelection
	));
}

bool UActorSelectionLockSubsystem::FilterSelection(float DeltaTime)
{
	PendingFilter.Reset();
	RemoveLockedActorsFromSelection();
	return false;
}

void UActorSelectionLockSubsystem::RemoveLockedActorsFromSelection()
{
	if (!GEditor || GEditor->PlayWorld || bFiltering)
	{
		return;
	}
	TGuardValue<bool> Guard(bFiltering, true);
	TArray<AActor*>	  Selected;
	GEditor->GetSelectedActors()->GetSelectedObjects<AActor>(Selected);
	bool bChanged = false;
	for (AActor* Actor : Selected)
	{
		if (IsLocked(Actor))
		{
			GEditor->SelectActor(Actor, false, false);
			bChanged = true;
		}
	}
	if (bChanged)
	{
		GEditor->NoteSelectionChange();
	}
}

#pragma endregion
