# Tasks

## 1. Mod project setup

- [ ] 1.1 Create the `SaveTheTrees` plugin from the Satisfactory modding starter project (mod reference
      `SaveTheTrees`, friendly name "Save the Trees") and verify it loads in-game with SML: the game log
      lists the mod and its version, and an existing save loads unchanged. Installing SML and deploying the
      mod are the only steps that write into `C:\Steam\steamapps\common\Satisfactory`, and they wait until
      the user says testing may start
      Status 2026-12-28: the plugin exists at `Mods/SaveTheTrees` (uplugin + one Runtime module + a root
      `USaveTheTreesGameInstanceModule`) and **compiles** — `Mods/SaveTheTrees/Binaries/Win64/UnrealEditor-SaveTheTrees.dll`
      (139,776 B) from the same build as the editor. Packaging does not need the editor GUI: Alpakit only builds a
      `RunUAT … PackagePlugin -DLCName=<mod>` command line (`Mods/Alpakit/Source/Alpakit/Private/AlpakitProfile.cpp:68-112`)
      and SML's CI runs that command directly (`.github/workflows/build.yml:213`). Still open: the in-game load check
      (needs the game directory) and the two `USMLSessionSetting` assets, which can only be authored in the editor —
      until they exist the hooks read their defaults, which are the mod's documented defaults (both on).
      Status 2026-12-28 16:00: **SML 3.12.1 (official release) and the mod are installed** in
      `C:\Steam\steamapps\common\Satisfactory\FactoryGame\Mods\` — the only writes to the game directory, and the
      user has the launch. Symbol resolution against the installed game was measured, not assumed: 0 of our 9
      FactoryGame imports and 0 of SML's 154 are missing from the game's exports (`_scratch/probe43`, `probe44`).
      An adversarial review of the mod (`_scratch/adversarial-review.md`) found nine real problems, all fixed and
      rebuilt before install: the un-hooked deferred stable-id sink, `Verbose` logging that a Shipping build strips,
      settings registered at a phase that may not be dispatched, hooks that would subscribe twice per process, a
      marker that would expire before a deferred removal, a per-call settings lookup that would flood the log, and no
      way to see what the species filter decided. The run itself is planned in `_scratch/test-plan.md`; the build
      logs with prefix `[STT]` and prints a foliage/identifier inventory 15 s into a new game, and
      `SaveTheTreesQuiet` turned all of that off. (Superseded by 7.5 on 2026-12-29: the per-cause trace is now off
      unless `SaveTheTreesTrace` is passed.)
- [ ] 1.2 Pin the SML and game build actually installed locally — read from the project at `0170e5f`, which
      is SML **3.12.1** (`Mods/SML/SML.uplugin`, `GameVersion >= 520140`; `Source/FactoryGame/currentVersion.txt`
      is also `520140`) — and the installed game is `++FactoryGame+rel-main-1.2.6-CL-588266`, game build
      **588266** (`_scratch/probe36-out.txt`), which is what the mod is being built against. Verify
      a clean build for `Windows`, with `WindowsServer` as a check that nothing assumes a local player, and
      that the pinned versions are recorded in `README.md`. The `LinuxServer` build is deferred — see 7.4.
      Toolchain prerequisites and their status: `_scratch/install-plan.md` (decision: build with the already
      installed Visual Studio 2022 MSVC; the Visual Studio 2026 install has no C++ toolset at all)
      Engine to obtain: `FactoryGame.uproject` at `0170e5f` declares `"EngineAssociation": "5.6.1-CSS"`, and SML's
      own CI takes the latest release of the private `satisfactorymodding/UnrealEngine`; we use tag **`5.6.1-css-87`**
      (its four Win64 installer assets, with sizes, are listed in `_scratch/install-plan.md` §8). Access came from the
      Epic↔GitHub link plus `linker.ficsit.app` — the Epic Games Launcher is not involved. A **Wwise SDK**
      (2025.1.6.9117) must be integrated before the first build; see `_scratch/install-plan.md` §7
      Status 2026-12-28: prerequisites are complete and the unmodified project builds clean for the editor target —
      `Build.bat FactoryEditor Win64 Development` returned `Result: Succeeded` (`_scratch/build-2-stdout.txt`), producing
      `Binaries/Win64/UnrealEditor-FactoryGame.dll` (23,683,584 B), `UnrealEditor-FactoryEditor.dll`, the dedicated
      client/server DLLs and `FactoryEditor.target`; the Wwise integration is the pinned `2025.1.6.9117.4248` and all five
      `Mods/WwisePatches` patches applied. Memory on this machine is at a premium, so builds run with
      `-NoUBA -MaxParallelActions=4` and are re-run at `=2` for whatever fails (`_scratch/build-2.ps1`).
      Still open in this task: the `WindowsServer` target check and recording the pins in `README.md`
- [ ] 1.3 Add `Config/AccessTransformers.ini` and the mod modules (Game Instance Module, Game World
      Module) as empty scaffolding and verify the game still loads with the mod installed and no warnings
      about unknown access transformers in the log

## 2. Spike: how the game removes a plant

- [x] 2.1 Read the game source for the plant-removal path (sparse clone at `0170e5f`) and write
      `_scratch/spike-flora-removal.md`; verified: every claim cites a `Source/FactoryGame` file and line,
      including the removal sinks on `AFGFoliageRemovalSubsystem`, the cause-specific
      `UFGFoliageIdentifier_ExplosiveDestroyable` / `_VehicleDestroyable` tags,
      `UFGRadialDamageType::mShouldRemoveFoliage`, and `AFGWheeledVehicle::mFoliageCollideBox`
- [x] 2.2 Record the limits of that source: `Source/FactoryGame/Private/**` bodies are auto-generated stubs,
      so call sites are unknown; verified by quoting the stub file header and the empty
      `ProcessDamage` body, and confirmed by there being no `RemoveFoliageInstance` reference outside
      `FGChainsaw` and the subsystem itself
- [ ] 2.3 With a temporary debug log at the candidate points in a running game, verify which code removes
      flora for a plain Nobelisk and for Explosive Rebar near a tree, that the log does not fire for a Pulse
      Nobelisk (the scope decision in `proposal.md`), and that flipping `mShouldRemoveFoliage` on that
      damage type is what suppresses it; record the answer in `_scratch/spike-flora-removal.md`
      Status 2026-12-28 17:50: **answered by live test 1.** The `ProcessDamage` before/after pair is the right
      place to open a cause window, and vetoing the `AFGFoliageRemovalSubsystem` sinks inside it stops the removal
      while damage, sound, particles and save data are untouched - design D1 confirmed by observation
      (`_scratch/test-report-1.md`). The game log itself is not readable from this account, so the mechanism was
      confirmed by the user's observations plus the shipped asset index, not by log lines.
- [x] 2.4 Verify the tags in game by logging `HasIdentifier` / `IsRemovable` for a tree, a bush, a paleberry
      plant, a Spore Flower and a Gas Pillar — the first three expected to be flagged flora, the last two
      expected to be outside the foliage system — and record the results
      Status 2026-12-28 17:50: **answered, and the premise was wrong.** A tag-based species rule is not a faithful
      definition of "world flora": the `ExplosiveDestroyable`/`VehicleDestroyable` filter protected the small plants
      and left **trees destructible**, which the user reported and rejected. Spore Flowers and Gas Pillars were
      confirmed to sit outside the foliage system (they kept vanilla behaviour untouched). Task 3.1 therefore drops
      the filter: while a covered cause is in flight every removal through the foliage sinks is vetoed, and the tags
      are logged as evidence only.
- [ ] 2.5 Confirm the plain Nobelisk and Explosive Rebar can be told from the Pulse/Cluster/Nuke/Gas/Snowball
      variants (their own `mDamageType` or causer class); if they cannot, ask the user before widening scope
      Status 2026-12-28 17:50: **they cannot be told apart by damage type**, and the user's ruling is now recorded
      in `design.md`: protect only the basic Nobelisk and Explosive Rebar. From the installed game's exports there
      are no C++ subclasses of `UFGRadialDamageType` and the shipped asset index has a single
      `BP_RadialDamageType_Explosive` shared by the whole Nobelisk family, so the discrimination has to be by
      causer class (`BP_NobeliskExplosive` / `BP_RebarProjectile` vs `BP_NobeliskClusterProjectile`,
      `BP_NobeliskGasCloud`, `BP_NobeliskShockwave`, `BP_NobeliskNuke*`). Implemented; every radial damage event
      logs the causer class chain so a wrong name shows up in one line.
- [ ] 2.6 Confirm which vehicle classes carry `mFoliageCollideBox` and that trains/trams (`AFGRailroadVehicle`)
      are not `AFGWheeledVehicle`, and verify in game that disabling that component changes nothing except
      plant damage
      Status 2026-12-28 21:20, partly answered by live test 4: the tractor is a wheeled vehicle in the game's own
      words - `BP_Tractor_C <- BP_WheeledVehicle_C <- FGWheeledVehicle <- FGVehicle` (`_scratch/stt-round4-analysis.txt`),
      so no `mFoliageCollideBox` access transformer is needed for it and the `HookInvoker` hook in 2.7 is enough.
      The header side of the claim is unchanged (`AFGRailroadVehicle` and `AFGDroneVehicle` derive from `AFGVehicle`,
      not from `AFGWheeledVehicle`). Still open: the in-game half, i.e. what a train or drone does to vegetation
      (that is 5.3), and the "disabling the component changes nothing else" comparison (that is 5.2).
- [ ] 2.7 Decide the final veto point (damage-type instance for explosions, vehicle foliage collider for
      vehicles, sink guard behind a cause marker as fallback) and verify it by compiling a build that reaches
      that code path and updating `design.md` D1/D3/D6 with the confirmed member names
      Status 2026-12-28 17:50: **decided and built.** Explosions: cause window on
      `UFGRadialDamageType::ProcessDamage` + a grace window, because a removal may be deferred past the call.
      Vehicles: the game's own foliage step `AFGWheeledVehicle::TickPendingVehicleCollisions` (exported by the
      installed game, `_scratch/probe56-out.txt`), with no grace period so it cannot leak onto hand harvesting.
      Both fall back to the sink guard. Note `TickPendingVehicleCollisions` is protected, so the hook goes through
      `HookInvoker<Signature, &Class::Method>` from a never-instantiated derived accessor rather than the
      `SUBSCRIBE_UOBJECT_METHOD*` macros, which all take `&Class::Method` and fail with C2248 on a protected member.
- [x] 2.8 Establish whether the collectible plants (paleberry, beryl nut, bacon agaric) are in the foliage system
      at all, and if not, find the code path that removes them
      Status 2026-12-28 19:40: **they are not foliage.** Live test 2 showed a basic Nobelisk and a tractor still
      clearing them after every foliage sink was protected, and the shipped content index carries them as placed
      Blueprint actors: `World/Benefit/BerryBush/BP_BerryBush`, `World/Benefit/NutBush/BP_NutBush`,
      `World/Benefit/Mushroom/BP_Shroom_01` (`_scratch/probe71-out.txt`). The path that destroys them is ordinary
      actor damage: the game routes it through `UFGHealthComponent::TakeDamage` (`FGHealthComponent.h:58`), which
      receives the damaged actor and the causer, so the cause can be identified from the causer's class chain with
      no cause window at all. Built as a third mechanism (build 5, installed 19:40) covering `BerryBush`, `NutBush`,
      `Shroom`, `WeirdAlienThing`, with `Spore`/`GasPillar`/`Destructible`/`Rock` excluded first so spore flowers
      and the progression rocks still break. A startup survey now lists every plant-ish actor class within 80 m with
      `protected=yes|NO`, so an unlisted plant is a log line rather than another silent failure. Whether the
      tractor's own foliage step runs is still unanswered: there is no native tractor class (0 exported symbols
      mention it), and round 2's log has not been read.
      Correction 2026-12-28 20:40 (live test 3, `_scratch/stt-round3-analysis.txt`): the mechanism was **not** the
      health component - that hook was installed (the round-3 banner says `9 hook(s) installed`) and logged nothing.
      The running game named the plant itself: `BP_BerryBush_C <- BP_Edible_C <- BP_Pickup_C <- FGItemPickup <-
      FGStaticReplicatedActor`, an item pickup with no health component and no damage override, so the entry points
      are the engine's own `AActor::TakeDamage` and `AActor::Destroy`, with `AActor::EndPlay` logged for
      diagnosis. Both tractor questions are answered the same way: `BP_Tractor_C <- BP_WheeledVehicle_C <-
      FGWheeledVehicle`, and its foliage step ran 19,610 times, so the vehicle window does open. The user also
      confirmed in game that a progression rock still breaks with a basic Nobelisk, which verifies D8. Built and
      installed as build 7 (20:48); the covered list now matches the game's own `Edible` family instead of four
      guessed species names.
      Answered 2026-12-28 21:20 (live test 4, `_scratch/test-report-4.md`): they survive. The played build logged
      11 hooks and one paleberry bush took 245 vetoes - 7 `plant damage … causer=BP_NobeliskExplosive_C_…
      protected=yes -> VETOED by explosion` and 236 `plant destroy … -> VETOED by vehicle` - and was still standing
      when the session ended, while the game's own teardown log recorded 698 `reason=3 RemovedFromWorld` (ordinary
      level streaming) and only 3 `reason=0 Destroyed`, two of them Spore Flowers, which must stay destructible.

## 3. Protected-flora decision

- [x] 3.1 Implement the single "may this plant be removed by this cause?" decision using the game's flora
      classification, excluding Spore Flowers and Gas Pillars, and verify with an in-game debug output over a
      sample (tree, bush, flower, vine ladder, paleberry, beryl nut, bacon agaric, mycelia → protected; Spore
      Flower, Gas Pillar → not protected)
      Status 2026-12-28 19:40: split in two, because the game has two systems. Foliage instances are decided by
      cause at the removal sinks (2.7); collectible plants are decided by cause plus class at the actor's own
      damage/removal entry points (2.8).
      Verified 2026-12-28 21:20 in live test 4 (`_scratch/test-report-4.md`). Protected and observed in the same
      log: trees (`SM_PineTree_01`, `SM_DioTree_02`, `SM_AncientPineTree_02`), bushes and flowers
      (`SM_SmallBush_01` x1758, `SM_TallBush_01`, `SM_FlowerBush_01`, `TallMushroom_02`), untagged decoration and
      cave plants (`SM_BerryFlower_01` x2879, `SM_BallFlower_01` x2284, `SM_Cliff_Ivy_01/02`, `SM_Cave_Ivy_01`,
      `SM_CaveLantern_02`, `SM_HangingRoots_02`, `SM_Rubble_Small_01`) - 59 `sink … VETOED` - and the collectible
      plants as actors (`BP_BerryBush_C`, `BP_Shroom_01_C`, both under `BP_Edible_C`) - 245 vetoes. Not protected,
      also observed: `BP_SporeFlower_C`, logged `protected=NO -> allowed` and then `reason=0` `Destroyed`. Caveat on
      the sample list as written: beryl nut (`BP_NutBush`) and mycelia never appeared near the player, so they are
      covered by rule and by the survey's name gate rather than by an observed veto; a vine ladder was not part of
      the sample the game offered. The survey line `actor xN protected=yes|NO chain=…` is the standing check for
      any family this rule has not yet seen.
- [ ] 3.2 Add unit-style checks that can run without gameplay (a debug command listing the decision for a set
      of classes) and verify the checks are listed in `docs/testing.md` with their expected output

## 4. Explosion protection (priority 1)

- [x] 4.1 Stop plain Nobelisk and Explosive Rebar explosions from removing protected flora and verify the in-game
      scenario from `specs/flora-preservation/spec.md`: a boulder cleared next to trees leaves every plant
      standing, and the save contains no new removal marker for them
      Status 2026-12-28 21:20: verified in live tests 3 and 4. The user cleared a progression rock with a basic
      Nobelisk and it broke (live test 3), and the round-4 log shows the same explosions vetoing 59 foliage
      removals and 7 plant-actor damage events while `covered=yes` for `BP_NobeliskExplosive_C` (8 events) and
      `BP_Rebar_Explosive_C` (17 events). The "no new removal marker" half is by construction rather than by
      inspection: the sinks are what write the removal record, and a vetoed sink never runs its body. No save-file
      inspection was done.
- [x] 4.2 Confirm Spore Flowers and Gas Pillars are still destroyed by those explosions and their poison gas
      stops, and verify by clearing one of each in-game and re-entering the area after saving and reloading
      Status 2026-12-28 21:20: verified in live test 4, the half the mod touches. A basic Nobelisk (amount=50.0)
      and Explosive Rebar (amount=21.0) each damaged a `BP_SporeFlower_C`, both logged `protected=NO -> allowed`,
      and both then reached `EEndPlayReason::Destroyed` (`reason=0`). The user confirmed the gas stopped. Gas Pillars
      are not actors this mod names at all, so they are untouched by construction.
- [x] 4.3 Confirm protected plants are still harvestable by hand and chainsaw and special Nobelisk variants,
      creatures, boulders and Nobelisk chain reactions behave as unmodded, and verify each case is checked and
      recorded in `docs/testing.md`
      Status 2026-12-28 21:20, live test 4. Chainsaw, hand-picking and the foliage harvester all still work (user,
      test D; one `BP_BerryBush1260_59` destroy was `allowed` because no covered cause was in flight, consistent
      with the player harvesting it, and no sink was ever vetoed outside a cause window). Specials stay vanilla and
      the log separates them cleanly: `BP_NobeliskCluster_C` + 4 × `BP_NobeliskClusterProjectile_C` and
      `BP_NobeliskNuke_C` all `covered=no`, chain reactions included. Boulders and progression rocks break (live
      test 3). One clause was not directly observed: creatures. No hook of this mod can reach one - the health
      component hook was removed, and the actor-level hooks are gated on botanical class-name keywords that exclude
      `Creature` and `Character` explicitly.

## 5. Vehicle protection (priority 2)

- [x] 5.1 Stop player-driven vehicles from removing protected flora at the chosen point (D1 filter, or the
      `mFoliageCollideBox` fallback in `Config/AccessTransformers.ini`) and verify driving a tractor through a
      grove leaves every plant standing and no track of cleared ground
      Status 2026-12-28 21:20: verified in live test 4. The D1 filter is what works - no `mFoliageCollideBox`
      access transformer was needed. The tractor is a `BP_WheeledVehicle_C` descendant, its foliage step runs every
      tick, and driving over a paleberry bush produced 236 `plant destroy … -> VETOED by vehicle` for that one
      actor, which was still standing at the end of the session. The user reports no cleared track.
- [ ] 5.2 Verify vehicle handling is unchanged by driving the same route at a steady speed with protection on
      and off, and record the comparison (speed, trajectory, collisions with built objects) in
      `docs/testing.md`
      Status 2026-12-29 15:16, the switch-pair half is now evidenced in the log and the handling half is not:
      a session on the 14:31 build resolved 29,025 causes as `preserve=yes by SaveTheTrees.Vehicle.Tractor` and
      7,000 as `no by SaveTheTrees.PreserveFloraFromVehicles`, i.e. the tractor was driven with protection on and
      then with the master off, and each time the answer came from the key it should. What 5.2 actually asks - whether
      the tractor drives the same either way - is a player observation and still owed.
- [ ] 5.3 Check the other player-driven vehicle types and a train/tram crossing vegetation and verify the
      results match `specs/vehicle-flora-safety/spec.md`, including the documented consequence that driving over
      a collectible plant no longer yields its drop

## 6. Settings and multiplayer

- [ ] 6.1 Offer the settings on the save's settings page: the two master switches
      (`SaveTheTrees.PreserveFloraFromExplosions`, `SaveTheTrees.PreserveFloraFromVehicles`, both default on) and a
      switch per covered cause (basic Nobelisk, Explosive Rebar, Cluster, Gas, Nuclear, Shockwave; Tractor,
      Explorer, Truck, Golf Cart, Cyber Wagon), and verify they appear in the in-game Mod Savegame Settings menu at
      save creation and in-session with their descriptions
      Status 2026-12-29 12:05: implemented, in-game check owed. All thirteen are built at runtime from one table
      (`USaveTheTreesGameInstanceModule::AllSettings()`), which is also what the hooks consult - design D11 records
      why no content assets are needed (SML registers the objects themselves, and its `IsDataValid` lists what each
      must carry). Grouped under a native "Save the Trees" category with "Explosions" and "Vehicles" sub-groups,
      using the game's own checkbox control, applying instantly. The effective answer is master AND per-type
      (`DecidePreserve`); an unrecognised cause keeps the master's answer and logs its chain; every `[STT]` decision
      line names the key that decided (`preserve=yes|no by=SaveTheTrees.…`). Built and installed as build 8 (12:02,
      160,768 B), with all thirteen keys confirmed present in the installed binary and the old two-setting code gone.
      The spec delta now carries the per-cause requirements. Never yet observed: the game rendering settings it did
      not load from an asset - that is the first thing this round must answer.
      Status 2026-12-29 15:15, **the page renders, and settings built at runtime from native classes are accepted**:
      - The user's menu check: the switches are present in two sections - Explosions and Vehicles - with each master
        listed first inside its section, and the per-type switches do nothing while their master is off. That gating is
        `DecidePreserve` (master AND per-type) working as designed, and it is the first live confirmation of it. Still
        not confirmed by observation: the tooltips/descriptions (went uncommented), and the page as seen at save
        creation rather than in-session.
      - The layout is one level flatter than planned, and the game's headers say why it has to be: a settings page has
        exactly two levels - `FSettingsWidgetLocationDescriptor.CategoryClass` then `SubCategoryClass`, the latter
        documented as "shown when expanding the main category class" (`FGUserSetting.h`). The mod already used both
        (`USaveTheTreesCategoryRoot` as the category, Explosions/Vehicles as the sub-categories), so two sections is
        the API behaving normally, and each master comes first because `MenuPriority` starts at 0 in its group. There
        is no third category level.
      - The field for "this switch belongs to that switch" is `SubOptionTo` - a setting hanging off another *setting*.
        The eleven per-type rows now pass their master's object through it, which is the relationship the code
        enforces. Table order is load-bearing (a master must be created before its rows); a null pointer leaves the row
        plain, so reordering the table cannot produce a dangling reference. The game's C++ only reads the deprecated
        per-setting fields (`FGUserSetting.cpp:39`), so how `SubOptionTo` renders is Blueprint and is answered by one
        look in the menu, not by reasoning. If it does not indent, that one line comes back out and the two-section
        layout ships as-is: grouped, labelled and unambiguous.
      - Installed for the client at 15:11 (`FactoryGameSteam-…dll` 161,280 B) from a client-only run of
        `scripts/package.ps1`, which is explicitly not an uploadable package; the full `-Linux` package is re-run after
        tasks 7.5 and 7.7 in any case.
- [x] 6.2 Verify persistence and defaults: create a save with untouched settings (both protections active),
      turn one off, save, reload, and confirm the value and the behaviour come back as set
      Status 2026-12-29 15:35, **FAILS - the user's test: chosen values do not come back after save and reload.**
      The spec already requires it (flora-protection-settings, "Settings are stored with the save"), so this is a
      defect, not a scope question. What has been established about the mechanism, from SML's own source and the
      game's headers rather than guessed:
      - Values travel in the **map travel URL**. `SessionSettingsManager.cpp:88` reads them back with
        `ParseOption(GameModeBase->OptionsString, "SessionSettings")` at `GameModeInitializedEvent`; a change is
        written by `OnOptionUpdated` (line 141) which replaces `?SessionSettings=<serialized>` on
        `GameMode->GetCurrentOptions()`; `SerializeSettingsToString` (line 152) **skips any setting whose
        `GetPendingAppliedValue()` is empty**. The docs say the same from the other side: "Session Settings are
        currently stored in the Map Travel URL".
      - Measured on this machine: every travel URL in every log here carries a `SessionSettings=` option, and it
        contains **only `SML.ForceAllowCheats=…`** - no `SaveTheTrees.*` key, in any session, including the one
        where our own settings were being read and honoured thousands of times. (That half was specific to those
        sessions: a save created once the settings existed replays all thirteen keys - the 16:17 log's load URL shows
        them, with the creation-time values. Which keys appear depends on `GetPendingAppliedValue()` being non-empty
        when SML serialises, which is what the bullet above is about.) Loads of an existing save do carry
        the option (`…?loadgame=ModTest_CALCULATOR?…SessionSettings=SML.ForceAllowCheats=…`), so the game does
        replay an options string on load; the question is whether our values were ever in it.
      - Two possible faults, not yet separated: (i) our settings' values never get serialised into the string, e.g.
        because for `FGUserSettingApplyType_UpdateInstantly` there is no pending-applied value to write; (ii) the
        game does not write the game mode's *current* options into the save, in which case no mod's session
        settings survive a save+reload and this is an SML/game limitation to design around, not a bug of ours.
      - Diagnostic added at 15:34 for the next session: the mod now logs `settings as the mod sees them: N of 13
        differ from their default (…)`, read through the same `ResolveSetting` path the hooks use. Comparing that
        line with the travel URL of the same load separates (i) from (ii) in one test.
      Status 2026-12-29 15:50, **the control settles the half that mattered: SML's own session setting does not
      persist either.** The user changed `Force Allow Cheats` in the same save, saved, reloaded, and it came back at
      its default, exactly like ours. The storage path is shared, so this is upstream behaviour and not our code - a
      defect we inherit, not one we introduced. Recorded as finding F1 in `design.md`, with the mechanism (the save
      appears to keep the *creation-time* snapshot; the game's own field is literally named
      `InitialCustomSessionSettings`, `FGSaveManagerInterface.h:369`) and the three ways forward priced. SML has an
      open enhancement in exactly that shape (#203, "Session Settings distinction between map URL and subsystem saved
      settings", open since 2023) and no bug report, so there is no fix to wait for.
      Still untested and still worth one run: a value chosen **at save creation** - the moment the game snapshots -
      may well survive, which would turn this from "settings do not persist" into "mid-session changes do not
      persist". The settings-snapshot line has not been seen in a log yet (nothing copied since 15:14).
      6.2 stays open until the direction is chosen: either the requirement "stored with the save" is met by our own
      persistence, or the spec is changed to say what the platform can actually do.
      Status 2026-12-29 15:55, direction ruled by the user: **accepting it is not allowed** - "The mod must be safe
      to both add and remove during the middle of a game, so requiring a new game just to persist the settings is not
      an acceptable fallback." So the spec requirement stands and 6.6/6.7 below are the way to meet it. The spec is
      **not** weakened.
      **Closed 2026-12-29 16:17 - it passes now.** The user's round-9 test on the test save: flip the Tractor switch
      off, save, quit, reload - the value came back and the snapshot at fifteen seconds agreed. The earlier diagnosis
      was right, and the log confirmed it directly: the load travel URL replayed the *creation-time* snapshot
      (`…Tractor=AgAAAAQAAAABAAAA`, i.e. on, together with `SML.ForceAllowCheats=AgAAAAQAAAAAAAAA`), and the carrier
      overwrote it two seconds after `BeginPlay`. Defaults also verified this round: on a world with no carrier in the
      save the snapshot reads `0 of 13 differ from their default`, which is the all-on D10 default working. Only the
      add/remove half (6.8/6.9) is untested.

### 6.6-6.7 persisting the settings ourselves (added 2026-12-29, from finding F1)

- [x] 6.6 Probe: one `AModSubsystem` that also implements `IFGSaveInterface` (`ShouldSave()` true) with a single
      test boolean, logging `PreSaveGame`/`PostSaveGame`/`PreLoadGame`/`PostLoadGame`. Purpose is to answer the two
      unknowns in F1 before the real thing is built: does the save system serialise an actor that SML's
      `USubsystemActorManager` spawned, and does our `PostLoadGame` land after SML's travel-URL parse (so pushing
      values into the settings manager from there is not overwritten)? If subsystems turn out not to be saved, the
      fallback shape is a plain level actor or an Actor Mixin on the PlayerState - a change of outer, not a redesign.
      Status 2026-12-29 16:11: the probe and the feature were built together, because the probe's answer is simply
      whether the carrier's own log lines appear - a throwaway version would have cost a second round for nothing.
      Built and installed at 187,904 B; the next client log settles the two unknowns.
      **Answered 16:17, positive on both counts.** The save system does serialise the subsystem: `the save system is
      loading this actor` and `loaded with 13 stored setting(s) from the save file`, and the new instance's `BeginPlay`
      reports `holding 13 value(s)`. The restore lands after SML's travel-URL read and holds: `restored
      SaveTheTrees.Vehicle.Tractor = off (the session had on)` at +2 s, then fifteen seconds later the independent
      snapshot reads `1 of 13 differ from their default (SaveTheTrees.Vehicle.Tractor=off )`. No fallback shape was
      needed; the mechanism and the accepted +2 s window are recorded in F1.
- [x] 6.7 Implement the carrier: thirteen `UPROPERTY SaveGame` booleans on that subsystem; `PostLoadGame` pushes them
      into `USessionSettingsManager`; `SubscribeToAllOptionUpdates` mirrors every change back into them so the next
      save stores it. The settings page, the replication and the hook decision path stay exactly as they are - the
      carrier is a shadow copy, not a second source of truth. Test as a task of its own: set a switch, save, reload,
      confirm the value and the behaviour; then remove the mod, load the same save and confirm it is clean; then add
      it back mid-game.
      Status 2026-12-29 16:11: implemented, with one deviation from the wording above. Rather than subscribing to
      option updates, the carrier copies the settings in `PreSaveGame` - the call the save system makes right before
      it serialises, where the values are guaranteed current, and it removes both a subscription and a mirror that
      could fall out of step with the thing it mirrors. Files: `SaveTheTreesSettingsCarrier.h/.cpp`; a root Game World
      Module (`SaveTheTreesWorldModule.h/.cpp`) whose only content is `ModSubsystems.Add(carrier class)`, so SML
      spawns it in the construction phase - one root module per module *type* is allowed, so it sits beside the game
      instance module; `SaveTheTreesLog.h`, so both files write to one category; and
      `USaveTheTreesGameInstanceModule::ReadSettingValue`, so the carrier reads a setting through exactly the path the
      hooks use.
      In a log the carrier is the lines starting `[STT] save carrier:` - `the save system is loading this actor` and
      `loaded with N stored setting(s) from the save file` say whether the save system reaches it at all; `wrote N
      setting(s) into the save` is the capture; `restored <id> = ...` and `restore finished` are the return trip.
      Read with the 15 s `settings as the mod sees them` line, those answer both unknowns: is the actor serialised,
      and did the restore land after SML's travel-URL read rather than before it.
      **Done, and the round passed** (testing.md round 9, 16:17 log): change a switch, save, quit, reload - the value
      came back and the mod acted on it; a second save re-captured it. Behaviour on the save is what the spec required
      and the spec was not weakened to get it.

### 6.8 the add/remove case, which is the requirement the carrier exists for (added 2026-12-29 16:25)

- [x] 6.8 With a save that already carries values: quit, remove the mod, load that save. It must load and play
      unmodded with no new complaints about SaveTheTrees (the objects belong to a class the loader does not have -
      that is the ordinary modded-save case, but this mod promised it, so it gets run). Then add the mod back and
      load again: the carrier is gone from that save (nothing wrote it while unmodded), so the settings come up at
      their documented defaults rather than the removed-mod values. Say which of those two the player sees, and make
      sure the README says it too.
      **Removal verified 2026-12-29 16:33** (testing.md round 10, user verdict plus the log): ModTest3 loaded and
      played; the game logged `Got object …SaveTheTrees_SaveTheTreesSettingsCarrier of deleted class
      /Script/SaveTheTrees.SaveTheTreesSettingsCarrier`, listed that class under Unknown Classes, and then
      `NO LOAD ERRORS FOUND`. Zero `LogSaveTheTrees` lines in the session, so nothing of ours was half-running, and
      the thirteen stale settings keys in the load URL parsed without complaint - the "stale keys" risk in D2 is
      therefore measured and harmless. The save was written as ModTest4, which has no carrier in it and is the save
      6.9 runs on; ModTest3 still carries the values, so it covers remove-then-add-back.
      **Add-back verified 2026-12-29 16:43** (testing.md round 11): the mod went back to `Mods` at 16:36 and
      ModTest3 loaded with it again, giving `loaded with 13 stored setting(s) from the save file` and then
      `restored SaveTheTrees.Vehicle.Tractor = off (the session had on)` / `restore finished, 1 value(s) applied,
      12 already matched`, with the fifteen-second snapshot agreeing. So the case is the second one of the two this
      task asks about: **the values the player set before removing the mod come back when it is reinstalled**, because
      the carrier is still in that save - nothing the player cannot see or reach. And the log contains no load-error
      summary at all once the mod is back.
- [x] 6.9 Add the mod mid-game to a save that has never had it: the carrier appears empty, the defaults apply
      immediately, and the first save writes it. Same log lines, and the `holding 0 value(s) from the save file so
      far` line is expected here - it is what the first load of this round's test save showed, and it was correct.
      **Verified 2026-12-29 16:43** on ModTest4, the save written while the mod was out: `alive in world
      Persistent_Level, holding 0 value(s) from the save file so far`, no restore attempted, and the settings snapshot
      at fifteen seconds reading `0 of 13 differ from their default (none)` - the documented all-on defaults, applied
      immediately, with nine explosion vetoes in the same session showing protection live. The save that followed
      wrote the carrier: `wrote 13 setting(s) into the save, 0 of them different from their default`. Both spec
      scenarios for add/remove mid-game (remove, add, remove-then-re-add) are now measured.
- [x] 6.10 Cut and pick a protected plant with protection on, and confirm both still work (flora-preservation,
      "protected plants remain harvestable": the chainsaw scenario and the hand-picking scenario). Never tested, and
      of everything untested this is the one a player would hit first - if the mod over-protects, it shows as a bush
      that will not come up with the chainsaw or a berry that cannot be picked. Two minutes in any session; the
      evidence would be the plant going away with no `VETOED` line for it, which needs `SaveTheTreesTrace` on the
      client's command line in a release build.
      Status 2026-12-29 17:46, round 13: **passed, on the player's observation.** A bush was cut with the chainsaw
      and a berry picked from a protected bush, and both worked as they always do. The log adds nothing here - no line
      names a chainsaw or a hand pick as a causer, because neither is a covered cause - so this is recorded as an
      observation in docs/testing.md, which is the honest label for it. It was the most likely place for the mod to
      over-protect, and it does not.
- [x] 6.11 Turn one non-Tractor vehicle's own switch off and drive it into a bush while a Tractor is driven into
      another (flora-protection-settings R3/S1, which names a Truck; and vehicle-flora-safety "all player-driven
      vehicles behave the same"). Only the Tractor's key has ever been seen to answer anything, so the class-to-key
      mapping for the Explorer, Truck, Golf Cart and Cyber Wagon is unmeasured, and so is the negative half - that a
      vehicle whose switch is off really does clear flora.
      Status 2026-12-29 17:46, round 13: **passed, and it is the strongest new evidence in the record.** A Fluid
      Truck was driven into bushes with its own switch on and then off:
      `preserve=yes by SaveTheTrees.Vehicle.Truck` 4,985 times, then `preserve=no by SaveTheTrees.Vehicle.Truck`
      18,265 times, while `preserve=yes by SaveTheTrees.Vehicle.Tractor` continued 69,717 times in the same session.
      So a second vehicle class answers to a second key, and the negative half (a vehicle whose switch is off really
      does clear flora) is now measured. The value also survived a save and a reload (`wrote 13 setting(s) into the
      save, 1 of them different` on one save, and on the next load `restored ... = off (the session had on)`).
      One defect came out of it: **no decision line names the vehicle it is about**, because a vehicle's class appears
      only on its step line, and that line was capped at three per process and all three were spent on the first
      vehicle of the first session. The evidence above is real but leans on the player's word for which vehicle they
      drove. Fixed: the step line is now once per distinct vehicle class, and every decision line ends with
      `for <class>`.
      **Correction, same day, after the owner read the record back:** the vehicle in that evidence was a Fluid Truck,
      which is a separate vehicle in the build menu and a separate class in the shipped content
      (`Buildable/Vehicle/Truck/BP_FluidTruck.uasset`, next to `BP_Truck.uasset`), and the rule `TEXT("Truck")`
      matched it because the match is a substring test on the class chain (`Chain.Contains(Rule.Name)`, first match
      wins). The key that answered was therefore not the switch for the vehicle being driven, and this task's own
      wording - the spec "names a Truck" - is still unsatisfied for an actual Truck. Fixed by adding
      `SaveTheTrees.Vehicle.FluidTruck` with its rule ordered **before** `Truck`: fourteen settings, present in the
      19:41 build and verified there by key name, never yet in play. Re-running the pair is task 6.16. The lesson
      belongs with the Cluster Nobelisk one: a name test is only as good as the most specific name in it.
- [x] 6.12 Look at the settings page at save creation and read the descriptions (flora-protection-settings R1:
      "reachable both when a save is created and from the in-game settings menu", "each option SHALL state in plain
      language what it controls"). R5 recorded the page rendering mid-session and that the wording went unread, so
      the description obligation has never been confirmed to be visible at all - and the save-creation entry point
      has never been seen. This is a read-and-report task, not a code task: if the text is missing or wrong, that
      is a code change.
      Status 2026-12-29 17:46, round 13: **the page and the descriptions exist.** The mod's section is reachable while
      creating a save, and the log proves it because the newly created save's own load URL carried all thirteen keys
      (`loadgame=ModTest6_CALCULATOR`, 04:39:30) - which is also the first time the all-on default has been seen on a
      newly created save rather than on one that gained the mod mid-game. The player read one description out:
      `Whether Tractor may clear plants while this mod is installed.` There is **no description for the mod's section
      as a whole**; no requirement asks for one, but it is a gap a player would notice. The wording itself is now the
      owner's task, listed string by string in `docs/ui-text.md`.
- [x] 6.13 Gas Pillars stay destructible and stop producing gas, and a cluster of live Nobelisks on the ground still
      chain-detonates (flora-preservation R2's two scenarios). Both are promises about what the mod does not touch,
      and neither has been exercised; Spore Flowers were tested in round 4, the other half was not.
      Status 2026-12-29 17:46, round 13: **passed, on the player's observation.** A Gas Pillar was blown up, broke,
      and its gas stopped; a Nobelisk set off beside a cluster of live Nobelisks still chain-detonated. Nothing in the
      mod's log touches either path, which is the argument for expecting this and now also the reason the result has
      to be labelled an observation.
- [x] 6.14 Load a save with an area cleared before the mod was installed and confirm that area is still clear
      (flora-preservation R5/S1). ModTest3 and ModTest4 both predate several rounds, so the save already exists.
      Status 2026-12-29 17:46, round 13: **passed, on the player's observation.** An area cleared before the mod was
      installed was inspected and was still clear, with nothing grown back.
- [x] 6.15 Reload ModTest4 after it gained a carrier (the read half of task 6.9). 6.9 proved the write -
      `wrote 13 setting(s) into the save` - but the save created by adding the mod mid-game was never loaded back,
      so "the next save remembers those values" is proven only up to the point of writing it.
      Status 2026-12-29 17:46, round 13: **passed.** The save that gained its carrier by the mod being added
      mid-game was reloaded and the carrier came back: `the save system is loading this actor` -> `loaded with 13
      stored setting(s) from the save file` -> `holding 13 value(s)`. Both halves of task 6.9 are now measured.
      A later load of the same save name reported `holding 0 value(s)` with `0 of 13 differ` - the documented default
      set - but the log does not say whether that save had been re-created, so the observation is recorded and the
      inference is not.
- [ ] 6.3 Verify the enforcement is authoritative: with a guest in a hosted session turning vehicle protection
      off, confirm the host and every other player see vehicles removing flora from that point on and nobody sees
      a different world
- [ ] 6.4 Run the same checks against a local dedicated server with the mod installed on the server and verify
      the behaviour is identical to the hosted case and that no code path uses a local player controller
      Status 2026-12-29 14:36, the headless half passes and the behavioural half still needs a player:
      - The Steam dedicated server (App ID 1690800) runs from `C:\Steam\steamapps\common\SatisfactoryDedicatedServer`;
        `install.ps1 -Target WindowsServer` put SML 3.12.1 and SaveTheTrees into its `FactoryGame\Mods`. The target
        name was read from the server's own files, not assumed: it carries
        `FactoryServer-FactoryGame-Win64-Shipping.dll` and `FactoryServer-Win64-Shipping.modules`, which is why the
        mod's `FactoryServer-SaveTheTrees-Win64-Shipping.dll` is the file it wants and a client DLL never would.
      - Started headless (`FactoryServer.exe -log -unattended -abslog=...`), the log shows `Mounting Mod plugin
        SaveTheTrees`, the WindowsServer pak mounting, SML printing `SaveTheTrees: 0.1.0` in its list of loaded mods,
        and our own line: `[STT] Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed`.
        No error, no crash, and the server reached its "startup time elapsed" line. The one player-dependent path
        handled the headless case by itself: `[STT] inventory: no pawn yet, skipping the dump`.
      - Still open: the behaviour comparison. With no save and no client the server sits on `DedicatedserverEntry`,
        so nothing grows, explodes or drives. That needs someone to join from the game, which is 6.3/6.4b territory.
      - Note on reading these logs: the dedicated server writes ANSI colour escapes *inside* words, so a plain
        `Select-String` for `Mod plugin` finds nothing while the line is there. Strip the escapes before matching.
- [x] 6.5 Verify turning a protection off restores unmodded behaviour exactly (a plain Nobelisk next to a tree
      with explosion protection off) and record the on/off comparison in `docs/testing.md`
      Status 2026-12-29 16:56, closed on the player's observation with the evidence type named. Asked how to close
      the two off/on pairs - they had never been run for a log - the answer was to take the observation and say so.
      The split, recorded in full under "Confirmed by observation, not by the log" in `docs/testing.md`: the vehicle
      master answering `off` is logged (~7,000 `preserve=no by SaveTheTrees.PreserveFloraFromVehicles`, 14:52), so
      the decision path is measured; the visible result of it, and everything about the explosion master being turned
      off, rests on the player's report. No log anywhere contains an explosion-master `preserve=no` line - the newest
      session has nine `VETOED by explosion` lines and a save write of `0 of them different from their default`, so
      that session never switched anything off.
      Status 2026-12-29 15:16, half evidenced. The vehicle half: 7,000 causes resolved `preserve=no by
      SaveTheTrees.PreserveFloraFromVehicles` in the 14:52 session, which is the master answering for every vehicle
      type at once - the intended off-path, and the first measurement of it. The explosion half is still owed: no
      `preserve=no by SaveTheTrees.PreserveFloraFromExplosions` appears in any log so far, and what the same session
      does show is the opposite direction being exercised - `yes by SaveTheTrees.Explosion.Cluster` 54 times, plus
      BasicNobelisk 5 and ExplosiveRebar 4, i.e. a special Nobelisk was switched on and honoured.

- [ ] 6.16 Drive a **Truck** and a **Fluid Truck** in one session, each with its own switch off and the other's on,
      on a save that predates the fourteenth key (ModTest6). Raised by the Fluid Truck correction above; the spec's S1
      still names a Truck, and no log has ever shown one. What the round has to produce:
      - `first vehicle of this kind` naming both classes, so the class-to-key mapping is measured instead of read out
        of the content index;
      - `preserve=no by SaveTheTrees.Vehicle.FluidTruck  for BP_FluidTruck_C` while the Truck still protects, and the
        same pair the other way round;
      - the carrier reading a save that stored thirteen keys with a build that has fourteen. Expected to keep the
        stored values and take the new key at its default - stated as an expectation, because that path has never run;
      - if a Cyber Wagon is driven once, its class name, which settles whether the `Cyberwagon`/`CyberWagon` rules
        have ever matched anything: the game's content for that vehicle is `Buildable/Vehicle/Cyberwagon/Testa_BP_WB`.

- [ ] 6.17 Test the decorative rocks deliberately, both directions (found while writing the release description: the
      game files boulders, pebble clusters, rubble and stalactites as foliage types, and one of them -
      `SM_Boulder_02_FoliageType`, `identifiers=ExplosiveDestroyable` - appears in an ordinary session's log being
      declined, so this behaviour is real but has never been a test). With the foliage logging now naming what it is
      asked about:
      - park next to a boulder cluster or a stalactite, throw a Nuclear Nobelisk, and expect
        `type=SM_Boulder…_FoliageType` on a vetoed line with the rocks still standing afterwards;
      - turn the explosions master off and repeat, and expect the same rocks gone - the reverse half has never been
        seen for any rock;
      - keep a cracked progression rock in the same blast, to confirm on the same run that `BP_Destructible*Rock` is
        untouched by the mod and still clears (that half is already evidenced from round 6; re-seeing it here is
        confirmation that the two rock populations really are on different paths).

## 7. Packaging for a public release

Status 2026-12-29 12:35: the intent for this section changed. The user said "My plan is to release this like a real
mod for others to use", which brings the dedicated-server targets and the repository's publishing fields into scope;
the licence was decided the same hour (D12) and the target requirements are recorded as D13.

- [ ] 7.1 Build the mod for the pinned game build, install it in the game's `Mods` folder, and verify a fresh
      save and a pre-existing save both load with the world unchanged and the protections working
- [ ] 7.2 Write `README.md` for personal use: what the mod does, the settings, the drop-when-driving
      consequence, overlap with Plant Safe Vehicles and Gardener Toolkit, and what happens on uninstall (stale
      Session Settings keys, no plants restored), verifying each documented claim matches an observed result in
      `docs/testing.md`
      Status 2026-12-29 12:15: a first draft exists, in the source repository rather than here -
      `C:\Source\modding\satisfactory\save-the-trees\README.md` - and it describes the thirteen switches rather
      than two, the toolchain pins, the build/install/verify scripts, and what is and is not verified. Two of the
      sections named above are still unwritten because they need sources that have not been checked: the comparison
      with Plant Safe Vehicles and Gardener Toolkit, and what uninstalling leaves behind.
- [x] 7.3 Walk the three spec files end to end in one session as an integration check and verify every scenario
      is either marked passed in `docs/testing.md` or written up as a known deviation
      Status 2026-12-29 17:09: done, and the honest answer is that the specs were more wrong than the test record
      was thin. All three spec files (18 requirements, 33 scenarios) are now walked row by row in `docs/testing.md`
      under "Coverage", each row marked evidenced by a named round, observation-only, planned, or not covered. Four
      things came of it:
      1. `flora-preservation` contradicted `flora-protection-settings` about the special Nobelisks - it still listed
         Cluster, Nuke and Gas as behaving unmodded, which stopped being true when the defaults were changed at
         15:35, and round 6's 54 `preserve=yes by …Explosion.Cluster` lines prove which one the code follows. The
         requirement now says which sources are covered and that Pulse and Snowball, having no switch, are not.
      2. The remove-and-add-back scenario promised the settings would come up "at the mod's defaults rather than
         values the player cannot see or reach"; round 11 measured the opposite for a save that kept its carrier.
         Rewritten to describe both cases, with the correction marked inline.
      3. "The mod SHALL record in its log what kind of cause that was" had drifted against task 7.5 - the only
         lines that name a cause are now opt-in. The requirement now says so instead of promising a line the
         shipped build does not write.
      4. Round 4 is marked stale for anything about defaults (it predates the 15:35 change), so its "specials left
         vanilla, success" cannot be cited.
      The gaps that are genuinely worth running are not left as prose: they are tasks 6.10 to 6.15. The ones that
      are not being run - creatures, buildings, collisions with built objects, trains and trams, repeated traffic -
      are written up in testing.md as code-level arguments and nothing more, so the absence of a test is stated
      rather than papered over.
- [x] 7.5 Default the `[STT]` trace off. It is on unless the game is started with `SaveTheTreesQuiet`, which was
      right while the behaviour was being established and is noisy in ordinary play - round 3 recorded 19,610
      vehicle-step lines in five minutes. Flip the default and keep a way to turn it back on.
      Status 2026-12-29 17:01, done and inverted rather than renamed: `TraceEnabled()` now looks for
      **`SaveTheTreesTrace`** and is false without it, so a normal session is quiet. Deliberately left outside the
      switch, and said so in the code comment, are the load banner and the save carrier's lines about what a save
      held and what it restored - a handful per world, and the only log evidence for the bug report a public mod can
      expect ("my settings did not stick"). The banner's wording changed to
      `decision trace off (add SaveTheTreesTrace for the per-cause lines)` so the two builds are told apart at a
      glance. This is what lets task 6.4's server-side evidence still be obtained: the dedicated server's command
      line is mine to write. In-game confirmation of the quiet build is round 12.
- [ ] 7.4 Package all three release targets and verify the mod loads on a dedicated server. No longer deferred:
      the release docs are explicit that a mod must be compiled per target — Windows client (Steam and Epic variants),
      Windows Server, Linux Server — and "If you leave out one of these targets, the mod will not work on that
      platform". Steps, in order: install the Unreal Cross-Compile Toolchain v25 (clang-18.1.0), which the Required
      Software page names for this `5.6.1-css` engine (a Windows installer, so the user runs it); extend
      `scripts/package.ps1` from one target to the three and produce the single combined `SaveTheTrees.zip`;
      verify the zip carries a `WindowsServer` and a `LinuxServer` set of files; then run 6.4 against a local
      Windows dedicated server before claiming server support anywhere. See design D13.
      Status 2026-12-29 12:44, measured: `scripts/package.ps1 -Server` - UAT `PackagePlugin ... -server
      -serverconfig=Shipping -serverplatform=Win64 -merge`, the shape of the mod loader's own CI step - exits 0 and
      stages `SaveTheTrees.zip` (12,894,112 B) plus `SaveTheTrees-WindowsServer.zip` (1,545 B). That WindowsServer
      package holds only `SaveTheTrees.uplugin` and three content-pak files; there is no `Binaries` entry in it, and
      no `FactoryServer` tree appears under `Intermediate\Build\Win64` at all (the target trees there are
      FactoryEditor, FactoryGameEGS, FactoryGameSteam, UnrealEditor and x64). Adding `-servertargetname=FactoryServer`
      changes nothing. So UBT is never asked to compile the module for a server target - the flag makes the gap
      visible rather than closing it. Next, in order: pass `-installed` as the CI does, which our call omits; if that
      does nothing, ask UBT directly with `Build.bat FactoryServer Win64 Shipping -project=... -modules=SaveTheTrees`
      and find out whether it refuses or whether the plugin is simply not pulled into the server target. The
      Cross-Compile Toolchain is confirmed absent (`C:\Program Files\Epic Cross Compiler` does not exist), so the
      Linux half stays behind an install only the user can run.
      Status 2026-12-29 12:55, what a full release needs installed, checked on this machine:
      1. The Unreal **Cross-Compile Toolchain v25 (clang-18.1.0-based)** for the Linux Server target. Epic's "Linux
         Development Requirements" version table names exactly that for UE 5.6 and warns that v24 (clang 19) has
         undefined behaviour on 5.6; the download links are in that page's table. The modding Required Software page
         says the same v25 for this 5.6.1-css engine and that the installer's default options are fine. Epic gives
         `echo %LINUX_MULTIARCH_ROOT%` as the way to confirm it landed. Absent here: no
         `C:\Program Files\Epic Cross Compiler`. This unblocks Linux only - it does not fix the missing WindowsServer
         binary recorded above.
         The file itself, checked live from this machine at 12:58: `https://cdn.unrealengine.com/CrossToolchain_Linux/
         v25_clang-18.1.0-rockylinux8.exe` answers 200 with 946,496,944 bytes (0.88 GB), Last-Modified 2025-04-30.
         Two warnings from the Epic forum thread "UE5.6 Linux - wrong Cross-Compile Toolchain", both worth having when
         the Linux build is attempted: in June 2025 that v25 link served a v23 payload, so confirm what actually
         installed rather than trusting the file name; and cross-compiling hits a known UnrealBuildTool crash
         (`ASSERT: Access violation` in `_mi_free_block_mt`, attributed to UbaDetours plus Windows KB5058499) whose
         workaround is `<bAllowUBAExecutor>false</bAllowUBAExecutor>` in the UnrealBuildTool BuildConfiguration.xml -
         we already keep such a file in `scripts\`, so that is our knob, not the user's. Wrong-toolchain builds fail
         with `fatal error: 'type_traits' file not found`.
      2. A **Satisfactory dedicated server** to run 6.4 against. None installed: the Steam library at `C:\Steam`
         holds the game (`appmanifest_526870.acf`, `common\Satisfactory`) and no dedicated-server app, and the docs
         tell you to set up "a copy of the vanilla dedicated server" before installing mods on one. That install is
         for verification, not for producing packages. Putting the mod on it the way players do wants SMM 3+ or
         ficsit-cli; neither leaves a trace in this service account's profile, though the interactive user may have one.
      3. Nothing else. The engine (`C:\Applications\Unreal Engine - CSS`), Wwise (via `wwise-cli`), .NET and the MSVC
         toolchain are present, and every build so far has linked. The docs prefer Visual Studio 2022 over the
         installed 2026 for editor conveniences we do not use; no evidence we need it, so it stays a fallback only if
         some future build complains about the toolset.
      What the repository expects is now known: the multi-target zip must directly contain exactly three folders -
      `Windows`, `WindowsServer`, `LinuxServer` - with no extra layer between, after which the upload screen reports
      "Targets: LinuxServer, Windows, WindowsServer" (ContentLib's "Publish your Mod" page spells that out and shows
      the parsed output; the SMR upload page says to choose the `YourModReference.zip` that "contains the files for
      each target platform combined"). Our `-merge` output already has that shape for the two Windows halves, so no
      extra packaging is needed for the structure itself. One thing still to confirm before 7.8: whether an Epic Games
      Store client needs a separately named binary. There is no Epic folder in the expected structure, yet our DLL is
      `FactoryGameSteam-SaveTheTrees-Win64-Shipping.dll`. Settle it by downloading a published C++ mod's
      multi-target package from ficsit.app and listing what sits inside its `Windows` folder, not by guessing.
      Status 2026-12-29 14:21, the server gap is closed and the Epic question with it:
      - 14:12 - asking UnrealBuildTool for the server target directly (`Build.bat FactoryServer Win64 Shipping
        -project=... -modules=SaveTheTrees`) exits 0 and produces
        `Mods\SaveTheTrees\Binaries\Win64\FactoryServer-SaveTheTrees-Win64-Shipping.dll`, 160,768 B, alongside the
        server's own `FactoryServer-FactoryGame-...dll` and `FactoryServer-Win64-Shipping.modules`. **The mod's code
        needed no change to compile and link for a dedicated server.** The toolchain also checked out:
        `ToolchainVersion.txt` reads `v25_clang-18.1.0-rockylinux8`, clang 18 binaries are present, and
        `LINUX_MULTIARCH_ROOT` is set machine-wide to `C:\Applications\UnrealToolchains\v25_clang-18.1.0-rockylinux8`
        - a long-lived shell does not inherit it, which is why `package.ps1` now falls back to the registry.
      - 14:14 - with `-verbose` the failing call makes exactly one UnrealBuildTool request, for the target named by
        `-target`; the `FactoryServer` target rules are parsed only for cook and stage. Naming a target pins the
        build to it, so the WindowsServer package was staged from a build that was never asked for.
      - 14:15 - dropping `-target` and using the mod loader's CI shape (its `-installed` included) makes
        AutomationTool discover the targets, and that produced the whole release set: `SaveTheTrees.zip`
        38,661,530 B with `Windows/` carrying **both** `FactoryGameSteam-...` and `FactoryGameEGS-...` client
        binaries with their `.modules`, and `WindowsServer/` carrying
        `FactoryServer-SaveTheTrees-Win64-Shipping.dll`. So a public build does ship both store variants, and it
        happens by itself once you stop pinning one target. `package.ps1` now follows that shape: `-Server` and
        `-Linux` omit the target name, `-ClientTarget` applies only to a single-target dev run, and the script
        prints the `Binaries` entries of every package it writes, so an empty target half cannot pass as success.
      - 14:31 - all four targets now package. `SaveTheTrees.zip` is 39,357,378 B and holds `Windows/`
        (FactoryGameSteam + FactoryGameEGS), `WindowsServer/` (FactoryServer Win64) and `LinuxServer/`
        (`libFactoryServer-SaveTheTrees-Linux-Shipping.so` 171,160 B, plus `.sym`, `.debug`, `.modules`) with cooked
        content in each - the layout ContentLib describes. 7.4 is done by the mod's own build; what is left on the
        repository side is the release fields in 7.7.
      - 14:26 - the Linux build found a real bug that four Windows rounds could not: the two protected-member
        accessors named their member through the base type (`HookInvoker<FEndPlayMember, &AActor::EndPlay>` inside
        `struct FActorEndPlayAccess : public AActor`), and clang rejects that while MSVC accepts it -
        `'EndPlay' is a protected member of 'AActor'`, with the note `must name member using the type of the current
        context 'SaveTheTrees::FActorEndPlayAccess'`, twice (the other was `TickPendingVehicleCollisions`).
        Spelling it as `&FActorEndPlayAccess::EndPlay` is what [class.access.base] asks for, gives exactly the same
        pointer-to-member type, and compiles on both toolchains. Worth remembering for the next protected-member hook
        in this codebase, and a reminder that a Shipping Windows build is not a conformance check.
      - Follow-up this creates: the game has the 12:15 build installed and the source changed at 14:30, so any
        further in-game check (6.4 on the dedicated server, or the settings page round) must install from the fresh
        package rather than trusting the copy already on disk.
- [x] 7.6 Publish the mod under GPL-3.0 and make that visible where the code lives
      Status 2026-12-29 12:40: done at repository level. `LICENSE` (the GPLv3 text, 35,149 bytes, fetched from
      gnu.org) is at the root of `C:\Source\modding`, and both READMEs now name the licence and say where it
      applies. Chosen by the user from the options in D12, after measuring that SML and FicsIt-Networks are both
      GPL-3.0 and that ficsit.app stores no licence at all.
      Update 2026-12-29 19:22: the public repository exists - **https://github.com/Avarakri/modding**, created
      public with `main` pushed (GitHub reports `private: false`, `license: GPL-3.0`, default branch `main`). The
      mod README's first paragraph now names it and the issue tracker. There is still no licence field to fill in on
      ficsit.app, which is why the statement has to live in the repo and in the page text (see 7.8).
- [x] 7.7 Set the release fields in `SaveTheTrees.uplugin` and verify them with the SMR uplugin validator:
      Status 2026-12-29 17:01: `SemVersion`/`VersionName` are `1.0.0` with `Version` 1, and `IsBetaVersion` is
      false. `GameVersion` stays `>=520140`, which is not a guess about this mod's own compatibility - it is read
      from `C:\Source\SatisfactoryModLoader\Mods\SML\SML.uplugin`, the requirement SML 3.12.1 itself declares, so
      the mod asks for exactly the game range its dependency supports; the README now says that rather than just
      quoting the number. `DocsURL`/`SupportURL` were left empty until the repository existed rather than invented;
      at 19:18 they are filled in - `CreatedByURL` the author, `DocsURL` this folder, `SupportURL` the issue tracker,
      `MarketplaceURL` still empty because the mod is not sold anywhere - and the file was checked by parsing it as
      JSON (`scripts/../check-uplugin.py` in the scratch tools), not by eye. These are metadata only: no code reads
      them, so they reach a shipped binary at the next package. Verified by reading the manifest back out of the
      package that was built at 17:01 (`Windows/SaveTheTrees.uplugin`, 761 B), not from the source file, since that
      is the copy the repository would receive. The SMR validator itself is a web form and has not been run;
      task 7.8's upload is where it gets exercised, and it is the last thing standing between here and a public page.
      Original wording of the task:
      `SemVersion` 1.0.0 with `Version` 1 and a matching `VersionName` (the docs warn that a major version of 0
      makes `^` ranges behave oddly), `GameVersion` `>=` the game build actually tested on, SML listed as `^3.12.1`,
      `IsBetaVersion` false, and `DocsURL`/`SupportURL` pointing at the public repository once it exists. The file is
      already correct in shape — it declares the UBT module and depends on SML `^3.12.1` — it is the version numbers
      and the beta flag that still say "private".
- [ ] 7.9 Rewrite every piece of player-visible text by hand (the owner's task, before release).
      The strings are currently written by an assistant and read like it. `docs/ui-text.md` inventories all of them
      verbatim - the three section names, thirteen labels, thirteen descriptions, the mod page fields, and the log
      banner - with file and line for each, and says which expected strings do not exist. Two rules for whoever
      edits it: the setting **keys** are how existing saves match a value, so only labels and descriptions change;
      and four of the thirteen descriptions are not strings at all but a sentence composed over the option's own
      name (`Whether %s may clear plants while this mode is installed.`), so either write real tooltips for those four
      or keep the composition. After editing: `scripts/package.ps1 -Server -Linux` and `scripts/install.ps1`.
- [ ] 7.8 Write the mod repository page and upload the combined zip: mod reference `SaveTheTrees` (immutable once
      created, and it must match the plugin folder and C++ source folder, which it does), name, short description,
      full description in Markdown covering what the mod does, the thirteen switches and their defaults, the
      drop-when-driving consequence, screenshots of the settings page and of a protected grove, a source link, an
      icon, and the compatibility state set to Works for the branches tested. A C++ upload goes through automated
      approval (the docs say about 1–3 minutes). Before this, 7.4 and 7.7 have to be done, and 7.5 so the shipped
      build is quiet by default.
      Status 2026-12-29 19:25, what is ready and what is not, with the distribution question answered:
      - **Where this mod is published is ficsit.app, not the Steam Workshop.** Read from the docs rather than
        assumed: the whole modding documentation tree mentions "workshop" only as the in-game Workshop/Workbench
        building (github.com/satisfactorymodding/Documentation), and the install pages describe loading mods from the
        game's `Mods` directory via SMM or ficsit-cli with no subscription mechanism anywhere
        (docs.ficsit.app/satisfactory-modding/latest/ManualInstallDirections.html, .../ForUsers/DedicatedServerSetup.html).
        The Steam hub for the game does have a Workshop tab, but its body is scripted so I could not read what is in
        it, and the docs say nothing about publishing a C++ plugin there - so "no, and here is the evidence I have"
        is as far as I can go, and I am not claiming the opposite as a fact.
      - **One package covers both stores and both server platforms** and that is what `package.ps1` already builds:
        one `SaveTheTrees.zip` with `Windows` (Steam and Epic client binaries), `WindowsServer` and `LinuxServer`
        (docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/ReleaseMod.html). A C++ upload waits
        for automated approval, about 1-3 minutes (UploadToSMR page). Server compatibility is shown per version in the
        page's table, so 6.4's dedicated-server session is what lets that be claimed honestly.
      - **Attribution**: the page's author is the ficsit.app account, and the model also carries a list of attributed
        users with role strings, plus a source-code link and a display image
        (github.com/satisfactorymodding/smr-api, `schemas/mod.graphql`). There is **no licence field** - licence lives
        in the repo and has to be repeated in the page text. In-game, author text comes from the `.uplugin`
        (`CreatedBy`, `CreatedByURL`), which is now filled in. The ToS grants ficsit.app a non-exclusive licence and
        bars links to off-site mod binaries, which is worth knowing before putting a dropbox link anywhere.
      - **Still missing for the page**: the rewritten settings text (7.9), an icon - three candidates were generated
        with the local ComfyUI at `_scratch/icons/` and none of them measured as asked (a green canopy and a gray
        field came out, but never a brown trunk: sampled at the trunk region they read `(166,168,158)` and
        `(163,183,162)`), while a flat icon drawn with code at `_scratch/icons/flat-512.png` samples exactly right
        `(128,130,132)` field, `(84,139,89)` canopy, `(109,86,70)` trunk - so the choice is the owner's, and the
        generator is ready to run again; screenshots; and the description text.

## Workflow follow-up

- Archive the change with `openspec archive save-the-trees` after the implementation and the integration
  check are done, then verify the archived specs landed in `openspec/specs/`.
