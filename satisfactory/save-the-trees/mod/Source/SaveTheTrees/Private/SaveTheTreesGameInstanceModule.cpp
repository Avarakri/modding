// "Save the Trees" - what the mod does, in the order it happens:
//   1. A *before* hook on UFGRadialDamageType::ProcessDamage opens an "explosion in this world" window, but only
//      when the damage type is one that removes foliage AND the thing that caused it is an explosion the mod
//      covers (basic Nobelisk, Explosive Rebar). It does NOT cancel the call: ProcessDamage also applies the
//      damage itself, and design D1 forbids touching that.
//   2. A *before/after* hook pair on AFGWheeledVehicle::TickPendingVehicleCollisions - the game's own
//      "ticks foliage removal and character ragdoll" step - opens a second window for vehicle contact.
//   3. *before* hooks on the AFGFoliageRemovalSubsystem removal sinks veto the removal while either window is
//      open, so the plant is never marked as removed. Everything else the explosion or the vehicle does -
//      damage, effects, destructibles (spore flowers, gas pillars), creatures, save data for real removals -
//      is untouched, because none of it goes through these sinks.
//   4. *before* hooks on AActor::TakeDamage and AActor::Destroy protect the collectible plants, which are
//      AFGItemPickup actors rather than foliage instances and therefore never reach the sinks (see the note at
//      the hooks). AActor::EndPlay is hooked for logging only, so a plant that still vanishes names why.
//
// What changed after the first live test (see _scratch/test-report-1.md): the game's own identifier tags are not
// a usable species filter (trees and the pickable plants are not tagged the way the first version assumed, so
// they were left destructible while bushes were protected), so the rule is now the one the design asked for:
// every plant the foliage system removes is protected while a covered cause is in flight. The tags are still
// logged, because they are the evidence for that conclusion. And the window is no longer opened by *every*
// explosion: only the basic Nobelisk and Explosive Rebar are covered, identified by the causer's class.
//
// The second live test found the other half of the problem: paleberries, nuts and mushrooms are not foliage at
// all, they are placed Blueprint actors (World/Benefit/.../BP_BerryBush, BP_NutBush, BP_Shroom_01), so step 3
// cannot reach them and both a basic Nobelisk and a tractor still cleared them. Step 4 covers them at the engine's
// own damage and destruction entry points instead. The progression rocks (BP_DestructibleFlatRock/LargeRock/
// SmallRock, which gate cave entrances and resource nodes) are a different branch again and must keep breaking,
// so the protected name list excludes them explicitly. That they do keep breaking was confirmed in live test 3.
//
// Handler shapes are read from SML, not guessed: for member functions
//   ScopeType = TCallScope<ReturnType(*)(ThisPtr, ArgumentTypes...)>
//   before handler: void(ScopeType&, ThisPtr, ArgumentTypes...)
//   after handler:  void(ThisPtr, ArgumentTypes...) when the method returns void
// (Mods/SML/Source/SML/Public/Patching/NativeHookManager.h:383-392). Only the void-returning TCallScope
// specialisation has Cancel(); the bool sinks are vetoed with Override(false), which sets bForwardCall = false
// and returns that value instead (:145-230).

#include "SaveTheTreesGameInstanceModule.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "DamageTypes/FGRadialDamageType.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FGFoliageIdentifier.h"
#include "GameFramework/DamageType.h"
#include "FGFoliageRemovalSubsystem.h"
#include "FoliageType.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Modules/ModuleManager.h"
#include "Patching/NativeHookManager.h"
#include "SaveTheTreesLog.h"
#include "SessionSettings/SessionSetting.h"
#include "SessionSettings/SessionSettingsManager.h"
#include "Settings/FGUserSettingApplyType.h"
#include "SaveTheTreesSettingsCategories.h"
#include "WheeledVehicles/FGWheeledVehicle.h"

// Declared in SaveTheTreesLog.h so the save carrier writes to the same category. This macro takes only the name -
// the severities belong to the declaration, and repeating them here is a compile error.
DEFINE_LOG_CATEGORY(LogSaveTheTrees);

namespace SaveTheTrees
{
    // ------------------------------------------------------------- tracing
    // The mod is packaged Shipping, where Verbose log lines are compiled out, so the trace that shows which path the
    // game actually took is written with Display and switched on by hand. It is off in a normal session: a defended
    // world produces thousands of these lines a minute, and a player's log file is not ours to fill. Put
    // SaveTheTreesTrace on the command line (a Steam launch option, or the dedicated server's) to get it back; the
    // development rounds that were run with it on are listed in docs/testing.md.
    //
    // Deliberately NOT behind this switch, because they are few and they are the evidence for the two things a
    // player could actually report: the load banner below and the save carrier's lines about what a save held and
    // what it restored ("my settings did not stick"), and the first sighting of a cause these rules do not name,
    // down in DecidePreserve ("an explosion I had not thought about still broke my plants"). A handful of lines per
    // world, not per cause.
    static bool TraceEnabled()
    {
        // FCommandLine::Get() returns a raw string, not an FString (Misc/CommandLine.h), so scan it directly.
        static const bool bTrace = FCString::Stristr(FCommandLine::Get(), TEXT("SaveTheTreesTrace")) != nullptr;
        return bTrace;
    }

    // ------------------------------------------------------------- what caused the removal
    enum class ECause : uint8
    {
        None,
        Explosion,   // one of the explosions this mod covers
        Vehicle      // a wheeled vehicle running over it
    };

    // ------------------------------------------------------------- the cause windows
    // Gameplay code is single threaded, so a small static marker per cause is enough. The depth counter handles
    // overlapping and nested calls. For explosions the window also stays open for a short grace period of world
    // time after the call, because the game's deferred removal path (stable ids, cells that are not streamed in)
    // does not have to happen inside ProcessDamage; a stale marker then self-heals instead of vetoing forever.
    // A vehicle's foliage step is synchronous inside its own tick, so that window gets no grace period - it must
    // not leak onto a player cutting the next plant by hand.
    struct FCauseWindow
    {
        TWeakObjectPtr<UWorld> World;      // not const: TWeakObjectPtr<T> rejects a const T* (WeakObjectPtrTemplates.h:102)
        int32 Depth = 0;
        double GraceUntilWorldTime = 0.0;  // in the marked world's own clock, explosions only
        bool bPreserve = true;             // the session setting, resolved once per outermost call
        bool bSettingResolved = false;
    };
    static FCauseWindow GExplosion;
    static FCauseWindow GVehicle;

    // How long after the last explosion call the window stays open. Long enough to cover a removal deferred to
    // the next tick, short enough that nothing else can plausibly fall inside it.
    static constexpr double GraceSeconds = 0.1;

    static UWorld* ResolveWorld(AActor* DamageCauser, AController* Instigator)
    {
        if (DamageCauser) { if (UWorld* W = DamageCauser->GetWorld()) { return W; } }
        if (Instigator)   { if (UWorld* W = Instigator->GetWorld())   { return W; } }
        return nullptr;
    }

    // The answer for a key this mod does not have a row for is "protect", because every round that failed here
    // failed by leaving a plant unprotected, not by protecting one too many.
    static bool DefaultForSetting(const TCHAR* SettingId)
    {
        for (const FSaveTheTreesSetting& Setting : USaveTheTreesGameInstanceModule::AllSettings())
        {
            if (FCString::Strcmp(Setting.Id, SettingId) == 0) { return Setting.DefaultOn; }
        }
        return true;
    }

    static bool ResolveSetting(UWorld* World, const TCHAR* SettingId)
    {
        // The default comes from the settings table, so a save made before the setting assets existed, or a build
        // where they are missing, behaves as documented rather than as unprotected.
        const bool bFallback = DefaultForSetting(SettingId);
        if (!World) { return bFallback; }
        USessionSettingsManager* Manager = World->GetSubsystem<USessionSettingsManager>();
        if (!Manager) { return bFallback; }
        // GetOptionValueTyped logs a warning and returns the default we pass when the key does not exist yet
        // (FGOptionInterface.h:194-202).
        return Manager->GetOptionValueTyped<bool>(SettingId, bFallback);
    }

    // What a cause is called by, and the switch that decides it. The names are the ones the running game reported
    // in live tests 1-4; each special carries its "Nobelisk" prefix because the bare word would match other
    // things too - "Gas" alone matches BP_StingerGas, which is a creature. Order is most specific first, so a
    // cluster's projectile (BP_NobeliskClusterProjectile) reads as a cluster, not as a basic Nobelisk.
    struct FCauseRule
    {
        ECause Cause;
        const TCHAR* SettingId;
        const TCHAR* Name;   // substring of the causer's class chain
    };

    static const FCauseRule GCauseRules[] = {
        { ECause::Explosion, TEXT("SaveTheTrees.Explosion.Cluster"),        TEXT("NobeliskCluster") },
        { ECause::Explosion, TEXT("SaveTheTrees.Explosion.Gas"),            TEXT("NobeliskGas") },
        { ECause::Explosion, TEXT("SaveTheTrees.Explosion.Nuke"),           TEXT("NobeliskNuke") },
        { ECause::Explosion, TEXT("SaveTheTrees.Explosion.Shockwave"),      TEXT("NobeliskShockwave") },
        // "Rebar", not "RebarProjectile": the asset index names a BP_RebarProjectile, but the causer the game
        // reports for Explosive Rebar is BP_Rebar_Explosive (live test 2).
        { ECause::Explosion, TEXT("SaveTheTrees.Explosion.ExplosiveRebar"), TEXT("Rebar") },
        { ECause::Explosion, TEXT("SaveTheTrees.Explosion.BasicNobelisk"),  TEXT("NobeliskExplosive") },
        { ECause::Vehicle,   TEXT("SaveTheTrees.Vehicle.Tractor"),          TEXT("Tractor") },
        { ECause::Vehicle,   TEXT("SaveTheTrees.Vehicle.Explorer"),         TEXT("Explorer") },
        // The Fluid Truck is a separate vehicle in the build menu and a separate class in the shipped content -
        // the packaged game's content index has Buildable/Vehicle/Truck/BP_FluidTruck.uasset alongside
        // BP_Truck.uasset - and its name contains "Truck", so it has to be matched first or it answers to the
        // Truck switch. Round 13 is the proof that it did: a Fluid Truck driven into bushes produced 23,251
        // decisions against SaveTheTrees.Vehicle.Truck.
        { ECause::Vehicle,   TEXT("SaveTheTrees.Vehicle.FluidTruck"),      TEXT("FluidTruck") },
        { ECause::Vehicle,   TEXT("SaveTheTrees.Vehicle.Truck"),            TEXT("Truck") },
        { ECause::Vehicle,   TEXT("SaveTheTrees.Vehicle.Golfcart"),         TEXT("Golfcart") },
        // The Cyber Wagon's runtime class has never been observed - its Blueprint assets are BPA_Testa_Cybertruck,
        // Testa_BP_WB and BP_Cyberwagon_Proxy - so the match is deliberately loose, and an unrecognised wheeled
        // vehicle is covered by the master in any case.
        { ECause::Vehicle,   TEXT("SaveTheTrees.Vehicle.Cyberwagon"),       TEXT("Cyberwagon") },
        { ECause::Vehicle,   TEXT("SaveTheTrees.Vehicle.Cyberwagon"),       TEXT("CyberWagon") },
    };

    static FString DescribeCauseChain(const UObject* Object)
    {
        FString Chain;
        for (const UClass* C = Object ? Object->GetClass() : nullptr; C && C != UObject::StaticClass(); C = C->GetSuperClass())
        {
            Chain += C->GetName();
            Chain += TEXT("_");
        }
        return Chain;
    }

    // What the save says about one cause: the master switch AND that type's own switch, which is the shape of the
    // settings page (design D10). Two rules here, both learned the hard way:
    //  - a cause this mod has never seen keeps the master's answer instead of defaulting to unprotected, and says
    //    so in the log - a silently unprotected plant is the bug every early round had;
    //  - the key that decided is returned, so "why was this one protected?" is answerable from the log.
    // Just the most-derived class name, for naming a thing in a log line without the whole inheritance chain - the
    // part the settings table's name test is matched against, so "which class answered to which switch" is readable.
    // Defined up here because the decision code below is the caller; the class-chain printer stays with the other
    // diagnostics further down.
    static FString LeafClassName(const UObject* Object)
    {
        const UClass* C = Object ? Object->GetClass() : nullptr;
        return (C && C != UObject::StaticClass()) ? FString(C->GetName()) : FString();
    }

    struct FPreserveDecision
    {
        bool bPreserve = false;
        FString DecidedBy;
    };

    static FPreserveDecision DecidePreserve(UWorld* World, ECause Cause, const AActor* Causer)
    {
        FPreserveDecision Out;
        const TCHAR* MasterKey = (Cause == ECause::Vehicle)
            ? USaveTheTreesGameInstanceModule::SettingId_PreserveFromVehicles
            : USaveTheTreesGameInstanceModule::SettingId_PreserveFromExplosions;
        if (!ResolveSetting(World, MasterKey))
        {
            Out.DecidedBy = MasterKey;
            return Out;
        }

        const FString Chain = DescribeCauseChain(Causer);
        const FCauseRule* Matched = nullptr;
        for (const FCauseRule& Rule : GCauseRules)
        {
            if (Rule.Cause != Cause) { continue; }
            if (Chain.Contains(Rule.Name)) { Matched = &Rule; break; }
        }
        if (Matched)
        {
            Out.bPreserve = ResolveSetting(World, Matched->SettingId);
            Out.DecidedBy = Matched->SettingId;
            return Out;
        }

        Out.bPreserve = true;
        Out.DecidedBy = FString(MasterKey) + TEXT(" (cause not recognised)");
        // The one decision line that speaks for itself in an ordinary session, so it is the exception to the opt-in
        // trace (task 7.5): an unrecognised cause means the game removed foliage through something this mod's rules
        // do not name, and the master had to answer for it - which is exactly the thing a player would describe as
        // "an explosion I had not thought about still broke my plants", and the spec asks for the cause to be
        // recorded. Bounded to one line per distinct chain, and to twenty of them, so a cause that fires every tick
        // cannot fill the log the way the per-cause trace used to.
        static TArray<FString> ReportedChains;
        const bool bFirstSighting = !Chain.IsEmpty() && ReportedChains.Num() < 20 && !ReportedChains.Contains(Chain);
        if (bFirstSighting) { ReportedChains.Add(Chain); }
        if (TraceEnabled() || bFirstSighting)
        {
            UE_LOG(LogSaveTheTrees, Display,
                TEXT("[STT] unrecognised %s cause, the master switch decides: chain=%s%s"),
                Cause == ECause::Vehicle ? TEXT("vehicle") : TEXT("explosion"),
                Chain.IsEmpty() ? TEXT("(none)") : *Chain,
                bFirstSighting ? TEXT("  (first time this cause has been seen)") : TEXT(""));
        }
        return Out;
    }

    static void NoteStart(FCauseWindow& Window, UWorld* World, ECause Cause, const AActor* Causer)
    {
        if (World && Window.World.Get() != World)
        {
            // A different world means a new session: drop anything left over from the old one.
            Window.World = World;
            Window.Depth = 0;
            Window.GraceUntilWorldTime = 0.0;
            Window.bSettingResolved = false;
        }
        if (!Window.bSettingResolved)
        {
            const FPreserveDecision Decision = DecidePreserve(World, Cause, Causer);
            Window.bPreserve = Decision.bPreserve;
            Window.bSettingResolved = true;
            if (TraceEnabled())
            {
                // Name the thing the decision is about. A vehicle's own class only appears on its step line, which
                // is once per kind, so without this a per-vehicle switch can be counted but not checked: round 13's
                // log had 23,251 decisions naming the Truck key and no way to see which vehicle they were about.
                const FString Subject = LeafClassName(Causer);
                // A variadic argument has to be bound to a named variable: an FString built inline is a non-trivial
                // type passed through varargs, which MSVC (C4840) and clang (-Wnon-pod-varargs) both refuse, and
                // which would abort at runtime. Both toolchains said so; only one of them was compiling here.
                const FString Suffix = Subject.IsEmpty() ? FString() : FString(TEXT("  for ")) + Subject;
                UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] setting resolved for this cause: preserve=%s by %s%s"),
                    Window.bPreserve ? TEXT("yes") : TEXT("no"), *Decision.DecidedBy, *Suffix);
            }
        }
        ++Window.Depth;
        if (World) { Window.GraceUntilWorldTime = World->GetTimeSeconds() + GraceSeconds; }
    }

    static void NoteEnd(FCauseWindow& Window, UWorld* World)
    {
        // The after-handler may not be able to resolve a world (a thrown explosive's causer can be gone by
        // then), so fall back to the world recorded when the window opened.
        if (!World) { World = Window.World.Get(); }
        if (Window.Depth > 0) { --Window.Depth; }
        // The grace deadline is measured in the marked world's own clock, and the world reference has to stay
        // valid for the grace check to compare against it. It is a weak reference, the next call replaces it,
        // and the world match below keeps one session's window from affecting another.
        if (World) { Window.GraceUntilWorldTime = World->GetTimeSeconds() + GraceSeconds; }
        if (Window.Depth == 0) { Window.bSettingResolved = false; }
    }

    static bool WindowActive(const FCauseWindow& Window, const UWorld* SubsystemWorld, bool bAllowGrace)
    {
        const bool bInDepth = Window.Depth > 0;
        const bool bInGrace = bAllowGrace
            && Window.GraceUntilWorldTime > 0.0
            && Window.World.IsValid() && SubsystemWorld
            && SubsystemWorld->GetTimeSeconds() <= Window.GraceUntilWorldTime;
        if (!bInDepth && !bInGrace) { return false; }
        if (!Window.bPreserve) { return false; }
        // If no world could be resolved when the window opened, fall back to depth alone rather than silently
        // letting the removal through.
        return !Window.World.IsValid() || Window.World.Get() == SubsystemWorld;
    }

    static ECause ActiveCauseFor(const UWorld* SubsystemWorld)
    {
        if (WindowActive(GExplosion, SubsystemWorld, true)) { return ECause::Explosion; }
        if (WindowActive(GVehicle, SubsystemWorld, false)) { return ECause::Vehicle; }
        return ECause::None;
    }

    // ------------------------------------------------------------- which explosions are covered
    // The game has no C++ damage-type subclasses and no C++ Nobelisk projectile: every Nobelisk is a Blueprint
    // (confirmed against the installed game: only UFGRadialDamageType is exported, and the shipped asset index
    // has Equipment/NobeliskDetonator/BP_NobeliskExplosive for the basic one, plus separate
    // BP_NobeliskClusterProjectile / BP_NobeliskGasCloud / BP_NobeliskShockwave / BP_NobeliskNuke for the
    // special variants). All of them share the same BP_RadialDamageType_Explosive damage type, so the only thing
    // that tells them apart is the actor that caused the damage. Match on that class chain, and let the variants
    // win on a name clash - the requirement is that only the basic ones behave differently from vanilla.
    //
    // The names are no longer guesses: live test 1 logged every causer (_scratch/stt-round1-analysis.txt) -
    // BP_NobeliskExplosive_C_* (basic), BP_Rebar_Explosive_C_* (Explosive Rebar), BP_NobeliskCluster_C_* and
    // BP_NobeliskClusterProjectile_C_* (cluster), BP_NobeliskNuke_C_* (nuke), all with removesFoliage=yes and
    // all sharing one damage type instance. That is the scope rule's evidence.
    static FString DescribeClassChain(const UObject* Object)
    {
        FString Out;
        for (const UClass* C = Object ? Object->GetClass() : nullptr; C && C != UObject::StaticClass(); C = C->GetSuperClass())
        {
            if (!Out.IsEmpty()) { Out += TEXT(" <- "); }
            Out += C->GetName();
        }
        if (Out.IsEmpty()) { Out = TEXT("(no class)"); }
        return Out;
    }

    // Whether an unnamed causer is worth treating as an explosion cause where the game has not already told us it
    // removes foliage. The cause-name table above is what this consults; "Rebar" rather than "RebarProjectile" for
    // the reason recorded there.

    // ------------------------------------------------------------- the flora, and what we can say about it
    // Every plant the foliage system removes is world flora, so there is no species test in the veto any more -
    // that was the bug the live test found. The identifier tags are still described, because they are how we
    // know which plants the game itself considers explosive- or vehicle-destroyable.
    static FString DescribeIdentifiers(const UHierarchicalInstancedStaticMeshComponent* HISM)
    {
        FString Out;
        auto Add = [&Out](const TCHAR* Name, bool bPresent) {
            if (!bPresent) { return; }
            if (!Out.IsEmpty()) { Out += TEXT("+"); }
            Out += Name; };
        Add(TEXT("Chainsawable"), AFGFoliageRemovalSubsystem::HasIdentifier(HISM, UFGFoliageIdentifier_Chainsawable::StaticClass()));
        Add(TEXT("XmasTree"), AFGFoliageRemovalSubsystem::HasIdentifier(HISM, UFGFoliageIdentifier_ChainsawableXmasTree::StaticClass()));
        Add(TEXT("ExplosiveDestroyable"), AFGFoliageRemovalSubsystem::HasIdentifier(HISM, UFGFoliageIdentifier_ExplosiveDestroyable::StaticClass()));
        Add(TEXT("Pickupable"), AFGFoliageRemovalSubsystem::HasIdentifier(HISM, UFGFoliageIdentifier_Pickupable::StaticClass()));
        Add(TEXT("RemovableByBuildings"), AFGFoliageRemovalSubsystem::HasIdentifier(HISM, UFGFoliageIdentifier_RemovableByBuildings::StaticClass()));
        Add(TEXT("VehicleDestroyable"), AFGFoliageRemovalSubsystem::HasIdentifier(HISM, UFGFoliageIdentifier_VehicleDestroyable::StaticClass()));
        if (Out.IsEmpty()) { Out = TEXT("(no identifiers)"); }
        return Out;
    }

    static FString DescribeFoliage(const AFGFoliageRemovalSubsystem* Subsystem, const UHierarchicalInstancedStaticMeshComponent* HISM)
    {
        if (!HISM) { return TEXT("(no component)"); }
        UFoliageType* Type = Subsystem ? const_cast<AFGFoliageRemovalSubsystem*>(Subsystem)->GetFoliageType(HISM) : nullptr;
        return FString::Printf(TEXT("type=%s identifiers=%s"),
            Type ? *Type->GetName() : TEXT("(unknown)"), *DescribeIdentifiers(HISM));
    }

    static const TCHAR* CauseName(ECause Cause)
    {
        switch (Cause)
        {
        case ECause::Explosion: return TEXT("explosion");
        case ECause::Vehicle:   return TEXT("vehicle");
        default:                return TEXT("none");
        }
    }

    // ------------------------------------------------------------- hook shapes
    // ProcessDamage: void ProcessDamage(const FHitResult&, AController*, AActor*, float, TArray<AActor*>)
    // (Source/FactoryGame/Public/DamageTypes/FGRadialDamageType.h:23); mShouldRemoveFoliage is public (line 31).
    using FProcessDamageScope =
        TCallScope<void(*)(UFGRadialDamageType*, const FHitResult&, AController*, AActor*, float, TArray<AActor*>)>;

    // RemoveFoliageInstance(UHISM*, int32, FTransform* = nullptr)  (FGFoliageRemovalSubsystem.h:293)
    using FRemoveInstanceMember =
        bool (AFGFoliageRemovalSubsystem::*)(UHierarchicalInstancedStaticMeshComponent*, int32, FTransform*);
    using FRemoveInstanceScope =
        TCallScope<bool(*)(AFGFoliageRemovalSubsystem*, UHierarchicalInstancedStaticMeshComponent*, int32, FTransform*)>;

    // RemoveFoliageInstance(APlayerController*, FFoliageInstanceStableId) - the deferred stable-id path (line 300)
    using FRemoveStableIdMember =
        bool (AFGFoliageRemovalSubsystem::*)(APlayerController*, FFoliageInstanceStableId);
    using FRemoveStableIdScope =
        TCallScope<bool(*)(AFGFoliageRemovalSubsystem*, APlayerController*, FFoliageInstanceStableId)>;

    // RemoveFoliageInstances(APlayerController*, UHISM*, const TArray<int32>&, TArray<FTransform>* = nullptr) (line 308)
    using FRemoveInstancesScope =
        TCallScope<bool(*)(AFGFoliageRemovalSubsystem*, APlayerController*, UHierarchicalInstancedStaticMeshComponent*, const TArray<int32>&, TArray<FTransform>*)>;

    // RemoveFoliageInstanceHashes(APlayerController*, FIntVector, const UFoliageType*, const TSet<uint32>&) (line 311)
    using FRemoveHashesScope =
        TCallScope<void(*)(AFGFoliageRemovalSubsystem*, APlayerController*, FIntVector, const UFoliageType*, const TSet<uint32>&)>;

    // AFGWheeledVehicle::TickPendingVehicleCollisions(float) - protected, so it cannot be passed to any of the
    // SUBSCRIBE_* macros: they all write &Class::Method, and naming a protected member from here is a compile
    // error. FVehicleFoliageStepAccess below is a never-instantiated derived class, which can name it, and the
    // hook is installed through the same HookInvoker the macros use (NativeHookManager.h:600-646).
    using FVehicleStepMember = void(AFGWheeledVehicle::*)(float);
    using FVehicleStepScope = TCallScope<void(*)(AFGWheeledVehicle*, float)>;

    // ------------------------------------------------------------- the explosion side
    static void OnProcessDamage_Before(FProcessDamageScope& /*Scope*/, UFGRadialDamageType* Self,
        const FHitResult& /*HitResult*/, AController* Instigator, AActor* DamageCauser,
        float DamageAmount, TArray<AActor*> /*IgnoredActors*/)
    {
        UWorld* World = ResolveWorld(DamageCauser, Instigator);
        const bool bRemovesFoliage = Self && Self->mShouldRemoveFoliage;
        // The game's own "does this damage type kill plants" flag is what makes a radial damage event a plant
        // cause at all, so an explosion this mod has no name for is still treated as a cause here: DecidePreserve
        // lets the master switch answer and logs the chain, so an unknown explosive is visible rather than silent.
        const FPreserveDecision Decision = bRemovesFoliage ? DecidePreserve(World, ECause::Explosion, DamageCauser) : FPreserveDecision{};

        if (TraceEnabled())
        {
            // Every radial damage event: which damage types exist, which actor caused them and what the game's
            // own foliage flag says. This is what makes the scope rule checkable instead of assumed.
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] radial damage: type=%s causer=%s chain=%s instigator=%s amount=%.1f removesFoliage=%s preserve=%s by=%s world=%s"),
                Self ? *Self->GetClass()->GetName() : TEXT("(none)"),
                DamageCauser ? *DamageCauser->GetName() : TEXT("(none)"),
                *DescribeClassChain(DamageCauser),
                Instigator ? *Instigator->GetName() : TEXT("(none)"),
                DamageAmount,
                bRemovesFoliage ? TEXT("yes") : TEXT("no"),
                Decision.bPreserve ? TEXT("yes") : TEXT("no"),
                *Decision.DecidedBy,
                World ? *World->GetName() : TEXT("(unresolved)"));
        }

        // Two conditions: the game's own "does this damage type kill plants" switch, and the save saying this
        // cause should be preserved. Everything else keeps vanilla behaviour.
        if (!bRemovesFoliage || !Decision.bPreserve) { return; }
        NoteStart(GExplosion, World, ECause::Explosion, DamageCauser);
    }

    static void OnProcessDamage_After(UFGRadialDamageType* /*Self*/, const FHitResult& /*HitResult*/,
        AController* /*Instigator*/, AActor* /*DamageCauser*/, float /*DamageAmount*/, TArray<AActor*> /*IgnoredActors*/)
    {
        NoteEnd(GExplosion, ResolveWorld(nullptr, nullptr));
    }

    // ------------------------------------------------------------- the vehicle side
    // The game runs this step every tick a vehicle exists, so the first live test filled the log with 19,610 copies
    // of this line (_scratch/probe76-out.txt). The evidence it carries - that a player vehicle is a wheeled vehicle
    // and that the step runs at all - needs saying once per kind, not sixty times a second. The count is what the
    // mod acts on; the logging is for the test rounds only.
    //
    // Once per class, not three times per process: round 13 drove a second vehicle type into bushes and the log had
    // 23,251 decisions naming the Truck setting but not one line naming the vehicle it was decided for, because the
    // three lines were spent on the first vehicle of the first session. Which class matched which key is the thing
    // a per-vehicle switch has to be checkable against, so every distinct class gets one line, up to ten of them.
    static TSet<FString> GVehicleClassesLogged;

    static void OnVehicleFoliageStep_Before(FVehicleStepScope& /*Scope*/, AFGWheeledVehicle* Self, float /*dt*/)
    {
        if (TraceEnabled() && Self && GVehicleClassesLogged.Num() < 10)
        {
            const FString Leaf = LeafClassName(Self);
            if (!Leaf.IsEmpty() && !GVehicleClassesLogged.Contains(Leaf))
            {
                GVehicleClassesLogged.Add(Leaf);
                UE_LOG(LogSaveTheTrees, Display,
                    TEXT("[STT] vehicle foliage step, first vehicle of this kind: vehicle=%s chain=%s world=%s"),
                    *Self->GetName(), *DescribeClassChain(Self),
                    Self->GetWorld() ? *Self->GetWorld()->GetName() : TEXT("(unresolved)"));
            }
        }
        NoteStart(GVehicle, Self ? Self->GetWorld() : nullptr, ECause::Vehicle, Self);
    }

    static void OnVehicleFoliageStep_After(AFGWheeledVehicle* Self, float /*dt*/)
    {
        NoteEnd(GVehicle, Self ? Self->GetWorld() : nullptr);
    }

    // ------------------------------------------------------------- the collectible plants (actors, not foliage)
    // The paleberry, nut and mushroom plants are not foliage instances at all. Live test 3 asked the game itself
    // and got the answer (_scratch/stt-round3-analysis.txt): the survey found a bush in the player's own save as
    //   BP_BerryBush_C <- BP_Edible_C <- BP_Pickup_C <- FGItemPickup <- FGStaticReplicatedActor <- Actor
    // i.e. an AFGItemPickup (Source/FactoryGame/Public/FGItemPickup.h), an actor in the level rather than an
    // instance in a foliage cell. Nothing in AFGFoliageRemovalSubsystem can reach one of those, which is why the
    // first two rounds of this mod's plant protection did nothing for them.
    //
    // AFGItemPickup declares no health component and no TakeDamage override, and a hook on
    // UFGHealthComponent::TakeDamage produced no plant lines at all in that session (probe76 counted zero), so the
    // game's own entry point for these is the engine's: AActor::TakeDamage
    // (Engine/Source/Runtime/Engine/Classes/GameFramework/Actor.h:3641). A Blueprint has no C++ override, so the
    // engine implementation runs and broadcasts the Blueprint's damage handling from inside it; hooking it here
    // covers every plant of this kind at once, and it is handed the causer, so the cause is read from the
    // causer's class chain exactly like the explosion rule - no time window involved.
    //
    // AActor::Destroy (:2340) is kept as a second net, because the game may also simply remove the actor instead
    // of damaging it. Returning false from it is the engine's own "indestructible, not destroyed" answer, so the
    // actor stays. It has no causer argument, so that one is decided by whether one of the cause windows above is
    // open. AActor::EndPlay is hooked for logging only: if a plant still disappears with neither veto firing, the
    // reason it is being torn down is the next piece of evidence.
    using FActorTakeDamageScope =
        TCallScope<float(*)(AActor*, float, const FDamageEvent&, AController*, AActor*)>;
    using FActorDestroyScope = TCallScope<bool(*)(AActor*, bool, bool)>;
    using FEndPlayMember = void(AActor::*)(EEndPlayReason::Type);
    using FEndPlayScope = TCallScope<void(*)(AActor*, EEndPlayReason::Type)>;

    // Whether the cause window open right now says to preserve for this kind of cause. Destroy and EndPlay carry no
    // causer argument, so they have to read the decision already made when the window opened - a decision that was
    // made per type with the causer in hand, which is exactly why those windows exist.
    static bool WindowPreserves(ECause Cause)
    {
        const FCauseWindow& Window = (Cause == ECause::Vehicle) ? GVehicle : GExplosion;
        return Window.bPreserve;
    }

    // The exclusions are checked first, so a plant whose name happens to share a word with something that must stay
    // destructible keeps vanilla behaviour instead of being silently protected.
    // "Edible" is the game's own base class for the harvestable plants - the round-3 survey showed BP_BerryBush
    // deriving from BP_Edible - so the rule covers that family instead of the handful of species names this mod was
    // guessing at. Guessing a species list is the mistake that left the trees destructible in live test 1. Anything
    // that passes the name gate but matches none of these still logs protected=NO, so an unseen family is one line
    // in the log rather than another silent failure.
    static bool ProtectedPlantChain(const FString& Chain)
    {
        static const TCHAR* NeverCovered[] = { TEXT("Spore"), TEXT("GasPillar"), TEXT("Destructible"),
            TEXT("Rock"), TEXT("Creature"), TEXT("Character"), TEXT("Vehicle"), TEXT("Buildable") };
        static const TCHAR* Covered[] = { TEXT("Edible"), TEXT("BerryBush"), TEXT("NutBush"), TEXT("Shroom"),
            TEXT("WeirdAlienThing") };
        for (const TCHAR* Name : NeverCovered) { if (Chain.Contains(Name)) { return false; } }
        for (const TCHAR* Name : Covered) { if (Chain.Contains(Name)) { return true; } }
        return false;
    }

    // The cheap gate. TakeDamage / Destroy / EndPlay run for every actor in the game, so the class-chain walk -
    // which is the only reliable way to tell a plant from a rock - is only paid for when the actor's own class
    // name looks botanical. "Edible" is in the list because that is the game's own word for these plants
    // (BP_Edible is what BP_BerryBush derives from).
    static bool NameLooksLikePlantActor(const AActor* Actor)
    {
        if (!Actor || !Actor->GetClass()) { return false; }
        static const TCHAR* Keywords[] = { TEXT("Berry"), TEXT("Nut"), TEXT("Shroom"), TEXT("Mushroom"),
            TEXT("Edible"), TEXT("WeirdAlien"), TEXT("Spore") };
        const FString ClassName = Actor->GetClass()->GetName();
        for (const TCHAR* Keyword : Keywords) { if (ClassName.Contains(Keyword)) { return true; } }
        return false;
    }

    static bool IsProtectedPlantActor(const AActor* Actor)
    {
        return NameLooksLikePlantActor(Actor) && ProtectedPlantChain(DescribeClassChain(Actor));
    }

    // Which of the two causes is in flight for an actor-level event, and what the save says about it. With a
    // causer (the damage path) the cause is read from its class chain and the settings are asked with that causer
    // in hand; without one (the removal path) the answer comes from the window of the cause in flight.
    struct FPlantDecision
    {
        ECause Cause = ECause::None;
        bool bProtect = false;
    };

    // At the actor level there is no mShouldRemoveFoliage flag to ask, so only causes this mod can name by class
    // count as causes: a creature, the player, or equipment it does not know keeps vanilla behaviour rather than
    // being protected by a guess. The chain of a plant hit by something unnamed is still logged by the caller, so a
    // cause that ought to be named becomes visible instead of turning into a bug report.
    static ECause ClassifyActorDamageCause(const AActor* DamageCauser)
    {
        if (!DamageCauser) { return ECause::None; }
        const FString Chain = DescribeCauseChain(DamageCauser);
        // The tractor chain was confirmed in live test 3: BP_Tractor_C <- BP_WheeledVehicle_C <- FGWheeledVehicle.
        // Trains (AFGRailroadVehicle) and drones (AFGDroneVehicle) are not wheeled vehicles and have no foliage
        // path in the game at all, so they never reach here.
        if (Chain.Contains(TEXT("WheeledVehicle"))) { return ECause::Vehicle; }
        for (const FCauseRule& Rule : GCauseRules)
        {
            if (Rule.Cause == ECause::Explosion && Chain.Contains(Rule.Name)) { return ECause::Explosion; }
        }
        return ECause::None;
    }

    static FPlantDecision DecideForPlantActor(const AActor* PlantActor, const AActor* DamageCauser)
    {
        FPlantDecision Decision;
        UWorld* World = PlantActor ? PlantActor->GetWorld() : nullptr;

        if (DamageCauser)
        {
            const ECause Cause = ClassifyActorDamageCause(DamageCauser);
            if (Cause == ECause::None) { return Decision; }
            Decision.bProtect = DecidePreserve(World, Cause, DamageCauser).bPreserve;
            if (Decision.bProtect) { Decision.Cause = Cause; }
            return Decision;
        }

        const ECause Cause = ActiveCauseFor(World);
        if (Cause != ECause::None && WindowPreserves(Cause))
        {
            Decision.Cause = Cause;
            Decision.bProtect = true;
        }
        return Decision;
    }

    static void OnActorTakeDamage_Before(FActorTakeDamageScope& Scope, AActor* Self, float DamageAmount,
        const FDamageEvent& /*DamageEvent*/, AController* /*InstigatedBy*/, AActor* DamageCauser)
    {
        if (!NameLooksLikePlantActor(Self)) { return; }
        const FString Chain = DescribeClassChain(Self);
        const bool bKnownPlant = ProtectedPlantChain(Chain);
        const FPlantDecision Decision = bKnownPlant ? DecideForPlantActor(Self, DamageCauser) : FPlantDecision();
        if (TraceEnabled())
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] plant damage: actor=%s chain=%s causer=%s protected=%s amount=%.1f -> %s"),
                Self ? *Self->GetName() : TEXT("(none)"), *Chain,
                DamageCauser ? *DamageCauser->GetName() : TEXT("(none)"),
                bKnownPlant ? TEXT("yes") : TEXT("NO"), DamageAmount,
                Decision.bProtect ? *FString::Printf(TEXT("VETOED by %s"), CauseName(Decision.Cause))
                                  : TEXT("allowed"));
        }
        // 0.0f is "no damage was applied", which is the engine's own answer for an actor that cannot be hurt.
        if (Decision.bProtect) { Scope.Override(0.0f); }
    }

    static void OnActorDestroy_Before(FActorDestroyScope& Scope, AActor* Self, bool /*bNetForce*/, bool /*bShouldModifyLevel*/)
    {
        if (!NameLooksLikePlantActor(Self)) { return; }
        const FString Chain = DescribeClassChain(Self);
        const bool bKnownPlant = ProtectedPlantChain(Chain);
        const FPlantDecision Decision = bKnownPlant ? DecideForPlantActor(Self, nullptr) : FPlantDecision();
        if (TraceEnabled())
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] plant destroy: actor=%s chain=%s protected=%s -> %s"),
                Self ? *Self->GetName() : TEXT("(none)"), *Chain,
                bKnownPlant ? TEXT("yes") : TEXT("NO"),
                Decision.bProtect ? *FString::Printf(TEXT("VETOED by %s"), CauseName(Decision.Cause))
                                  : TEXT("allowed"));
        }
        if (Decision.bProtect) { Scope.Override(false); }
    }

    // Logging only. If a plant disappears with no damage line and no destroy line, this names the reason the
    // engine is tearing it down, which is the next thing worth knowing.
    static void OnActorEndPlay_Before(FEndPlayScope& /*Scope*/, AActor* Self, EEndPlayReason::Type EndPlayReason)
    {
        if (!TraceEnabled() || !NameLooksLikePlantActor(Self)) { return; }
        UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] plant end play: actor=%s chain=%s reason=%d"),
            Self ? *Self->GetName() : TEXT("(none)"), *DescribeClassChain(Self), (int32)EndPlayReason);
    }

    // Same trick for the other protected member: AActor::EndPlay (Actor.h:2145) cannot be named by any of the
    // SUBSCRIBE_* macros from outside the class. Inside the derived type the member must still be named through
    // THAT type (&FActorEndPlayAccess::EndPlay, not &AActor::EndPlay): that is what [class.access.base] asks
    // for, clang says so and MSVC lets it pass, which is how it survived 4 Windows test rounds and failed on the
    // first Linux cross-compile. The pointer-to-member type is unchanged by the spelling, so HookInvoker's first
    // template argument stays void(AActor::*)(EEndPlayReason::Type).
    struct FActorEndPlayAccess : public AActor
    {
        static void Install(void (*Before)(FEndPlayScope&, AActor*, EEndPlayReason::Type), TArray<FDelegateHandle>& OutHandles)
        {
            using Invoker = HookInvoker<FEndPlayMember, &FActorEndPlayAccess::EndPlay>;
            Invoker::InstallHook(TEXT("AActor::EndPlay"), GetDefault<AActor>());
            OutHandles.Add(Invoker::AddHandlerBefore(Before));
        }
    };

    // Names the protected member so the hook can be installed; never instantiated, never constructed. Named through
    // this type for the same [class.access.base] reason as FActorEndPlayAccess above.
    struct FVehicleFoliageStepAccess : public AFGWheeledVehicle
    {
        static void Install(void (*Before)(FVehicleStepScope&, AFGWheeledVehicle*, float),
            void (*After)(AFGWheeledVehicle*, float), TArray<FDelegateHandle>& OutHandles)
        {
            using Invoker = HookInvoker<FVehicleStepMember, &FVehicleFoliageStepAccess::TickPendingVehicleCollisions>;
            Invoker::InstallHook(TEXT("AFGWheeledVehicle::TickPendingVehicleCollisions"), GetDefault<AFGWheeledVehicle>());
            OutHandles.Add(Invoker::AddHandlerBefore(Before));
            OutHandles.Add(Invoker::AddHandlerAfter(After));
        }
    };

    // ------------------------------------------------------------- the removal side
    // All four sinks are guarded, and all foliage is protected while a cause window is open: the first live test
    // showed that the game's own tags leave out exactly the plants that were meant to be safe.
    static void OnRemoveFoliageInstance_Before(FRemoveInstanceScope& Scope, AFGFoliageRemovalSubsystem* Self,
        UHierarchicalInstancedStaticMeshComponent* Component, int32 InstanceId, FTransform* /*OutTransform*/)
    {
        const ECause Cause = ActiveCauseFor(Self ? Self->GetWorld() : nullptr);
        if (Cause == ECause::None) { return; }
        if (TraceEnabled())
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] sink RemoveFoliageInstance(component, %d) -> VETOED by %s  %s"),
                InstanceId, CauseName(Cause), *DescribeFoliage(Self, Component));
        }
        Scope.Override(false);   // the bool sinks have Override(), not Cancel() - see the note above
    }

    static void OnRemoveFoliageInstanceStableId_Before(FRemoveStableIdScope& Scope, AFGFoliageRemovalSubsystem* Self,
        APlayerController* /*Instigator*/, FFoliageInstanceStableId StableId)
    {
        const ECause Cause = ActiveCauseFor(Self ? Self->GetWorld() : nullptr);
        if (Cause == ECause::None) { return; }
        // The stable id may name foliage whose cell is not streamed in, so there may be no component to describe.
        // It is still foliage, so it is protected either way.
        UHierarchicalInstancedStaticMeshComponent* Component = Self ? Self->GetHISM(StableId) : nullptr;
        if (TraceEnabled())
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] sink RemoveFoliageInstance(stableId) -> VETOED by %s  %s"),
                CauseName(Cause),
                Component ? *DescribeFoliage(Self, Component) : TEXT("(component not resolved, no cell loaded)"));
        }
        Scope.Override(false);
    }

    static void OnRemoveFoliageInstances_Before(FRemoveInstancesScope& Scope, AFGFoliageRemovalSubsystem* Self,
        APlayerController* /*Instigator*/, UHierarchicalInstancedStaticMeshComponent* HISM,
        const TArray<int32>& InstanceIds, TArray<FTransform>* /*OutRemovedTransforms*/)
    {
        const ECause Cause = ActiveCauseFor(Self ? Self->GetWorld() : nullptr);
        if (Cause == ECause::None) { return; }
        if (TraceEnabled())
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] sink RemoveFoliageInstances(%d instances) -> VETOED by %s  %s"),
                InstanceIds.Num(), CauseName(Cause), *DescribeFoliage(Self, HISM));
        }
        Scope.Override(false);
    }

    static void OnRemoveFoliageInstanceHashes_Before(FRemoveHashesScope& Scope, AFGFoliageRemovalSubsystem* Self,
        APlayerController* /*Instigator*/, FIntVector /*Cell*/, const UFoliageType* FoliageType,
        const TSet<uint32>& InstanceHashes)
    {
        const ECause Cause = ActiveCauseFor(Self ? Self->GetWorld() : nullptr);
        if (Cause == ECause::None) { return; }
        if (TraceEnabled())
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] sink RemoveFoliageInstanceHashes(%d hashes) -> VETOED by %s  type=%s"),
                InstanceHashes.Num(), CauseName(Cause), FoliageType ? *FoliageType->GetName() : TEXT("(unknown)"));
        }
        Scope.Cancel();   // this one returns void, so it is cancelled
    }

    // ------------------------------------------------------------- one-shot inventory dump
    // GetFoliageWithinRadius(location, radius, TMap<UHISM*, TArray<int32>>&) and GetFoliageType are public
    // (FGFoliageRemovalSubsystem.h:261-262, :346), so what flora exists near the player and how the game tags it
    // can be reported without access transformers and without the player doing anything.
    static void DumpFoliageInventory(UWorld* World)
    {
        if (!World) { return; }
        AFGFoliageRemovalSubsystem* Subsystem = AFGFoliageRemovalSubsystem::Get(World);
        if (!Subsystem)
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] inventory: no foliage removal subsystem in this world"));
            return;
        }
        APlayerController* PC = World->GetFirstPlayerController();
        APawn* Pawn = PC ? PC->GetPawn() : nullptr;
        if (!Pawn)
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] inventory: no pawn yet, skipping the dump"));
            return;
        }

        const FVector Centre = Pawn->GetActorLocation();
        constexpr float Radius = 8000.0f;  // 80 m
        TMap<UHierarchicalInstancedStaticMeshComponent*, TArray<int32>> Found;
        if (!Subsystem->GetFoliageWithinRadius(Centre, Radius, Found))
        {
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] inventory: no foliage within %.0f m of the player (%s)"),
                Radius, *World->GetName());
            return;
        }

        TMap<FString, TPair<int32, FString>> ByType;
        for (const TPair<UHierarchicalInstancedStaticMeshComponent*, TArray<int32>>& Pair : Found)
        {
            UFoliageType* Type = Subsystem->GetFoliageType(Pair.Key);
            const FString Key = Type ? Type->GetName() : TEXT("(unknown)");
            TPair<int32, FString>& Entry = ByType.FindOrAdd(Key);
            Entry.Key += Pair.Value.Num();
            if (Entry.Value.IsEmpty()) { Entry.Value = DescribeIdentifiers(Pair.Key); }
        }
        UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] inventory: %d foliage components within %.0f m of the player, %d distinct types (all of them protected by this mod)"),
            Found.Num(), Radius, ByType.Num());
        int32 Printed = 0;
        for (const TPair<FString, TPair<int32, FString>>& Pair : ByType)
        {
            if (Printed++ >= 60) { UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] inventory: ...truncated")); break; }
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT]   flora %s instances=%d identifiers=%s"),
                *Pair.Key, Pair.Value.Key, *Pair.Value.Value);
        }
    }

    // The other half of the survey: the plants that are NOT foliage. Their class chains are what the protected
    // name list is built from, so printing them turns any name I have not listed into one log line - the same
    // trick that found BP_Rebar_Explosive after the asset index said something else.
    static void DumpPlantActors(UWorld* World)
    {
        if (!World) { return; }
        APlayerController* PC = World->GetFirstPlayerController();
        APawn* Pawn = PC ? PC->GetPawn() : nullptr;
        if (!Pawn) { return; }
        const FVector Centre = Pawn->GetActorLocation();
        constexpr float Radius = 8000.0f;  // 80 m, the same survey radius as the foliage inventory

        // Cheap pre-filter on the Blueprint's own class name before any class chain is built, because this walks
        // every actor in the level once.
        static const TCHAR* Keywords[] = { TEXT("Berry"), TEXT("Nut"), TEXT("Shroom"), TEXT("Mushroom"),
            TEXT("Spore"), TEXT("Destructible"), TEXT("WeirdAlien"), TEXT("Edible"), TEXT("Pickup") };
        TMap<FString, int32> Counted;
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            AActor* Actor = *It;
            if (!Actor || !Actor->GetClass()) { continue; }
            const FString ClassName = Actor->GetClass()->GetName();
            bool bInteresting = false;
            for (const TCHAR* Keyword : Keywords) { if (ClassName.Contains(Keyword)) { bInteresting = true; break; } }
            if (!bInteresting) { continue; }
            if (FVector::DistSquared(Actor->GetActorLocation(), Centre) > Radius * Radius) { continue; }
            Counted.FindOrAdd(DescribeClassChain(Actor))++;
        }
        UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] plant actors: %d distinct kinds within %.0f m (only chains matching the protected list are covered)"),
            Counted.Num(), Radius);
        int32 Printed = 0;
        for (const TPair<FString, int32>& Pair : Counted)
        {
            if (Printed++ >= 40) { UE_LOG(LogSaveTheTrees, Display, TEXT("[STT] plant actors: ...truncated")); break; }
            UE_LOG(LogSaveTheTrees, Display, TEXT("[STT]   actor x%d protected=%s chain=%s"),
                Pair.Value, ProtectedPlantChain(Pair.Key) ? TEXT("yes") : TEXT("NO"), *Pair.Key);
        }
    }

    // What the session settings manager actually holds for every key, once the world is up. Read from the same
    // path the hooks use (ResolveSetting), so this is what the mod would act on, not what the menu shows. It is
    // the evidence for the persistence question: after a save and reload, a key listed here as being at its
    // default when the player had changed it means the chosen value never reached the loaded session - and
    // comparing that with the SessionSettings option in the travel URL of the same log says whether the write
    // into the save or the read back out of it is what failed.
    static void DumpSettingsSnapshot(UWorld* World)
    {
        if (!World) { return; }
        int32 Differing = 0;
        FString Detail;
        for (const FSaveTheTreesSetting& Row : USaveTheTreesGameInstanceModule::AllSettings())
        {
            const bool bValue = ResolveSetting(World, Row.Id);
            if (bValue == Row.DefaultOn) { continue; }
            ++Differing;
            Detail += FString(Row.Id);
            Detail += bValue ? TEXT("=on ") : TEXT("=off ");
        }
        UE_LOG(LogSaveTheTrees, Display,
            TEXT("[STT] settings as the mod sees them: %d of %d differ from their default (%s)"),
            Differing, USaveTheTreesGameInstanceModule::AllSettings().Num(),
            Detail.IsEmpty() ? TEXT("none") : *Detail);
    }

    // OnPostWorldInitialization is void(UWorld*, UWorld::InitializationValues) in this engine version.
    static void OnPostWorldInit(UWorld* World, UWorld::InitializationValues /*InitializationValues*/)
    {
        if (!TraceEnabled() || !World || !World->IsGameWorld()) { return; }
        // Foliage cells stream in as the world loads, so wait before taking the inventory.
        FTimerHandle Handle;
        TWeakObjectPtr<UWorld> WeakWorld(World);
        World->GetTimerManager().SetTimer(Handle, [WeakWorld]()
        {
            UWorld* W = WeakWorld.Get();
            DumpSettingsSnapshot(W);
            DumpFoliageInventory(W);
            DumpPlantActors(W);
        }, 15.0f, false);
    }
}

// ------------------------------------------------------------------ module lifecycle

// What the settings are worth from the mod's point of view, for anything outside this file - today that is the save
// carrier, which has to store what the mod would actually honour rather than what a widget happens to display. It is
// a plain pass-through to the same read the hooks use, on purpose: two ways to ask that question could disagree.
bool USaveTheTreesGameInstanceModule::ReadSettingValue(UWorld* World, const TCHAR* SettingId)
{
    // Qualified, because the read lives inside the mod's own namespace and this definition is outside it.
    return SaveTheTrees::ResolveSetting(World, SettingId);
}

USaveTheTreesGameInstanceModule::USaveTheTreesGameInstanceModule()
{
    // SML only instantiates a root module when its CDO says so (PluginModuleLoader.cpp:54).
    bRootModule = true;
}

// The settings are made here rather than authored as .uassets. That is not a shortcut: SML hands the game the
// objects themselves (Module/GameInstanceModule.cpp passes every entry of SessionSettings to
// USMLSessionSettingsRegistry::RegisterSessionSetting), so nothing needs them to be cooked content, and building
// them from the same table the hooks consult means the page a player sees cannot disagree with the code that obeys
// it. What each object must carry comes from SML's own validation of the hand-authored example
// (SessionSettings/SessionSetting.cpp, IsDataValid): StrId, DisplayName, ToolTip, at least one WidgetsToCreate
// entry with both a category and a sub-category, and an ApplyType - "this would crash the game at runtime".
// The checkbox control is the game's UFGUserSetting_CheckBox, whose DefaultCheckBoxValue is what a new save starts
// with. ShowInBuilds, ManagerTypeAvailability and IsSettingSessionWide are set by USMLSessionSetting's own
// constructor and PostLoad, so they are left alone.
void USaveTheTreesGameInstanceModule::RegisterSessionSettings()
{
    // Menu order inside a group follows the order of the table, which is why the masters come first in it. That
    // order is load-bearing for more than the display: a row hangs itself off its master below, so the master has
    // to have been created already.
    int32 OrderInExplosions = 0;
    int32 OrderInVehicles = 0;
    UFGUserSetting* MasterExplosion = nullptr;
    UFGUserSetting* MasterVehicle = nullptr;

    for (const FSaveTheTreesSetting& Row : AllSettings())
    {
        const bool bVehicleGroup = FCString::Strstr(Row.Id, TEXT("SaveTheTrees.Vehicle.")) != nullptr
            || FCString::Strcmp(Row.Id, SettingId_PreserveFromVehicles) == 0;
        const bool bIsMaster = FCString::Strcmp(Row.Id, SettingId_PreserveFromExplosions) == 0
            || FCString::Strcmp(Row.Id, SettingId_PreserveFromVehicles) == 0;

        // Named after its key, so a setting found in a crash or a dump is traceable to this table.
        FString ObjectName = FString(Row.Id);
        ObjectName.ReplaceInline(TEXT("."), TEXT("_"));
        USMLSessionSetting* Setting = NewObject<USMLSessionSetting>(this, *ObjectName, RF_Public | RF_Standalone);
        if (!Setting) { continue; }

        Setting->StrId = FString(Row.Id);
        Setting->DisplayName = FText::FromString(Row.DisplayName);
        // SML's validation calls an empty tooltip an error; a row with nothing to explain still needs a sentence.
        Setting->ToolTip = Row.ToolTip && *Row.ToolTip
            ? FText::FromString(Row.ToolTip)
            : FText::FromString(FString::Printf(TEXT("Whether %s may clear plants while this mod is installed."), Row.DisplayName));

        // Applying instantly is what makes a switch take effect the moment it is changed: every hook re-reads its
        // setting when a cause happens, so nothing is cached across a session.
        Setting->ApplyType = TSoftClassPtr<UFGUserSettingApplyType>(
            FSoftClassPath(TEXT("/Script/FactoryGame.FGUserSettingApplyType_UpdateInstantly")));

        UFGUserSetting_CheckBox* CheckBox = NewObject<UFGUserSetting_CheckBox>(Setting, TEXT("ValueSelector"));
        CheckBox->DefaultCheckBoxValue = Row.DefaultOn;
        Setting->ValueSelector = CheckBox;

        FSettingsWidgetLocationDescriptor Location;
        Location.CategoryClass = USaveTheTreesCategoryRoot::StaticClass();
        Location.SubCategoryClass = bVehicleGroup
            ? TSubclassOf<UFGUserSettingCategory>(USaveTheTreesCategoryVehicles::StaticClass())
            : TSubclassOf<UFGUserSettingCategory>(USaveTheTreesCategoryExplosions::StaticClass());
        Location.MenuPriority = bVehicleGroup ? static_cast<float>(10 * OrderInVehicles++)
                                             : static_cast<float>(10 * OrderInExplosions++);
        // The per-type switches belong to their master, not to the group in general: SubOptionTo is the game's own
        // field for a setting that is an option of another setting (FGUserSetting.h: "SubOptionTo"), which is the
        // relationship the code actually enforces - DecidePreserve answers no unless the master is off. A master
        // itself has no parent. If a master were ever listed after its rows the pointer is still null and the row
        // simply appears in the list on its own, so a table edit cannot produce a dangling reference.
        Location.SubOptionTo = bIsMaster ? nullptr : (bVehicleGroup ? MasterVehicle : MasterExplosion);
        if (bIsMaster)
        {
            if (bVehicleGroup) { MasterVehicle = Setting; }
            else { MasterExplosion = Setting; }
        }
        Setting->WidgetsToCreate.Add(Location);

        SessionSettings.Add(Setting);
    }
}

void USaveTheTreesGameInstanceModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    if (Phase == ELifecyclePhase::INITIALIZATION)
    {
        using namespace SaveTheTrees;

        // Fill the inherited SessionSettings array before the base class registers it: the base does its
        // RegisterDefaultContent() at this same phase (Module/GameInstanceModule.cpp:30-37).
        RegisterSessionSettings();
        Super::DispatchLifecycleEvent(Phase);

        // The hooks are process-wide, not per game instance: a game instance module has no teardown phase, so a
        // second game session in the same process would otherwise subscribe the same handlers twice.
        static bool GHooksInstalled = false;
        const bool bFreshlyInstalled = !GHooksInstalled;
        if (bFreshlyInstalled)
        {
            GHooksInstalled = true;
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD(UFGRadialDamageType, ProcessDamage, &OnProcessDamage_Before));
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD_AFTER(UFGRadialDamageType, ProcessDamage, &OnProcessDamage_After));
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD_EXPLICIT(
                FRemoveInstanceMember, AFGFoliageRemovalSubsystem, RemoveFoliageInstance, &OnRemoveFoliageInstance_Before));
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD_EXPLICIT(
                FRemoveStableIdMember, AFGFoliageRemovalSubsystem, RemoveFoliageInstance, &OnRemoveFoliageInstanceStableId_Before));
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD(AFGFoliageRemovalSubsystem, RemoveFoliageInstances, &OnRemoveFoliageInstances_Before));
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD(AFGFoliageRemovalSubsystem, RemoveFoliageInstanceHashes, &OnRemoveFoliageInstanceHashes_Before));
            // The vehicle half: the game's own foliage step for wheeled vehicles (protected member, see above).
            FVehicleFoliageStepAccess::Install(&OnVehicleFoliageStep_Before, &OnVehicleFoliageStep_After, HookHandles);
            // The collectible plants, which are actors rather than foliage. AFGItemPickup and AFGStaticReplicated
            // Actor override none of these (checked: no TakeDamage / EndPlay / Destroy in either header), so the
            // engine implementations are the ones that run for a BP_BerryBush.
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD(AActor, TakeDamage, &OnActorTakeDamage_Before));
            HookHandles.Add(SUBSCRIBE_UOBJECT_METHOD(AActor, Destroy, &OnActorDestroy_Before));
            // AActor::EndPlay is protected, so it goes the same way as the vehicle's foliage step.
            FActorEndPlayAccess::Install(&OnActorEndPlay_Before, HookHandles);
            FWorldDelegates::OnPostWorldInitialization.AddStatic(&OnPostWorldInit);
        }

        // The hint about the flag belongs only on the quiet half of this line. Round 12's log read
        // "decision trace ON (add SaveTheTreesTrace for the per-cause lines)", which tells someone who already
        // passed the flag to do something they have already done.
        UE_LOG(LogSaveTheTrees, Display,
            TEXT("[STT] Save the Trees loaded: %d session setting(s) registered, %d hook(s) %s, decision trace %s%s"),
            SessionSettings.Num(), HookHandles.Num(), bFreshlyInstalled ? TEXT("installed") : TEXT("already installed earlier, not again"),
            TraceEnabled() ? TEXT("ON") : TEXT("off"),
            TraceEnabled() ? TEXT("") : TEXT("  (add SaveTheTreesTrace for the per-cause lines)"));
        return;
    }

    Super::DispatchLifecycleEvent(Phase);
}

// ------------------------------------------------------------------ the settings, in one place
//
// The ids, the player-facing text, the defaults and the asset paths for every switch. The name patterns that pick
// which of these applies to a given cause sit next to the rules that use them (SaveTheTrees::GCauseRules).
//
// Defaults follow design D10 as revised on 2026-12-29: every switch is on, so a fresh save protects everything the
// mod can protect, including the special Nobelisks. The user asked for that in place of the original
// "protect the basics, opt the specials in per type", which left a new save behaving inconsistently - a plain
// Nobelisk safe but a Cluster one not. A player who wants unmodded behaviour for one explosive turns that box off.
const TArray<FSaveTheTreesSetting>& USaveTheTreesGameInstanceModule::AllSettings()
{
    static const TArray<FSaveTheTreesSetting> Settings = {
        { TEXT("SaveTheTrees.PreserveFloraFromExplosions"),
          TEXT("Preserve flora from explosions"),
          TEXT("Plants are left standing when these explosions go off nearby. Turn this off to get unmodded "
               "behaviour back for every explosive at once."),
          true },
        { TEXT("SaveTheTrees.Explosion.BasicNobelisk"),
          TEXT("Basic Nobelisk"),
          TEXT("Nobelisks thrown from the Nobelisk Detonator."),
          true },
        { TEXT("SaveTheTrees.Explosion.ExplosiveRebar"),
          TEXT("Explosive Rebar"),
          TEXT("Rebar fired from the Rebar Gun."),
          true },
        { TEXT("SaveTheTrees.Explosion.Cluster"),
          TEXT("Cluster Nobelisk"),
          TEXT("The Cluster Nobelisk and the bomblets it scatters."),
          true },
        { TEXT("SaveTheTrees.Explosion.Gas"),
          TEXT("Gas Nobelisk"),
          TEXT("The Gas Nobelisk and the poison cloud it leaves behind."),
          true },
        { TEXT("SaveTheTrees.Explosion.Nuke"),
          TEXT("Nuclear Nobelisk"),
          TEXT("The Nuclear Nobelisk, and its fallout."),
          true },
        { TEXT("SaveTheTrees.Explosion.Shockwave"),
          TEXT("Shockwave Nobelisk"),
          TEXT("The Shockwave Nobelisk."),
          true },
        { TEXT("SaveTheTrees.PreserveFloraFromVehicles"),
          TEXT("Preserve flora from vehicles"),
          TEXT("Driving into plants leaves them standing. Only wheeled vehicles clear plants in this game - trains "
               "and drones do not."),
          true },
        { TEXT("SaveTheTrees.Vehicle.Tractor"),
          TEXT("Tractor"), TEXT(""), true },
        { TEXT("SaveTheTrees.Vehicle.Explorer"),
          TEXT("Explorer"), TEXT(""), true },
        { TEXT("SaveTheTrees.Vehicle.Truck"),
          TEXT("Truck"), TEXT(""), true },
        { TEXT("SaveTheTrees.Vehicle.FluidTruck"),
          TEXT("Fluid Truck"), TEXT(""), true },
        { TEXT("SaveTheTrees.Vehicle.Golfcart"),
          TEXT("Golf Cart"), TEXT(""), true },
        { TEXT("SaveTheTrees.Vehicle.Cyberwagon"),
          TEXT("Cyber Wagon"), TEXT(""), true },
    };
    return Settings;
}


// DELIBERATELY NOT DONE:
//  * Autonomous trains and drones. AFGTrain and AFGDroneVehicle are not AFGWheeledVehicle, so they are outside
//    the vehicle window. The requirement is player-driven vehicles; the log will show if the game removes foliage
//    through those paths too.
//  * Unsubscribing the hooks. They are installed once per process on purpose; both settings are read per
//    occurrence, so switching behaviour off takes effect immediately without touching the hooks.
