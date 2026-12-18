#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "EditorSubsystem.h"
#include "ActorSelectionLockSubsystem.generated.h"

// Locks belong to the current editor map and never modify actor data.
UCLASS()
class UActorSelectionLockSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UActorSelectionLockSubsystem* Get();
	bool								 CanLockActor(AActor* Actor) const;
	bool								 IsLocked(AActor* Actor) const;
	bool								 HasLocks() const;
	bool								 CanLockSelection() const;
	void								 LockSelection();
	void								 ToggleLock(AActor* Actor);
	void								 UnlockAll();

private:
	void OnMapChange(uint32 Flags);
	void OnActorDeleted(AActor* Actor);
	void OnSelectionChanged(UObject* Object);
	bool FilterSelection(float DeltaTime);
	void RemoveLockedActorsFromSelection();

	TSet<TWeakObjectPtr<AActor>> LockedActors;
	FTSTicker::FDelegateHandle	 PendingFilter;
	bool						 bFiltering = false;
};
