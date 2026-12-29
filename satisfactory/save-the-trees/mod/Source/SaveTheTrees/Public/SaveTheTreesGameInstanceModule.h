// "Save the Trees" - root Game Instance Module.
//
// How SML finds it: PluginModuleLoader (Mods/SML/Source/SML/Private/ModLoading/PluginModuleLoader.cpp:36-56)
// collects native UGameInstanceModule subclasses and keeps a class only if its CDO has bRootModule set
// (UModModule::bRootModule, Mods/SML/Source/SML/Public/Module/ModModule.h:47). There is no registration
// call to make, and a second root module in the same plugin is a Fatal - so this class is the only one.
//
// The settings are built by this module at INITIALIZATION and put in the inherited SessionSettings array, which is
// the phase the base class acts on (Mods/SML/Source/SML/Private/Module/GameInstanceModule.cpp:30-37 hands each entry
// to USMLSessionSettingsRegistry::RegisterSessionSetting). That registry takes objects rather than asset paths, so
// the settings do not have to be cooked content: one table in source is what the game's page shows and what the
// hooks obey, and they cannot drift apart. If a row is ever absent the hooks fall back to its DefaultOn, which is
// the mod's documented default (design D10).
#pragma once

#include "CoreMinimal.h"
#include "Module/GameInstanceModule.h"
#include "SaveTheTreesGameInstanceModule.generated.h"

class UWorld;

// One switch on the save's settings page, and everything the code needs to honour it. Keeping the id, the
// player-facing text, the default and the class names in one row is deliberate: a rule that names a cause in the
// hooks but has no setting row (or the other way round) is exactly how the first test rounds went wrong.
struct FSaveTheTreesSetting
{
    // Key as stored in the save, e.g. "SaveTheTrees.Vehicle.Tractor".
    const TCHAR* Id;
    // What the player sees on the settings page, and the explanation next to it. SML's own validation treats an
    // empty one of either as an error, so every row carries both.
    const TCHAR* DisplayName;
    const TCHAR* ToolTip;
    // The value a new save starts with, and the answer used if this row ever fails to register.
    bool DefaultOn;
};

UCLASS()
class USaveTheTreesGameInstanceModule : public UGameInstanceModule
{
    GENERATED_BODY()

public:
    USaveTheTreesGameInstanceModule();

    // The master switches. Every per-type switch is only consulted when its master is on (design D10: two masters
    // plus per-type overrides, protected by default).
    static constexpr const TCHAR* SettingId_PreserveFromExplosions = TEXT("SaveTheTrees.PreserveFloraFromExplosions");
    static constexpr const TCHAR* SettingId_PreserveFromVehicles   = TEXT("SaveTheTrees.PreserveFloraFromVehicles");

    // Every setting this mod has, masters first. Used to register the assets and, later, to author them.
    static const TArray<FSaveTheTreesSetting>& AllSettings();

    // What one setting is worth right now, read the same way the hooks read it: the session settings manager if the
    // world has one, this table's default if it does not. The save carrier goes through here so the value it puts
    // in the save is the value the mod would act on, not the value a widget happens to be showing (design F1).
    static bool ReadSettingValue(UWorld* World, const TCHAR* SettingId);

protected:
    virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;

private:
    // Adds the setting assets to the inherited SessionSettings array when they exist, just before the base class
    // registers that array.
    void RegisterSessionSettings();

    // Every hook we subscribe, so they could be removed if this module were ever torn down. The hooks
    // themselves are installed at most once per process (see GHooksInstalled in the .cpp): a game instance
    // module has no teardown phase, so starting a new game would otherwise subscribe the same handlers again.
    TArray<FDelegateHandle> HookHandles;
};
