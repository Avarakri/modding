// "Save the Trees" - the save carrier, in code. See the header for why it exists and what it deliberately is not.
//
// The shape follows what the game documents and the header states (FGSaveInterface.h): the save system walks the
// actors in the world, keeps the ones that answer ShouldSave() with true, serialises their SaveGame properties, and
// calls PreSaveGame before and PostLoadGame after. Those two calls are the whole design - copy the settings out on
// the way in, feed them back on the way out.

#include "SaveTheTreesSettingsCarrier.h"

#include "Engine/World.h"
#include "SaveTheTreesGameInstanceModule.h"
#include "SaveTheTreesLog.h"
#include "SessionSettings/SessionSettingsManager.h"
#include "TimerManager.h"

namespace
{
    // How long after this actor starts that the saved values are pushed back into the session settings manager.
    //
    // The order on load is the part of this design that has never been measured. SML reads its own values out of
    // the travel URL when the game mode initialises; this actor is deserialised during the world load, and which of
    // the two happens first decides whether a push made immediately would simply be overwritten. A short delay puts
    // the push after both, and every step is logged so the next client log says which order it actually was - at
    // which point this can become an event rather than a delay. It is deliberately much shorter than the 15 s the
    // world snapshot waits, so the snapshot line reports the world *after* a restore, and the two lines together
    // show whether a saved value arrived, or never left the save file.
    constexpr float RestoreDelaySeconds = 2.0f;
}

ASaveTheTreesSettingsCarrier::ASaveTheTreesSettingsCarrier()
{
    // The default policy, written out because it is the whole point: only the side that runs the world needs the
    // carrier, and the settings values themselves are already replicated to clients by SML's own subsystem.
    ReplicationPolicy = ESubsystemReplicationPolicy::SpawnOnServer;
}

void ASaveTheTreesSettingsCarrier::BeginPlay()
{
    // SML's own note for subsystems: skipping super leaves the subsystem unhandled.
    Super::BeginPlay();

    UWorld* World = GetWorld();
    if (!World || !World->IsGameWorld()) { return; }

    // One line saying this actor exists in this world at all. Without it a log with no other carrier lines is
    // ambiguous - it would be impossible to tell "SML never spawned it" from "it was there but the save system never
    // called the save hooks", which is the exact question this round is asking. It also says, before anything is
    // written or restored, whether the save file handed this actor any values.
    UE_LOG(LogSaveTheTrees, Display,
        TEXT("[STT] save carrier: alive in world %s, holding %d value(s) from the save file so far"),
        *GetNameSafe(World), SavedValues.Num());

    if (!bHaveSavedValues || bRestoreScheduled) { return; }

    bRestoreScheduled = true;
    // Bound to this actor, so it cannot outlive it; the handle is a member only because the API wants an lvalue.
    World->GetTimerManager().SetTimer(RestoreTimerHandle, this,
        &ASaveTheTreesSettingsCarrier::RestoreIntoSessionSettings, RestoreDelaySeconds, false);
    UE_LOG(LogSaveTheTrees, Display,
        TEXT("[STT] save carrier: %d stored setting(s) will be offered to the session in %.1f s"),
        SavedValues.Num(), RestoreDelaySeconds);
}

void ASaveTheTreesSettingsCarrier::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);
}

// --- the save side -------------------------------------------------------------------------------

void ASaveTheTreesSettingsCarrier::PreSaveGame_Implementation(int32 /*saveVersion*/, int32 /*gameVersion*/)
{
    CaptureFromSessionSettings();
}

void ASaveTheTreesSettingsCarrier::CaptureFromSessionSettings()
{
    UWorld* World = GetWorld();
    if (!World) { return; }

    // Read through the same path the hooks use, so what the save carries is what the mod would honour, not what a
    // widget happens to be displaying.
    int32 Stored = 0;
    int32 NonDefault = 0;
    for (const FSaveTheTreesSetting& Row : USaveTheTreesGameInstanceModule::AllSettings())
    {
        const bool bValue = USaveTheTreesGameInstanceModule::ReadSettingValue(World, Row.Id);
        SavedValues.Add(FString(Row.Id), bValue);
        ++Stored;
        if (bValue != Row.DefaultOn) { ++NonDefault; }
    }
    bHaveSavedValues = Stored > 0;

    UE_LOG(LogSaveTheTrees, Display,
        TEXT("[STT] save carrier: wrote %d setting(s) into the save, %d of them different from their default"),
        Stored, NonDefault);
}

// --- the load side -------------------------------------------------------------------------------

void ASaveTheTreesSettingsCarrier::PreLoadGame_Implementation(int32 /*saveVersion*/, int32 /*gameVersion*/)
{
    // Nothing to do before the properties are filled - the log here is only to show, in the client log, that the
    // save system reached this actor at all, which is the thing this round is measuring.
    UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] save carrier: the save system is loading this actor"));
}

void ASaveTheTreesSettingsCarrier::PostLoadGame_Implementation(int32 /*saveVersion*/, int32 /*gameVersion*/)
{
    bHaveSavedValues = SavedValues.Num() > 0;
    UE_LOG(LogSaveTheTrees, Display,
        TEXT("[STT] save carrier: loaded with %d stored setting(s) from the save file"), SavedValues.Num());
}

void ASaveTheTreesSettingsCarrier::RestoreIntoSessionSettings()
{
    UWorld* World = GetWorld();
    if (!World || !World->IsGameWorld()) { return; }

    USessionSettingsManager* Manager = World->GetSubsystem<USessionSettingsManager>();
    if (!Manager)
    {
        UE_LOG(LogSaveTheTrees, Warning,
            TEXT("[STT] save carrier: no session settings manager yet, nothing could be restored"));
        return;
    }

    int32 Applied = 0;
    int32 AlreadySame = 0;
    for (const FSaveTheTreesSetting& Row : USaveTheTreesGameInstanceModule::AllSettings())
    {
        const bool* Saved = SavedValues.Find(FString(Row.Id));
        if (!Saved) { continue; }

        const bool bCurrent = USaveTheTreesGameInstanceModule::ReadSettingValue(World, Row.Id);
        if (bCurrent == *Saved) { ++AlreadySame; continue; }

        // The normal write path, the one the settings page itself uses: it applies the value and SML replicates it,
        // so clients need nothing of their own.
        Manager->SetBoolOptionValue(Row.Id, *Saved);
        ++Applied;
        UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] save carrier: restored %s = %s (the session had %s)"),
            Row.Id, *Saved ? TEXT("on") : TEXT("off"), bCurrent ? TEXT("on") : TEXT("off"));
    }

    UE_LOG(LogSaveTheTrees, Display,
        TEXT("[STT] save carrier: restore finished, %d value(s) applied, %d already matched"), Applied, AlreadySame);
}
