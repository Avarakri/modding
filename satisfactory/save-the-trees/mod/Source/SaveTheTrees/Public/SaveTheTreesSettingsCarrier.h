// "Save the Trees" - the save carrier.
//
// Why this class exists (design F1): SML's session settings are stored in the map travel URL, and what a save keeps
// of that is the snapshot taken when the session was created. A switch changed mid-session therefore works for the
// rest of that session and is gone after a save and reload - which was confirmed for SML's own session setting too,
// so it is the platform and not our code. The mod's promise is that a save remembers its settings and stays safe to
// add and remove mid-game, so the values are carried in the save ourselves.
//
// What this class is NOT: a second source of truth. In-session, the session settings manager stays the only thing
// the hooks read and the only thing the settings page writes; the carrier holds a copy of it purely so the save
// file has something to restore, and on load it feeds that copy back into the manager through the normal
// SetBoolOptionValue path, which is already replicated to every client by SML (design F1, "a save carrier, not a
// second source of truth").
//
// Why a mod subsystem: the game saves any actor in the world that implements IFGSaveInterface and answers
// ShouldSave() with true, storing its SaveGame-flagged properties and calling PreSaveGame/PostLoadGame around it
// (FGSaveInterface.h: "If you want your actor to be saved, implement this!"; modding docs, Satisfactory > Game
// Systems > SaveGame). SML's own docs name mod subsystems as the place for "custom game state information ... that
// you want to have saved to the save file", and they are spawned for us during the construction phase by listing
// the class in a world module - no cooked asset and no spawn call of our own.
//
// Add/remove safety, which is the requirement this exists to satisfy: with the mod absent the class does not exist,
// so nothing is registered and the game is unmodded; with the mod added mid-game the carrier appears empty and the
// documented defaults apply until the first save writes it; with the mod removed again the saved objects belong to a
// class the loader no longer has, which is the ordinary modded-save case the save format is built around.
#pragma once

#include "CoreMinimal.h"
#include "FGSaveInterface.h"
#include "Subsystem/ModSubsystem.h"
#include "TimerManager.h"
#include "SaveTheTreesSettingsCarrier.generated.h"

UCLASS()
class ASaveTheTreesSettingsCarrier : public AModSubsystem, public IFGSaveInterface
{
    GENERATED_BODY()

public:
    ASaveTheTreesSettingsCarrier();

    // Restoring has to wait for the session settings manager to exist, and for whatever SML reads out of the
    // travel URL to have happened, so it runs from a timer armed here (see the note in the .cpp).
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // --- IFGSaveInterface. ShouldSave is the whole gate: true means the save system serialises this actor.
    virtual bool ShouldSave_Implementation() const override { return true; }
    virtual void PreSaveGame_Implementation(int32 saveVersion, int32 gameVersion) override;
    virtual void PostSaveGame_Implementation(int32 saveVersion, int32 gameVersion) override {}
    virtual void PreLoadGame_Implementation(int32 saveVersion, int32 gameVersion) override;
    virtual void PostLoadGame_Implementation(int32 saveVersion, int32 gameVersion) override;
    virtual void GatherDependencies_Implementation(TArray<UObject*>& out_dependentObjects) override {}
    virtual bool NeedTransform_Implementation() override { return false; }

private:
    // The values as the last save held them. Keyed by setting id rather than by position, because the settings
    // table is allowed to grow between versions and a positional list would silently mis-align.
    UPROPERTY(SaveGame)
    TMap<FString, bool> SavedValues;

    // Set when a save actually contained this carrier. A save made before the mod existed has nothing to restore.
    bool bHaveSavedValues = false;
    bool bRestoreScheduled = false;
    FTimerHandle RestoreTimerHandle;

    // Copy the session settings into SavedValues (save side) and read them back out (load side).
    void CaptureFromSessionSettings();
    void RestoreIntoSessionSettings();
};
