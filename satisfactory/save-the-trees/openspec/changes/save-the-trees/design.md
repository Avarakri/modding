# Design: Save the Trees

## Context

See `proposal.md` — Why. The technical constraints that shape the approach:

- Plants are not saved as actors. Their positions come from the map; the save only accumulates
  **foliage removal markers** produced by the chainsaw, hand-picking and Nobelisk explosions
  ([docs.ficsit.app](https://docs.ficsit.app/satisfactory-modding/latest/Development/Satisfactory/Chainsawable.html)).
  So "don't destroy the tree" means "don't let the game record that it was removed".
- The game already classifies plants for its own purposes (foliage identifiers / foliage resource
  classes used by the chainsaw and by removal), and Spore Flowers and Gas Pillars are *not* in that
  class — they are their own removable objects, destroyed by Nobelisk/Explosive Rebar
  ([satisfactory.wiki.gg](https://satisfactory.wiki.gg/wiki/Spore_Flower),
  [Gas Pillar](https://satisfactory.wiki.gg/wiki/Gas_Pillar)). That classification is what the
  protected/excluded split in the specs can hang on.
- There is no documented public hook for "an explosion is about to remove a plant". Plant Safe Vehicles
  proves the vehicle side is reachable through SML **Access Transformers**
  (`BlueprintReadWrite=(Class="/Script/FactoryGame.FGWheeledVehicle", Property="mFoliageCollideBox")`,
  [repo](https://github.com/budak7273/PlantSafeVehicles/blob/main/Config/AccessTransformers.ini)),
  and it ships as an asset/Blueprint-only mod — a useful existence proof for the toolchain, not a
  solution for the explosion half.
- Session Settings are per-save, replicated to all players, stored through the map travel URL, and
  registered from the mod's Game Instance Module
  ([docs.ficsit.app](https://docs.ficsit.app/satisfactory-modding/latest/Development/ModLoader/SMLSessionSettings.html)).
- Multiplayer rules to respect: never use player controller index 0, gate world changes on authority,
  use Remote Call Objects only for client→server and replicated subsystems for server→client
  ([Multiplayer Basics](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/3-BasicMultiplayer.html)).

## Goals / Non-Goals

**Goals (design level)**

- One decision point in the mod that answers "may this plant be removed by this cause?" so both
  protected source groups behave identically and one setting governs each group.
- Zero writes to the save beyond Session Settings values; no new savegame structures, no custom
  spawners, no world edits at load time.
- Behaviour that is correct when the mod runs on a dedicated server with unmodified clients.

**Non-Goals (design level)**

- No restoration, regrowth, or "undo" of past removals; no interaction with the save's existing
  removal markers.
- No change to explosion damage, radii, creatures, or any equipment other than the vehicle's
  plant-destroying collider.
- No per-species allow/deny list UI, no per-player settings, no command-line/cheat interface.

## Decisions

### D1. Interfere with the plant-removal step, not with explosion damage

Stop the game's own plant-removal decision from firing, at the narrowest point that still knows what
caused it. Evidence for every API name below is in `_scratch/spike-flora-removal.md` (source read at
`0170e5f`); the starter project's `.cpp` files are auto-generated stubs, so call sites still need a
runtime check (task 2).

- *Why:* removal of flora is not a health/damage outcome — it is the game recording a removal. Filtering
  at that step leaves explosion damage to creatures, boulders, structures and Nobelisk chain reactions
  untouched, which is exactly what the specs pin down. It also gives one shared rule for explosions and
  vehicles.
- *Alternative — make flora explosion-immune / raise their durability:* rejected; flora are not removed
  through normal damage handling, and touching damage traits risks side effects on other weapons and on
  creatures.
- *Alternative — put plants back after the blast (respawn/restore):* rejected; it fights the removal-marker
  model, and restoration mods already show the visible artefacts of that approach (ghost plants until a
  save/reload, Gardener Toolkit). It is also a non-goal.
- *What the game headers show (read on 2026-12-28, `_scratch/game-api-notes.md`):* the sink is
  `AFGFoliageRemovalSubsystem` (`AInfo` + `IFGSaveInterface`), whose `RemoveFoliageInstance` /
  `RemoveFoliageInstances` / `RemoveFoliageInstanceHashes` are documented as “Removes a foliage instance
  from the hism. Handles Replication and save data”, and whose save data is a cell→foliage-type map —
  exactly the removal-marker model. World plants are `UHierarchicalInstancedStaticMeshComponent`
  instances of a `UFoliageType`, not per-plant actors, which is why “make the plant actor invulnerable”
  was never an option.
- *The sink, confirmed:* `AFGFoliageRemovalSubsystem` (`AInfo` + `IFGSaveInterface`) with
  `RemoveFoliageInstance` / `RemoveFoliageInstances` / `RemoveFoliageInstanceHashes` (“Removes a foliage
  instance from the hism. Handles Replication and save data”), save data keyed by cell → `UFoliageType*`.
  Those `Remove*` functions are plain C++ (no `UFUNCTION`), `static bool IsRemovable( const UFoliageType* )`
  takes no cause, and `FOnFoliageInstanceRemoved` fires after the fact — so the sink itself offers no
  per-cause gate and no Blueprint wrapper.
- *The per-cause gates the game does have:* (1) `UFGRadialDamageType` carries
  `bool mShouldRemoveFoliage` (“Should this damage remove foliage when applied?”), and each explosive
  actor declares its own `TSubclassOf<UDamageType> mDamageType` (see `AFGC4Explosive`); (2) foliage is
  tagged with cause-specific `UFGFoliageIdentifier` classes — `_ExplosiveDestroyable` (“Will be destroyed
  by explosives”), `_VehicleDestroyable` (“Will be destroyed by a vehicle that runs over it”), plus
  `_Chainsawable`, `_Pickupable`, `_RemovableByBuildings`.
- *Veto point, in order of preference:* (a) the damage-type instance of the specific explosion for the
  explosion half, and the vehicle's own foliage collider for the vehicle half (D3); (b) if (a) cannot
  distinguish plain Nobelisk / Explosive Rebar from the special variants, guard the sink in C++ with a
  short-lived “current cause” marker set by the explosion path; (c) never restore plants after removal.
- *Mechanism, confirmed against SML 3.12.1 on 2026-12-28 (`_scratch/sml-api-notes.md` §5a):* the native
  hooking header (`Mods/SML/Source/SML/Public/Patching/NativeHookManager.h`) gives a *before*-handler a
  `TCallScope` with `Cancel()` (skip the original body), `Override(value)` (skip it and return a value),
  `ShouldForwardCall()`, and `Scope(args…)` to run the original with modified arguments — so both halves of
  the veto are expressible. `ProcessDamage` also performs the damage and destructible damage, so `Cancel()`
  there would silence the explosion too; the shape that satisfies “interfere with the plant-removal step,
  not with explosion damage” is the option-(b) pair: a *before* hook on `UFGRadialDamageType::ProcessDamage`
  that only records the cause, plus a *before* hook on the `AFGFoliageRemovalSubsystem` `Remove*` sink that
  calls `Cancel()` for protected flora. Which `Remove*` overload each caller uses is still a runtime question
  (task 2).

### D2. Identify protection by the game's own flora classification, minus two exclusions

> **Superseded by D7.1** after live test 1: the tag-based rule under-protected (trees and the collectible
> plants were left destructible while bushes were protected). Kept for the reasoning it records.

Protected = anything the game treats as foliage/flora, including collectible plants; excluded = Spore
Flowers and Gas Pillars by their own classes.

- *Why:* the game's classification covers every species and every future map change for free. The
  relevant tags exist already: `_ExplosiveDestroyable` and `_VehicleDestroyable` name exactly the plants
  an explosion or a vehicle may destroy, while `_Chainsawable` / `_Pickupable` / `_RemovableByBuildings`
  cover the interactions the specs require to keep working, so leaving those untouched is the default.
- *The two exclusions are structural, not a list:* `AFGSporeFlower` is an `AFGStaticReplicatedActor` and
  `AFGGasPillar` is an `AFGDestructibleActor` — actors destroyed through the destructible path
  (`UFGDamageType::mShouldDamageDestructible`), not through the foliage subsystem. Staying inside the
  foliage path keeps them destructible and their poison gas intact without any extra code; task 2.4 only
  has to confirm it.
- *Alternative — enumerate species blueprints:* rejected; ~hundreds of assets, easy to miss one, and the
  user's decision was "all world flora, one group".

### D3. Vehicles: switch off the vehicle's own foliage collider

> **Superseded by D7.3** after live test 1: the vehicle removes plants inside its own tick, so the sink guard
> described here as the fallback is now the primary mechanism. Kept for the API facts it records.

`AFGWheeledVehicle` (Public/WheeledVehicles/FGWheeledVehicle.h) already owns a dedicated foliage
interaction: `UPROPERTY(EditDefaultsOnly) TObjectPtr<UBoxComponent> mFoliageCollideBox` (“Collision box
for detecting overlaps with foliage only. Shape modified in BP”) plus
`UFUNCTION(BlueprintPure) UBoxComponent* GetFoliageCollideBox()`. Drive the vehicle half by disabling
that component per vehicle when the setting is on — the same shape as the published Plant Safe Vehicles
mod — instead of filtering removals. If disabling it turns out to be insufficient (the vehicle removes
plants on another path), fall back to the D1 sink guard.

- *Why:* the box exists solely for foliage overlap, so switching it off is the smallest possible change
  and cannot affect anything else the vehicle does; the route is proven by a published mod; and trains
  are separate (`AFGRailroadVehicle`), so the spec's “trains behave as unmodded” scenario follows from
  the class split, which task 2.6 still checks in game.
- *Consequence to accept:* driving over a beryl nut or paleberry no longer harvests it (the drop comes
  with the removal). Picking it by hand still works, and the spec asks for exactly that.
- *Alternative — filter vehicle-caused removals at the sink instead:* kept as the fallback above; it adds
  a cause-marker path shared with explosions and is harder to reason about when the vehicle logic lives in
  the shipped binary.

### D4. Configuration = two SML Session Settings, default on

`SaveTheTrees.PreserveFloraFromExplosions` (bool, default true) and
`SaveTheTrees.PreserveFloraFromVehicles` (bool, default true), under a "Save the Trees" category with a
"Flora Protection" sub-category, registered in the Game Instance Module.

- *Why:* the requirement is a per-save rule shared by everyone. Session Settings are replicated,
  editable by any player, and stored with the save; the mod reads them only where the world is decided,
  so the host/dedicated server is authoritative without any custom replication code.
- *Alternative — Mod Configuration (per installation):* rejected; a per-installation value would let two
  players in one session disagree, which the settings spec forbids.
- *Alternative — Remote Call Object for setting changes:* rejected; SML already replicates Session
  Settings, so an RCO would be duplicate machinery.

### D5. Authority, build targets and toolchain

The decision is taken where the removal is decided — on the authoritative side (host or dedicated
server). No client-side pre-prediction of plant removal, no `Get Player Controller(0)`, no local-player
assumptions.

Build targets are phased. The first build covers `Windows`, with `WindowsServer` as a check that nothing
assumes a local player, following the starter project's `AllModTargets`. `LinuxServer` — and with it the UE
Cross-Compile Toolchain v25 (clang-18.1.0) — is deferred: the user plays solo and co-op, and asked to keep
dedicated-server support possible rather than build it now. Published mods are expected to run on dedicated
servers, so if the mod is ever released the Linux target returns before that release; nothing in this design
depends on Windows-only behaviour, so the deferral costs no rework.

Compiler toolchain: build with the **Visual Studio 2022** MSVC already installed on this machine. Visual
Studio 2026 is also installed but has no C++ toolset at all, so using it would mean installing more, not
less, and the modding docs state this game version works best with 2022. Probes and the exact component
state: `_scratch/install-plan.md`.

### D6. Toolchain and implementation form

Blueprint-only mod content plus `Config/AccessTransformers.ini`, on the Satisfactory modding starter
project (Unreal 5.x with the FactoryGame module), pinned to the SML and game build the user installs —
SMR data on 2026-12-20 shows current releases declaring `sml_version: ^3.12.1` and game build
`>=588266 <588267`, which is the starting point to confirm.

- *Why:* Access Transformers and Blueprint keep a small mod cheap, and the vehicle fallback (D3) is
  proven to work that way.
- *Revised by the source read (2026-12-28, `_scratch/spike-flora-removal.md`):* the removal sinks on
  `AFGFoliageRemovalSubsystem` have no `UFUNCTION` reflection, so a Blueprint-only mod cannot wrap them,
  and their only notifications fire after removal. The reachable Blueprint surface is `GetFoliageCollideBox`
  (`BlueprintPure`) and `UFGRadialDamageType::ProcessDamage` (`UFUNCTION(BlueprintCallable)`, with the
  instigator and causer as arguments); `mShouldRemoveFoliage` is `BlueprintReadOnly`, so writing it needs
  an AccessTransformer or C++. Plan for **C++** in the module for the guard and Session Settings, with
  Blueprint/AccessTransformer access used where it already exists.

### D7. Revised after live test 1 (2026-12-28)

The first live session (`_scratch/test-report-1.md`) confirmed D1 end to end — vetoing the removal sinks leaves
damage, sound, particles, destructibles and save data untouched — and falsified two of the mechanisms below it.

**D7.1 Protect every plant the foliage system removes; drop the tag test.**
The tags are not a definition of "world flora": with the window open for all explosions, bushes were protected
while trees and the collectible plants were destroyed, which is only possible if those plants are reached through
the same sinks but do not carry `ExplosiveDestroyable`/`VehicleDestroyable`. The rule is therefore the one the
spec always stated — every removal through `AFGFoliageRemovalSubsystem` is vetoed while a covered cause is in
flight — with no per-species knowledge at all. Spore Flowers and Gas Pillars stay destructible because they are
actors, not foliage, so they never reach these sinks (confirmed in the same session: they were destroyed while
the flora around them survived). The tags are still logged, as evidence rather than as a rule.

**D7.2 Scope the explosion window by the causer's class, not by the damage type.**
The game has no C++ subclasses of `UFGRadialDamageType` (only the base class is exported by the installed
FactoryGame DLL) and a single shared `BP_RadialDamageType_Explosive`, so plain and special Nobelisks are not
distinguishable at the damage-type level — which is exactly why every variant behaved alike. They are
distinguishable by the actor that caused the damage: `BP_NobeliskExplosive` (basic) and `BP_RebarProjectile`
(Explosive Rebar) are covered; `BP_NobeliskClusterProjectile`, `BP_NobeliskGasCloud`, `BP_NobeliskShockwave`
and `BP_NobeliskNuke*` are not. Names come from the shipped asset index (`_scratch/probe53-out.txt`,
`probe56-out.txt`); the match walks the causer's class chain and lets a variant name win, and every radial
damage event is logged with that chain so a wrong name is one log line to correct.

**D7.3 Vehicles: guard the game's own foliage step for wheeled vehicles.**
`AFGWheeledVehicle::TickPendingVehicleCollisions(float)` — documented in the header as "Ticks foliage removal and
character ragdoll" — is where a vehicle removes plants, and it is exported by the installed game. A before/after
pair opens a vehicle cause window around it, with no grace period so the window cannot leak onto a plant the
pioneer cuts by hand. Disabling `mFoliageCollideBox` (D3) is not used: the overlap box is only the detector, the
removal happens in the tick, and a game instance module would have to track per-vehicle component state.
Trains and drones stay outside the rule because `AFGTrain`/`AFGDroneVehicle` are not `AFGWheeledVehicle`, which
is the split the vehicle spec's "trains behave as unmodded" scenario relies on.
- *Implementation note:* that method is `protected`, and every `SUBSCRIBE_UOBJECT_METHOD*` macro writes
  `&Class::Method`, which is a compile error (C2248) outside the class. The hook is installed through the same
  `HookInvoker<Signature, &Class::Method>` the macros use, from a never-instantiated derived accessor struct.

## Risks / Trade-offs

- **[Behaviour cannot be read from the starter project]** → `Source/FactoryGame/Private/**` bodies are
  auto-generated stubs, so the API surface and property names are reliable but call sites are not. Every
  mechanism this design leans on must be confirmed with logging in a running game before it is coded for
  real (task 2).
- **[The preferred veto points are per-cause switches the game already has, and they may be coarser than
  needed]** → `UFGRadialDamageType::mShouldRemoveFoliage` belongs to a damage type, and special Nobelisk
  variants may share one. Mitigation: key the guard on the causer (the projectile / equipment /
  `AFGC4Explosive` subclass) rather than on the damage type, or guard the sink behind a cause marker.
  Ask the user before widening scope if neither can single out the plain Nobelisk and Explosive Rebar.
- **[Plain Nobelisk / Explosive Rebar may be indistinguishable from the special variants]** → Checked in
  task 2.4 against the causer classes; if they cannot be told apart at all, ask the user before widening
  scope, because the specs pin the variants to vanilla behaviour.
- **[Over-protection: driving over collectible plants stops yielding their drops]** → Accepted and
  documented in the mod's settings text; the user asked for plants not to be destroyed.
- **[Session Settings persist in the map travel URL]** → Removing the mod leaves stale keys in old saves.
  Harmless, but note it in the mod's README.
- **[Two sources of truth for the same behaviour]** (a client that also filters removals could disagree
  with the server) → Enforce only where the world is authoritative, and check with two players in one
  session as an explicit task.
- **[Overlap with Plant Safe Vehicles]** → If both are installed, the vehicle half is applied twice
  (redundant, not conflicting). Note it rather than adding cross-mod coordination code.
- **[Blueprint code with private-member access is version-sensitive]** → Pin one game build for personal
  use and re-run the spike's checks after a game update; keep the mod small enough that a re-check is a
  short session.

## Migration Plan

- Install the mod for personal use: build for the pinned game build, drop the plugin into the game's
  `Mods` folder, and (for multiplayer) into the server's `Mods` folder. Nothing in existing saves needs
  converting.
- Rollback without uninstalling: turn the matching Session Setting off — the source behaves exactly as
  unmodded. Uninstall: the mod's Session Settings keys stay in the save but are ignored, and no plant
  already removed comes back.

## Open Questions

None that change the specs, the approach, or the task breakdown. Deferred for a possible later version:
whether to add an option that still gives the resource drop when a vehicle hits a protected plant;
whether to extend protection to the special Nobelisk variants; whether a "regrow" command is worth
adding later (a separate capability).

---

## Decision D8 (2026-12-28 18:07): progression rocks stay destructible, decorative rocks do not

Asked how to reconcile "protect all world flora" with the spec's requirement that a cleared boulder still clears,
the user ruled: *"There are specific rocks that are intended to be destroyed, as they gate progression by blocking
cave entrances, or resources node. Those must still be destructible. 'decorative' rocks like cave stalactites in
your example list, should be protected just like plants."*

**Measured answer: the mod already behaves exactly that way, and the two kinds of rock are different kinds of
object, so no name-based exclusion list is needed.**

- The progression rocks are `AFGDestructibleActor` Blueprint actors, not foliage. `AFGDestructibleActor` is its own
  class (`Source/FactoryGame/Public/FGDestructibleActor.h:31`, with `IFGSaveInterface` and `IFGClearanceInterface`);
  the shipped content index carries `Equipment/C4Dispenser/BP_DestructibleFlatRock.uasset`,
  `BP_DestructibleLargeRock.uasset`, `BP_DestructibleSmallRock.uasset`; and the user's own sessions from 2026-12-24
  and 2026-12-27 - before this mod existed - show them as level-placed instances:
  `Persistent_Level:PersistentLevel.BP_DestructibleLargeRock294`, `BP_DestructibleSmallRock132_2`,
  `BP_DestructibleLargeRock_C_49` (`_scratch/probe67-out.txt`, `probe68-out.txt`).
  Every hook this mod has is on `AFGFoliageRemovalSubsystem`, so those actors are never reached: explosions and
  vehicles break them exactly as in the unmodded game. Resource nodes are a third class again
  (`AFGResourceNode`, `Resources/FGResourceNode.h:66`) and are likewise untouched.
- The decorative rocks that *are* foliage - `SM_Boulder_02/04/06`, `SM_Cave_Stalactite_01/02`,
  `SM_Cave_Stalagmite_01/02`, `SM_Rubble_Small_01` (measured list in `_scratch/flora-tags.txt`) - go through the
  same removal sinks as plants, so they are protected along with the plants. That is what the user asked for, and it
  is a consequence of the rule being about the *cause* rather than the *species*: the tags cannot draw this line
  (boulders and stalactites carry only `ExplosiveDestroyable`, trees only `Chainsawable`, the berry plants nothing
  at all), and a name list would be a guess about a distinction the game does not make in data.
- Consequence for the spec: the scenario "Clearing a boulder leaves the surrounding forest standing" is unaffected
  by this change, because the boulder in it is a `BP_Destructible*Rock` actor on a different code path. No spec
  edit is required. Round 2 must confirm it in game (test H).

---

## Decision D9 (2026-12-28 20:40): the collectible plants are item pickups, so protection moves to the engine's actor-level entry points

Live test 3 settled what a paleberry bush is, by asking the running game (`_scratch/stt-round3-analysis.txt`):

```
chain=BP_BerryBush_C <- BP_Edible_C <- BP_Pickup_C <- FGItemPickup <- FGStaticReplicatedActor <- Actor
```

Consequences, all measured rather than assumed:

- The bush is an `AFGItemPickup`. It has no health component and overrides no damage function, so the foliage
  removal subsystem (steps 1-3) and `UFGHealthComponent::TakeDamage` (the first attempt at step 4) both miss it
  completely - the round-3 log recorded zero health-component events for it while nine Nobelisk explosions were
  logged and 29 foliage removals were vetoed around it.
- Protection for these actors therefore sits at the engine's actor-level entry points, which neither
  `AFGItemPickup` nor `AFGStaticReplicatedActor` overrides: `AActor::TakeDamage` (veto = no damage applied) and
  `AActor::Destroy` (veto = false, the engine's documented "indestructible, not destroyed"). `AActor::EndPlay` is
  hooked for logging only, so if a plant still disappears the log names the teardown reason instead of leaving
  another silent failure.
- Cause identification stays where it is reliable. The damage hook is handed the causer, so it uses the proven
  class-chain names: `BP_NobeliskExplosive`, `Rebar`, and `WheeledVehicle` - the last confirmed by the round-3 log,
  which shows the tractor as `BP_Tractor_C <- BP_WheeledVehicle_C <- FGWheeledVehicle` and its foliage step running
  19,610 times. `Destroy` and `EndPlay` get no causer, so those use the cause windows; that is the reason the
  windows are kept rather than replaced.
- Nothing about the plant half of the scope changes: the same species list applies (`BerryBush`, `NutBush`,
  `Shroom`, `WeirdAlienThing`, plus the game's own `Edible` base), and the exclusions from D8 - Spore Flowers, Gas
  Pillars, `BP_Destructible*Rock`, resource nodes - are still excluded first. The user confirmed in this round that
  a progression rock still breaks with a basic Nobelisk, so D8 holds in game.
- Test-round cost: each of these engine hooks runs for every actor in the game, so the decision is gated by a cheap
  class-name check before the class-chain walk. The vehicle step log is capped at three lines per session; it was
  producing 19,610.

---

## Decision D10 (2026-12-29 11:45): thirteen session settings - two masters plus per-type overrides, protected by default

Asked to elaborate on the in-game toggles, the user described the model they want - a box per vehicle type and a box
per explosive type - and after being shown the trade-offs chose, explicitly:

1. **Granularity: "Two master switches + per-type overrides."** Their words for the shape: boxes for
   *Tractor / Truck / Explorer* and for *Explosive Rebar* and *each of the Nobelisk types*, with the masters kept so
   the whole effect can be switched off in one click without losing the per-type configuration.
2. **Defaults: "Protected by default, opt out per type."** So a fresh save behaves as live test 4 did - basic
   Nobelisk, Explosive Rebar and wheeled vehicles keep plants safe - and the special Nobelisk variants default off,
   i.e. stay vanilla unless the player opts them in. **Superseded the same day - see the revision below; every
   switch is now on by default.**

Ruling out one reading that their question contained: they first asked whether the three protected sources should
default to *no*, which would have made the mod a no-op out of the box; the question was asked precisely because
that contradicted what they had just confirmed working, and they chose protect-by-default.

### The settings list to implement (13 keys, `SaveTheTrees.*`)

| Key | Default | Matches (causer class chain, all names as measured in live test 4 / the shipped content index) |
|---|---|---|
| `SaveTheTrees.PreserveFloraFromExplosions` | **on** | master for the explosion half |
| `SaveTheTrees.PreserveFloraFromVehicles` | **on** | master for the vehicle half |
| `SaveTheTrees.Explosion.BasicNobelisk` | **on** | `BP_NobeliskExplosive` |
| `SaveTheTrees.Explosion.ExplosiveRebar` | **on** | `Rebar` |
| `SaveTheTrees.Explosion.Cluster` | **on** (was off, revised) | `NobeliskCluster` (covers `BP_NobeliskCluster` and `BP_NobeliskClusterProjectile`) |
| `SaveTheTrees.Explosion.Gas` | **on** (was off, revised) | `NobeliskGas` (covers `BP_NobeliskGas`, `BP_NobeliskGasCloud`) |
| `SaveTheTrees.Explosion.Nuke` | **on** (was off, revised) | `NobeliskNuke` (covers `BP_NobeliskNuke`, `BP_NobeliskNuke_Fallout`) |
| `SaveTheTrees.Explosion.Shockwave` | **on** (was off, revised) | `NobeliskShockwave` |
| `SaveTheTrees.Vehicle.Tractor` | **on** | `BP_Tractor` |
| `SaveTheTrees.Vehicle.Explorer` | **on** | `BP_Explorer` |
| `SaveTheTrees.Vehicle.Truck` | **on** | `BP_Truck` |
| `SaveTheTrees.Vehicle.Golfcart` | **on** | `BP_Golfcart` |
| `SaveTheTrees.Vehicle.Cyberwagon` | **on** | `Cyberwagon` / `CyberWagon` (the runtime class name for the Cyber Wagon has not been observed, so the match is deliberately loose) |

Effective protection = master AND type. Two safety rules follow from the way the earlier rounds failed:

- **An unrecognised cause keeps the master's answer, never silently unprotected.** If a wheeled vehicle's class chain
  matches none of the five names, the master vehicle setting decides, and the log line names the chain so the
  missing name becomes visible. The Cyberwagon case shows why: its Blueprint assets are `BPA_Testa_Cybertruck`,
  `Testa_BP_WB`, `BP_Cyberwagon_Proxy`, so the runtime class is a guess until a log says otherwise.
- **The name patterns are the measured ones, not the shorter words.** `Gas` alone would also match
  `BP_StingerGas` (a creature) and `Cluster` alone would match unrelated names, so each pattern carries its
  `Nobelisk` prefix except `Rebar`, which is already proven in the log and sits behind the
  `mShouldRemoveFoliage` gate.

### Revision 2026-12-29 15:33: every switch is on by default

Asked after the settings page was seen in game, the user ruled: "can we change the defaults so that everything is
ticked (meaning all explosion types are now 'safe' by default)". So all thirteen defaults are now **on**.

Worth keeping the earlier reasoning next to it, because it was not a mistake: the specials were left off to keep a
new save as close to unmodded as possible. The version that was in testing was inconsistent from the player's point
of view - a plain Nobelisk was safe but a Cluster one was not, with no action by the player to explain the
difference. "Everything this mod can protect is protected" is the rule a player can hold in their head, and the
per-type boxes still let anyone put a specific explosive back to vanilla. The consequence to state in the mod page:
installing the mod changes how the special Nobelisks behave on a fresh save, and Cluster/Gas/Nuke/Shockwave are the
boxes to turn off to get the unmodded versions back. No behaviour code changes - only `FSaveTheTreesSetting::DefaultOn`.

### What is NOT a setting, and why

- **Trains and drones.** `mFoliageCollideBox` / `TickPendingVehicleCollisions` exist only on `AFGWheeledVehicle`
  (`FGWheeledVehicle.h:151`, `:238`, `:327`); `FGVehicle.h`, `FGRailroadVehicle.h` and `FGDroneVehicle.h` have zero
  foliage references. There is no vanilla behaviour to toggle.
- **Vehicle attachments.** No Harrow / Seeder / Fertilizer / Harvester assets or exports exist in this build.
- **Building construction**, which does remove plants (bushes and trees carry the game's `RemovableByBuildings`
  identifier). Left alone deliberately: it is how the game lets you build, and it was not part of the scope. If it
  is ever wanted it is a separate key, not a variant of these two masters.
- **Spore Flowers, Gas Pillars, progression rocks and resource nodes** stay outside every toggle (D8/D9).

### Implementation notes for the assets

`USMLSessionSetting` is the game's own `UFGUserSetting`, and the tick-box control is
`UFGUserSetting_CheckBox` (`Settings/FGUserSetting.h:299`); the fields that matter are `StrId`, `DisplayName`,
`ToolTip`, `IsSettingSessionWide` and the instanced `ValueSelector`. SML's own `ASessionSettingsSubsystem` stores
values through the game's `USessionSettingsManager` (`GetAllSessionSettings` / `FindSessionSetting` /
`ForceSetOptionValue`, values as `FVariant`) and replicates them to clients, which is what makes per-save settings
work in co-op. The settings must exist as cooked content assets under the mod's `Content/` - the plan is to author
them with an editor-only commandlet in this mod rather than by hand in the editor UI, then let Alpakit cook them;
that has not been tried yet and is the one step in this decision that might still need the editor GUI.

---

## Decision D11 (2026-12-29 12:05): the settings are built at runtime, not authored as content assets

The plan for D10 was to create thirteen `USMLSessionSetting` assets - by hand in the editor, or headlessly with a
commandlet - and have the module load them by path. That step turned out not to be needed, and the evidence is in
SML rather than in an assumption:

- `Mods/SML/Source/SML/Private/Module/GameInstanceModule.cpp` takes every entry of a module's `SessionSettings`
  array and calls `SessionSettingsRegistry->RegisterSessionSetting(OwnerModReferenceString, SessionSetting)` - it
  passes **live objects**, so nothing about registration depends on the setting being cooked content.
- `USMLSessionSetting`'s own constructor and `PostLoad` set `ShowInBuilds = IIB_PublicBuilds`,
  `ManagerTypeAvailability = USessionSettingsManager::StaticClass()` (which is what places it on the session
  settings page) and `IsSettingSessionWide = true`, so those never have to be authored.
- What a setting *does* have to carry is spelled out by SML's own validation of its hand-authored example
  (`SessionSettings/SessionSetting.cpp`, `IsDataValid`): `StrId` ("without one, it's impossible to use the value"),
  `DisplayName` ("would appear blank at runtime"), `ToolTip`, at least one `WidgetsToCreate` entry with both a
  `CategoryClass` and a `SubCategoryClass`, and an `ApplyType` ("this would crash the game at runtime").

So `RegisterSessionSettings()` now builds each row with `NewObject<USMLSessionSetting>` from the same table the
hooks consult (`AllSettings()`), sets those fields, and attaches the game's own checkbox control
(`UFGUserSetting_CheckBox`, `DefaultCheckBoxValue` = the row's default). `ApplyType` is
`FGUserSettingApplyType_UpdateInstantly`, which matches a mod that re-reads its settings whenever a cause happens:
switching a box takes effect immediately, with no restart.

Menu grouping uses three native `UFGUserSettingCategory` subclasses - "Save the Trees" with sub-groups "Explosions"
and "Vehicles". Native, because a `TSubclassOf<UFGCategory>` can name a class directly and `UFGCategory` reads its
display name and order from the class defaults; the game's own header gives the same reason for preferring native
classes ("to avoid loading assets unnecessarily"). Order within a group follows the order of the source table, which
is why the masters appear first in it.

What this removes: the editor session, the commandlet, the cooking step, and the possibility of the menu and the
code disagreeing. What it does not remove: verification that the game renders objects it never loaded from an asset -
that is the first thing the next test round has to answer. If the page comes up empty, the fallback is the
commandlet route, whose recipe (asset fields, category assets as Blueprints of `FGUserSettingCategory`, the
`SettingsWidgetLocationDescriptor` struct) was recorded while measuring this.

---

## Decision D12 (2026-12-29 12:35): publish under GPL-3.0, the same licence SML carries

The user's intent changed from personal use to a public release, which raises a licence. Asked with the routes and
their costs spelled out, they chose **GPL-3.0, the same licence as SML**.

What was measured before asking, rather than assumed:

- **SML is GPL-3.0** — `api.github.com/repos/satisfactorymodding/SatisfactoryModLoader/license` returns
  `spdx_id: GPL-3.0`, and its `LICENSE.txt` is the GPLv3 text. **FicsIt-Networks**, the other large C++ mod looked
  at, is also GPL-3.0. That is two observations of the closest neighbours, not a survey of the mod repository.
- **The mod repository asks for no licence and stores none.** Introspecting the live SMR v2 API
  (`api.ficsit.app/v2/query`) shows no `license` field on `Mod` or on `Version` — `Mod` exposes
  `name/description/source_url/mod_reference/tags/compatibility/versions/...`, `Version` exposes
  `version/sml_version/game_version/targets/link/dependencies/...`. The upload and release docs name no licence
  either; what they do say is "We strongly encourage you to release your source code".
- So this is a norm question, not a requirement, and the user's own preference decided it.

Practical consequences in this repository:

- `LICENSE` (the GPLv3 text, 35,149 bytes, fetched from gnu.org) sits at the **repository root**. It currently covers
  `satisfactory/save-the-trees/`; if a future mod in this repository needs different terms it gets its own
  `LICENSE` in its own folder, and that file wins for that folder.
- The mod README names the licence and the copyright holder, so a copy of the plugin folder on its own still says
  what applies.
- No source header comments were added: a single LICENSE file at the root of a small module is enough for a reader,
  and per-file headers would be 6 more places to keep in step.

Not claimed here: whether linking against a GPL-3.0 loader would legally force this mod to be GPL anyway. That was
not needed for the decision, and no source in this record settles it.

## Decision D13 (2026-12-29): a public release means three build targets, and a Linux toolchain

The user asked whether "a real mod" needs Linux support for dedicated servers. It does, and this is measured from the
modding documentation rather than guessed:

- A mod must be **compiled per target**: *Windows* (the client people play, with separate Steam and Epic variants),
  *Windows Server*, and *Linux Server* — "This is what most dedicated servers will be running, especially those
  hosted by third party services". The docs' advice is to check all three release targets, and "If you leave out one
  of these targets, the mod will not work on that platform".
- ficsit.app shows per-version **Server** support as a tick or a cross, so shipping Windows-only is visible to users
  and reads as unsupported. SML 3.7.0 onward compiles mods for dedicated servers.
- Cross-compiling the C++ needs the **Unreal Cross-Compile Toolchain v25 (clang-18.1.0)**, which the Required Software
  page names for the current engine (`Unreal Engine 5.6.1 with custom changes`, i.e. the `5.6.1-css` engine already
  pinned in the README). It is a Windows installer, so installing it is the user's action; everything after that is
  scripts.

Consequences for the tooling, in order of dependency:

1. `scripts/package.ps1` currently packages one target (`FactoryGameSteam`, Shipping). It needs to drive the three
   targets the way Alpakit Release does, and produce the single combined `<ModReference>.zip` that ficsit.app wants
   (the docs: the combined zip "contains the files for each target platform combined into one ready-for-upload
   package" — and it is the largest zip in `Saved/ArchivedPlugins/<Mod>/`).
2. The uplugin then carries release fields: `SemVersion` 1.0.0 for a first public release (a major version of 0 makes
   `^` ranges behave counter-intuitively), `Version`/`VersionName` matching it, `GameVersion` `>=` the build actually
   tested on, SML as a `^3.12.1` dependency, the UBT module entry (already present), and `IsBetaVersion` off. The
   SMR uplugin validator on its help page is the check.
3. **Dedicated-server behaviour of these settings is a real risk, not a formality.** The docs say mod *savegame*
   settings cannot be set on the server's own save-creation screen (workaround: create the save client-side and
   upload it), and that there is no remote UI for mod *config* files on a server. Our settings are session-wide and
   apply instantly, which is the shape that can be changed mid-session, but the host is what enforces them — task 6.4
   is the check that nothing on a server path assumes a local player controller or a client-side settings widget.
4. Task 7.5 (trace off by default) must be done before a public build: the logging that was right while the behaviour
   was being established would bury a stranger's log file.
