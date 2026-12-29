# Testing log

This is the running record of what has actually been exercised in the game, and the plan for the rounds that
have not. Per-round evidence lives in `docs/test-reports/`; this file is the index and the checklist.

## Established so far

| Round | Build | Result |
|---|---|---|
| 1-2 | 1-5 | How the game removes a plant: four foliage sinks, radial damage, and actor damage/destroy for the collectible plants. `docs/notes-2026-12-28.md` |
| 3 | 6 | First protection pass; showed the game's own tags leave out exactly the plants meant to be safe, which is why the rule is cause-based (D3), not species-based |
| 4 | 7 | **User verdict: "Test was completely successful."** Explosions and the tractor vetoed on berry bushes (245 vetoes on one bush, still standing), Spore Flowers still destructible, special Nobelisks and nuclear/cluster/shockwave left vanilla, no errors. `docs/test-reports/round-4-flora-and-vehicles.md` |
| 5 | 9 | **The settings page renders.** The thirteen switches are there, grouped as two sections - Explosions and Vehicles - with each master first in its list, and the per-type switches have no effect while their master is off. That gating is the design (`DecidePreserve` = master AND per-type), not a fault. The layout is one level flatter than intended; see "Menu structure" below. Tooltips and wording went uncommented, so those stay unverified |
| 6 | 14:31 | **Client log read for the first time.** Banner in the client confirms the build: `13 session setting(s) registered, 11 hook(s) installed`. The vehicle pair happened: 29,025 causes `preserve=yes by SaveTheTrees.Vehicle.Tractor` and 7,000 `preserve=no by SaveTheTrees.PreserveFloraFromVehicles` (master off). A special Nobelisk was switched on and honoured: 54 `yes by SaveTheTrees.Explosion.Cluster`, plus BasicNobelisk 5, ExplosiveRebar 4. 161 sink lines show `VETOED by explosion` on bushes/mushrooms/flower bushes; collectible plants come through as `protected=yes -> allowed` as designed. Nothing mod-side errored. The log's last write is 15:01, so this session predates the SubOptionTo change |
| 7 | 15:35 | **Defaults changed at the user's request: all thirteen switches are now on** (design D10 revised). **Persistence tested and it fails - but not for us alone:** SML's own Force Allow Cheats does not survive a save and reload either, so the storage path is the limitation, not our code. See "Settings do not persist"; the options are priced in `design.md` F1 and the direction is an open decision |
| 8 | 16:11 binary, no session | The save carrier was built and installed (187,904 B): the thirteen values stored in the save file by an actor implementing the game's own save interface, fed back into the session settings on load |
| 9 | 16:13, **187,904 B** | **Settings now persist across save and reload - the defect from round 7 is closed.** Change Tractor off, save, quit, reload: the log shows the carrier `loaded with 13 stored setting(s) from the save file`, `restored SaveTheTrees.Vehicle.Tractor = off (the session had on)`, and fifteen seconds later the independent snapshot reads `1 of 13 differ from their default (SaveTheTrees.Vehicle.Tractor=off )`. A second save re-captured it. The two design unknowns are both resolved positively: the game does serialise a subsystem SML spawned, and the restore lands after SML's travel-URL read. Nothing in the save path complained. Not yet run: remove-the-mod and add-it-back (tasks 6.8/6.9), and Session A's other checks. See "The save carrier" |
| 10 | 16:27-16:33, mod **removed** from the game | **Removing the mod mid-game is clean.** ModTest3, which carries thirteen values, loaded and played with the mod gone; the game skipped our actor as a `deleted class` and reported `NO LOAD ERRORS FOUND`, and the session contains no `LogSaveTheTrees` line at all. The save's thirteen stale settings keys parsed without complaint. Saved as ModTest4, which therefore has no carrier - that is the save for the add-back half. See "Round 10" |
| 11 | 16:36-16:43, mod **added back** | **The add/remove promise is proven in both directions.** A save written while unmodded (ModTest4) loaded with the mod re-installed: `holding 0 value(s)`, settings at the documented all-on defaults (`0 of 13 differ`), protection live (nine explosion vetoes), and its first save wrote a carrier. ModTest3, which kept round 9's values through the removal, gave them back once the mod was reinstalled: `restored SaveTheTrees.Vehicle.Tractor = off`, agreed with by the independent snapshot. No load-error summary in the log at all. See "Round 11" |
| 12 | 17:13, **188,928 B** release build | The decision trace is off by default (task 7.5): `SaveTheTreesTrace` on the command line brings the per-cause lines back, while the banner, the save carrier's lines and the first sighting of any unnamed cause stay. Version fields set for release (`1.0.0`, `IsBetaVersion` false). The same round also ran task 7.3, the row-by-row spec-to-record check, which is the "Coverage" section below and which corrected four statements in the specs rather than adding tests; the six gaps it found that are worth running became tasks 6.10-6.15, and the exception just mentioned - the unnamed-cause line staying on - is the one code change it asked for. The merged all-target package built: 39,677,958 B holding `Windows` (both FactoryGameSteam and FactoryGameEGS client binaries), `WindowsServer` and `LinuxServer` (`libFactoryServer-SaveTheTrees-Linux-Shipping.so`). That package is what is installed in the client now, and **it has not been played yet** - the smoke test is round 12's open half |
| - | current | Linux and dedicated-server targets compile; the mod loads headless on a Windows dedicated server (`[STT] Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed`, no error) |

## What is owed, and who can do it

Everything below needs someone in the game. I read the logs afterwards, so "done" means you played it and told
me - you do not have to interpret anything.

**The build to play is the one installed now**: the release build, packaged and installed 2026-12-29 17:13
(`FactoryGameSteam-SaveTheTrees-Win64-Shipping.dll` **188,928 B**, with the EGS and dedicated-server binaries beside
it in the same package; the development builds were 160,768-187,904 B, and the 17:01 packaging of the same source
was 188,416 B before the unrecognised-cause line was made unconditional). Its contents were checked against the
source with `scripts/verify-dll.ps1`: all thirteen setting keys present, the banner string present, `SaveTheTreesTrace`
present, `SaveTheTreesQuiet` gone. It has **not been run in game yet**, which is what round 12 below is for.

**The decision trace is off in this build** (task 7.5). A normal session now logs a handful of lines, not thousands:
the load banner, the save carrier's lines about what a save held and what it restored, and - deliberately - the first
sighting of any cause the mod's rules do not name, which stays visible because it is the one finding a release build
has to be able to report on its own. Everything else per-cause -
`VETOED`, `preserve=no`, the plant and vehicle lines, the settings snapshot and the foliage inventory - appears only
when `SaveTheTreesTrace` is on the command line (a Steam launch option, or the dedicated server's command line, which
is how Session B will get its server-side evidence). Earlier rounds were all run with the trace on, which is why
their logs are as detailed as they are; the sessions still owed will not be, unless the flag is passed.

The first line of each session's log still tells me whether the right build ran:
`Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed, decision trace off (add
SaveTheTreesTrace for the per-cause lines)`. If the count of settings is 0, the wrong build was loaded and nothing
else in that session is worth reading. A build from before 17:01 says `tracing ON (add SaveTheTreesQuiet to
silence)` instead - that wording is how you can tell the two apart.

### Session A - single player, about 20 minutes

1. ~~Settings page~~ **done 2026-12-29** - see round 5 in the table, and "Menu structure" below for what came of it.
2. **Re-check the page after the SubOptionTo change (task 6.1 follow-up).** One minute, and it is now the only part
   of this that nobody but you can answer: does each per-type switch sit *under* its master rather than beside it?
   Whatever it looks like is the answer - if it is unchanged or odd, the change comes back out and the flat layout
   ships. ~~and are all thirteen ticked on a fresh save~~ **the values are confirmed** - round 11's load of an
   untouched save logged `0 of 13 differ from their default`, which is the all-on default working. Only the layout is
   unknown.
3. ~~Off restores vanilla exactly (task 6.5)~~ **closed 2026-12-29 on the player's observation, not on a log line.**
   See "Confirmed by observation, not by the log" below - the evidence here is weaker in kind than everywhere else in
   this file, and that is stated deliberately.
4. ~~Vehicles (tasks 5.2, 6.5)~~ **closed the same way.** The one part that *is* logged is the vehicle master
   answering off: about 7,000 causes resolved `preserve=no by SaveTheTrees.PreserveFloraFromVehicles` in the 14:52
   session. What is not logged anywhere is what the player saw as a result. The tractor-handling glance is also the
   player's, reported as normal.
5. ~~Persistence~~ **closed 2026-12-29 16:17 (round 9).** It was diagnosed first - neither our settings nor SML's own
   Force Allow Cheats survive a save and reload, which is why the mechanism is written up under "Settings do not
   persist" - and then fixed with the save carrier, so a switch changed mid-session now comes back with the save.
   See "The save carrier".
5b. ~~Whether a value set during save *creation* persists~~ **not needed.** With the carrier, what a save remembers
   no longer depends on when the value was set.

5c. **Round 13 - the things the coverage check found untested (tasks 6.10-6.15).** About ten minutes, in any save, and
   only worth running with `SaveTheTreesTrace` on the command line, since this is a release build:
   - cut a protected bush with the chainsaw and pick a berry from a protected bush - both must work normally (6.10);
   - turn the **Truck** switch off, drive a Truck into a bush (it must go), then a Tractor into another (it must
     not) - nothing but a Tractor has ever been measured (6.11);
   - blow up a Gas Pillar (it must break and its gas must stop) and set off a Nobelisk next to a cluster of live
     Nobelisks on the ground (they must still chain-detonate) (6.13);
   - look at an area that was cleared before the mod was installed: it must still be clear (6.14);
   - open the mod's settings **while creating a new save**, and read one of the descriptions out loud to me - any
     one will do, because nobody has confirmed the text is shown at all (6.12);
   - load **ModTest4** last and save over it, so a carrier created by adding the mod mid-game is written and then
     read back (6.15).

### Getting the client log

After the session, run this in your own shell and tell me you ran it:

    powershell -NoProfile -ExecutionPolicy Bypass -File C:\sessions\satisfactory-mod\_scratch\copy-game-log.ps1

It copies `FactoryGame.log` (and its dated backups) into `C:\Sessions\satisfactory-mod\_scratch\game-logs\`, which
I can read. Your own profile's `…\AppData\Local\FactoryGame\Saved\Logs` is access-denied to the account I run
under - measured, `Test-Path` returns *Access is denied* - which is why the copy has to come from you.

### Session B - dedicated server, about 15 minutes (I start the server; you only join)

6. **Server authority (tasks 6.3, 6.4).** I start the local dedicated server; you join it and host a new
   world. In that session, flip `Preserve flora from vehicles` off from your client and drive a vehicle
   through flora; the removals must happen, and the `[STT]` lines must be in the **server's** log, not
   because your client decided anything. Then flip it back on and confirm the same drive protects. This is
   the test that the enforcement is server-side and that a connected player's settings are the session's
   settings.
7. Save from the client and exit. I read `FactoryServer.log` from the server install afterwards.

A real second player (a friend joining a hosted session) would strengthen 6.3 further - two clients disagreeing
about nothing - but it is not needed for the above.

## Settings do not persist (**closed 16:17 by the save carrier, round 9**; kept because the mechanism is the reason
the carrier exists)

Round 9 closed this: a switch changed mid-session now survives a save and a reload, and the mod acts on the restored
value. The diagnosis below is what led to the fix, and the mechanism in it was confirmed directly in the 16:17 log -
the load travel URL still carries the creation-time snapshot, which is why the values have to be carried outside that
channel.

**The control was run and it came back negative for SML too:** the user turned SML's own **Force Allow Cheats** on,
saved, quit and reloaded, and it came back at its default - the same as our switches. Both go through the same
storage path, so nothing in this mod's code is at fault. What the game appears to keep is the **creation-time**
snapshot of a session's settings (its own save field is named `InitialCustomSessionSettings`,
`FGSaveManagerInterface.h:369`), and mid-session changes to it are not written back. SML has an open enhancement
request in exactly that shape (#203) and no bug report, so there is nothing to update our way out of this.

The one experiment that would narrow it further is a value chosen **at save creation** rather than mid-session, and
the settings-snapshot line in the 15:35 build has not appeared in a copied log yet. The three ways forward -
document it, persist the values ourselves, or move the switches to the game's Advanced Game Settings - are priced in
`design.md` as finding F1; which one to take is the user's call.

In-session behaviour is fine: the 14:52 log answers 7,000 causes with `preserve=no by
SaveTheTrees.PreserveFloraFromVehicles` after the master was turned off. What fails is that the value is not there
after a save and reload.

How the values are meant to travel, read from SML's source
(`Mods/SML/Source/SML/Private/SessionSettings/SessionSettingsManager.cpp`) and matched against the game log: they
are serialised into a **`SessionSettings=` option on the map travel URL** and read back at game-mode init from
`GameModeBase->OptionsString`; SML rewrites that option on the running game mode whenever a setting changes
(`OnOptionUpdated`, line 141), and `SerializeSettingsToString` (line 152) **skips any setting whose
`GetPendingAppliedValue()` is empty**. The modding docs say the same from the other side: "Session Settings are
currently stored in the Map Travel URL".

Measured across every log on this machine: each travel URL carries a `SessionSettings=` option, and it always holds
exactly one entry - `SML.ForceAllowCheats=…` - never a `SaveTheTrees.*` key. Loading an existing save does replay
an options string (a travel shows `…?loadgame=ModTest_CALCULATOR?…SessionSettings=…`), so the replay half works.
What is not settled is whether our values were ever in that string, and the two candidate causes are:

1. our settings never get serialised into it - plausible, because SML skips an empty `GetPendingAppliedValue()` and
   our settings use `FGUserSettingApplyType_UpdateInstantly`; or
2. the game does not store the game mode's *current* options in the save at all, which would affect every mod's
   session settings and is not ours to fix - the SML repository has an open issue in exactly that shape
   ("Session Settings distinction between map URL and subsystem saved settings", #203).

The 15:35 build adds the line that separates them: `[STT] settings as the mod sees them: N of 13 differ from their
default (…)`, read at world init through the same `ResolveSetting` path the hooks use. Compared with the travel URL
of the same load, that names the cause.

## Menu structure

What the game's own headers allow, read on 2026-12-29 after the menu check came out flatter than planned
(`Source/FactoryGame/Public/Settings/FGUserSetting.h`):

- `FSettingsWidgetLocationDescriptor` has four fields: `CategoryClass`, `SubCategoryClass`, `SubOptionTo`,
  `MenuPriority`. The doc comment on `SubCategoryClass` says it "represents a more specific category for a setting,
  **which is shown when expanding the main category class**". So a settings page has exactly two levels of
  grouping, and the mod already used them: `USaveTheTreesCategoryRoot` ("Save the Trees") as the category, and
  `USaveTheTreesCategoryExplosions` / `…Vehicles` as the sub-categories. What the player sees is therefore exactly
  what the API describes - the two sections, with rows inside them ordered by `MenuPriority`, which is why each
  master (priority 0 in its group) comes first.
- There is no third level of category. What *is* available is `SubOptionTo`, "a setting that this one is an option
  of" - a row hanging off another *setting* rather than off a category. That is the relationship this mod actually
  enforces, so as of 15:05 the eleven per-type rows set `SubOptionTo` to their master's setting object (created
  earlier in the same loop; the table's order is what guarantees that, and a null pointer falls back to a plain row).
- Unproven: how the game's Blueprint renders `SubOptionTo` - indent, collapse-until-the-parent-is-on, or nothing.
  Nothing in the C++ reads it (only the deprecated per-setting fields do, in `FGUserSetting.cpp:39`), so it is
  answered by one look in the menu, not by reasoning.

## Trace volume, measured 2026-12-29 (input to task 7.5)

The single client log from 14:52-15:01 contains **37,128 `[STT]` lines**, and 36,088 of them are one kind:
`setting resolved for this cause: preserve=… by …`. They come from opening a cause window on the vehicle's every-tick
foliage step: the vehicle pair in that one session accounts for 36,025 of them, and 97% of the log is that line
repeating the same answer. It costs nothing once 7.5 turns tracing off, but tracing is what a player is asked to
turn on when reporting a problem, so 7.5 should also make that line say something once per change rather than once
per tick (the per-occurrence decision lines - `sink …`, `radial damage …`, `plant destroy …` - are few and are the
useful ones; they stay as they are).

## Round 10 - remove the mod mid-game (tasks 6.8/6.9)

**Half 1, removal: verified at 16:33.** The mod was taken out by moving `FactoryGame\Mods\SaveTheTrees` to
`FactoryGame\Mods-disabled\SaveTheTrees` at 16:27 - nothing deleted, only `SML` left in `Mods`, and a recursive
search of the game tree found no other copy; the client was not running at the time. The user then loaded the save
that already carries thirteen values (ModTest3), reports it loaded and played normally, and saved it as a new save,
ModTest4. From that session's log (`game-logs/FactoryGame_.log`, last write 16:33:22):

```
LogUObjectGlobals: Warning: Failed to find object 'Class /Script/SaveTheTrees.SaveTheTreesSettingsCarrier'
LogSave: Warning: Got object [Persistent_Level:...PersistentLevel.SaveTheTrees_SaveTheTreesSettingsCarrier] of deleted class [/Script/SaveTheTrees.SaveTheTreesSettingsCarrier]
LogSave: Warning: ========= Unknown Classes =========
LogSave: Warning: /Script/SaveTheTrees.SaveTheTreesSettingsCarrier
LogSave: Display: ========= [] NO LOAD ERRORS FOUND =D =========
```

That is the ordinary modded-save case in the game's own words: the actor in the file belongs to a class the loader no
longer has, it is skipped, and the load is reported as having no errors. Three more things that log settles:

- **Nothing of ours ran at all** - zero `LogSaveTheTrees` matches in the whole session, no banner, and
  `LogPluginManager` mounts only SML. There was no half-installed state that could misbehave.
- **The stale settings keys are harmless**, which is what the risk note "removing the mod leaves stale keys in old
  saves" was worried about. The load URL still carried all thirteen `SaveTheTrees.*` values from that save's
  creation snapshot; SML parsed them without complaint and nothing read them.
- The other entries in that summary (`Build_Locker_MK1_C_…`, an unloaded World Partition cell) appear in sessions
  where the mod is installed too, so they are the save's own and not ours.

A save was written at 16:33:15 - the `New/Old Root size mismatch!` line that accompanies every save on this install.
The log never prints a save file name, so "named ModTest4" is the user's report rather than something read here.

**Half 2, adding it back: verified at 16:43, in round 11 below.** The mod was put back at 16:36 by moving the folder
back to its original path. Saving *as* ModTest4 rather than overwriting ModTest3 had left two useful saves:

- **ModTest4** was written while unmodded, so the carrier is not in it. Loading it should log `alive in world
  Persistent_Level, holding 0 value(s) from the save file so far` with no restore, and the settings should be at
  their documented all-on defaults. That is task 6.9, and `holding 0` is the correct outcome, not a fault.
- **ModTest3** still carries the thirteen values from round 9, so loading it should restore `Tractor=off` again - the
  remove-then-add-back case: values set before the mod was removed come back once it is installed again.

## Coverage: what the three specs promise, against what this file actually evidences (task 7.3, 17:09)

Read the status column as: **E** evidenced here, by a named round and usually a quoted line · **O** closed on the
player's observation, see "Confirmed by observation, not by the log" · **P** planned, in Session A/B or round 12 ·
**N** not covered anywhere. Row names are shortened; the requirement text is in `openspec/.../specs/`.

One caveat over the whole table: **every piece of gameplay evidence below comes from a development build** (7 →
187,904 B). The release build (188,416 B, 17:01) has not been played, and from 17:01 the per-cause lines -
`VETOED`, `preserve=…`, the settings snapshot, the unrecognised-cause line - exist only with `SaveTheTreesTrace`.
So for most rows below, re-running the evidence on the shipping binary needs that flag.

| Spec | Requirement / scenario | Status |
|---|---|---|
| flora-preservation | protected explosions do not remove plants | **E** R4 ("245 vetoes on one bush, still standing"), R6 (161 `VETOED by explosion`, BasicNobelisk 5, ExplosiveRebar 4), R11 (nine vetoes on a fresh-mod load) |
| | …and no removal record reaches the save | **N** no save-content inspection exists anywhere; R10/R11 inspect settings keys only |
| | S1 boulder + surrounding forest | **~** the flora half E; "the boulder is removed as unmodded" **N** - the word boulder does not appear in this file |
| | S2 spore patch with undergrowth around it | **~** Spore Flowers destructible E (R4); the combined patch was never staged |
| | S3 Explosive Rebar | **~** decision lines only (`ExplosiveRebar 4`); no played Rebar scenario |
| | Spore Flowers stay destructible | **E** R4 |
| | Gas Pillars stay destructible, and the gas stops | **N** |
| | a Nobelisk chain reaction still works | **N** |
| | protected plants stay harvestable - hand-picking | **~** R6's `protected=yes -> allowed` lines name no causer, so they are not evidence of picking; not in the observation table either |
| | protected plants stay harvestable - chainsaw | **N** |
| | everything else unchanged (creatures, buildings, resource nodes, equipment) | **N** - reasoned, see "not going to run" below |
| | a Nobelisk variant with no switch keeps its vanilla effect | **N** |
| | plants already gone stay gone | **N** - R10/R11 say the saves "loaded and played normally", which is not a clearing check |
| flora-protection-settings | options are save-scoped and in the in-game menu | **E** R5 (the page renders, two groups, each master first) |
| | …reachable when a save is created | **N** as a test; the only hint is indirect (R10: the load URL carried the thirteen keys from that save's creation snapshot) |
| | …each option states in plain language what it controls | **N**, and half contradicted - R5: "Tooltips and wording went uncommented, so those stay unverified" |
| | S1 choosing options when starting a save | **P** the nesting is Session A item 2; the save-creation entry point is **N** |
| | S2 an option takes effect mid-session, no restart | **E** R6: 7,000 `preserve=no by SaveTheTrees.PreserveFloraFromVehicles` after an in-session flip |
| | a master and a switch per cause | **~** thirteen registered is consistent (R6, R11, the server row), but the eleven causes are never enumerated - Truck, Explorer, Golf Cart, Cyber Wagon and the Gas Nobelisk appear nowhere |
| | protected only when both switches are on | **E** R5 ("the per-type switches have no effect while their master is off", and `DecidePreserve` is master AND per-type) |
| | S1 one cause off, the rest protected (Truck vs Tractor) | **N** - the only per-type switch ever turned off in the record is Tractor (R9, R11); the Tractor side is proven, the per-vehicle mapping for any other vehicle is not |
| | S2 opting a special Nobelisk in | **E** R6 (54 `preserve=yes by SaveTheTrees.Explosion.Cluster`); "although it was cleared before" is inferred from R4, not run as a before/after pair |
| | S3 a master off and back on | **O** for the behaviour; **N** for whether the per-type values survive the master being toggled |
| | an unlisted cause keeps the master's answer and is named in the log | **N** - never exercised; and the naming half is now opt-in, corrected in the spec |
| | every switch on by default | **E** R11 `0 of 13 differ from their default (none)`. Caveat: that is an add-mid-game load, not a newly created save |
| | S1 first run with no configuration (Nobelisk, Cluster, tractor) | **~** defaults and protection at defaults E (R11); Cluster and a tractor at defaults in an untouched save **N** |
| | S2 the unmodded Cluster back after turning its switch off | **N** - the only direction Cluster was ever switched was *on* (R6) |
| | one rule for everyone in the session; a guest may change it | **P** Session B. The only server evidence is a headless load, which proves loading, not authority |
| | settings are stored with the save | **E** R9 in full, re-confirmed R11 on ModTest3 |
| | S1 load without the mod | **E** R10 (`of deleted class`, `NO LOAD ERRORS FOUND`, zero `LogSaveTheTrees`); "behaves as unmodded" rests on "loaded and played normally" |
| | S2 added to a save that never had it | **E** R11 (`holding 0 value(s)`, `0 of 13 differ`, nine vetoes, `wrote 13 setting(s) into the save`). "the next save remembers those values" is proven as a *write* only - ModTest4 was never reloaded afterwards |
| | S3 removed and added back | **E** R11 (`restored SaveTheTrees.Vehicle.Tractor = off`); the scenario's THEN clause was wrong and has been corrected |
| | turning a protection off restores unmodded behaviour | **O** for vehicles (decision path logged in R6) and **O** for explosions, which is the weaker of the two |
| vehicle-flora-safety | vehicles do not remove the plants they drive over | **E** R4, R6 (29,025 `preserve=yes by SaveTheTrees.Vehicle.Tractor`) |
| | …and no removal record reaches the save | **N** |
| | S1 driving through a grove (trees, bushes, ferns) | **~** bushes E; ferns **N**; "no track of cleared ground" was never recorded as a visual check |
| | S2 reversing over a paleberry or nut bush | **~** a berry bush and a tractor E (R4); reversing, paleberry and nut **N** |
| | S3 repeated traffic over the same ground | **N** |
| | S1 handling over plants unchanged | **O** (the player's, reported as normal) |
| | S2 collisions with foundations, walls, conveyors | **N** |
| | every player-driven vehicle behaves the same | **N** - the Tractor is the only vehicle ever named |
| | a train or tram crossing vegetation | **N** |

### What that check changed - in the specs, not in the code

1. **flora-preservation contradicted the settings spec** on the special Nobelisks: it listed Pulse, Cluster, Nuke,
   Gas and Snowball as behaving unmodded, while the settings spec makes Cluster/Gas/Nuclear/Shockwave switchable
   causes that default on - and R6 logged 54 `preserve=yes by SaveTheTrees.Explosion.Cluster`, so the record sided
   with the settings spec. The requirement now says which sources are covered and that Pulse and Snowball, having
   no switch, are not.
2. **Round 4 is stale for anything about defaults.** It records "special Nobelisks and nuclear/cluster/shockwave
   left vanilla" as a *success*, which was correct against the pre-15:35 default set and is not citable now. Do not
   use round 4 as evidence about defaults.
3. **The remove-and-add-back scenario promised the wrong outcome** ("at the mod's defaults rather than values the
   player cannot see or reach"). Round 11 measured the opposite for a save that kept its carrier, which is the
   better result and what the requirement's own first sentence asks for. Scenario rewritten, with the correction
   marked.
4. **The unlisted-cause requirement had drifted against task 7.5** - the only lines that name a cause had become
   opt-in, so a release build answered an unknown explosion correctly and said nothing. Here the spec was the better
   of the two, so the code moved: that one line is now written the first time each distinct cause is seen, capped at
   twenty, as the single exception to the opt-in trace. A cause the rules do not name is the finding a shipped build
   has to be able to report by itself, and it is bounded, so it cannot bring back the round-3 flood. The requirement
   keeps its wording and gains a scenario saying the line needs no flag.

### Gaps worth closing before release (added as tasks)

- **Cutting and picking protected plants still works** - the chainsaw and hand-picking scenarios. Of everything
  untested this is the one a player would notice first: if the mod over-protects, that is how it would show.
- **A vehicle other than the Tractor, with its own switch off** - the spec asks for a Truck by name. The mapping
  from vehicle class to setting key is only proven for the Tractor; the other five keys are never known to have
  answered anything.
- **The settings page at save creation, and reading the descriptions.** The option text is a stated obligation and
  has never been read by anyone.
- **Gas Pillars staying destructible, and a Nobelisk chain reaction** - both explicit promises about what the mod
  does *not* touch, and neither has been touched in a test.
- **A clearing made before the mod was installed stays cleared.**
- **Reloading ModTest4 after it gained a carrier** - the add-mid-game case is proven up to the *write*; the read
  back of a carrier that a mod-added save created is not.

### Gaps I am not going to run, and why

Not tested, with the reason stated so it does not read as a pass: creatures, buildings, resource nodes, equipment,
vehicle collisions with built objects, trains and trams, and repeated traffic. For the vehicles the argument is
structural - the hook is on `AFGWheeledVehicle`, so a train is not reached by it at all - and for the rest the
mod's hooks are on plant removal and damage, with the actor path filtered by a name test that no creature class
matches. Those are code-level arguments, not observations; they stay in this file as arguments and nothing else.

## Confirmed by observation, not by the log

Most lines in this file are backed by a log excerpt. Two checks cannot be, and were closed on the player's report
instead. Asked how to handle that, the answer was to take the observation and say so - so the evidence type is named
wherever it applies:

| Check | What the logs do carry | What rests on the player's word |
|---|---|---|
| Turning `Preserve flora from vehicles` off lets vehicles remove flora again | the decision path: ~7,000 `preserve=no by SaveTheTrees.PreserveFloraFromVehicles` in the 14:52 log | that the flora visibly went away, and that turning it back on protected it |
| Turning `Preserve flora from explosions` off restores unmodded behaviour | nothing - no `preserve=no` line for the explosion master appears in any copied log; the newest session has nine `VETOED by explosion` lines and its save write says `0 of them different from their default`, so nothing was turned off in it | a Nobelisk killing a bush with the master off, and the same bush surviving with it on |
| Tractor driving and collecting feel unchanged while flora is protected | the hook and gate lines showing the checks are cheap and never cancel an action | the feel of driving |

The practical difference matters if one of these ever breaks: a log-backed claim can be re-checked against an old
session, an observation-backed one needs a new session. The vehicle pair is the better-evidenced of the two behaviour
pairs, because the `preserve=no` lines at least prove the master was read and answered `off` - it is only the visible
consequence that is unrecorded. For the explosion master, even that half is missing.

## Round 11 - the mod is added back (task 6.8 half 2, and 6.9), verified 16:43

The mod was back in `Mods` from 16:36, and this session loaded both saves the removal round had left: **ModTest4**,
written while unmodded so it has no carrier, then **ModTest3**, which still carries round 9's thirteen values. The
user's verdict: "Confirmed success across the board." From that log (`game-logs/FactoryGame_.log`, 16:43:25):

```
16:41:42  [STT] Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed   <- right build
16:42:01  [STT] save carrier: alive in world Persistent_Level, holding 0 value(s) from the save file so far
16:42:17  [STT] settings as the mod sees them: 0 of 13 differ from their default (none)
16:42:24  [STT] sink RemoveFoliageInstances(...) -> VETOED by explosion  type=SM_PineTree_01_FoliageType  (9 such lines)
16:42:50  [STT] save carrier: wrote 13 setting(s) into the save, 0 of them different from their default
16:43:02  [STT] save carrier: the save system is loading this actor
16:43:02  [STT] save carrier: loaded with 13 stored setting(s) from the save file
16:43:03  [STT] save carrier: alive in world Persistent_Level, holding 13 value(s) from the save file so far
16:43:07  [STT] save carrier: restored SaveTheTrees.Vehicle.Tractor = off (the session had on)
16:43:07  [STT] save carrier: restore finished, 1 value(s) applied, 12 already matched
16:43:20  [STT] settings as the mod sees them: 1 of 13 differ from their default (SaveTheTrees.Vehicle.Tractor=off )
```

That closes both halves of the add/remove requirement:

- **Added mid-game (6.9).** A save with no carrier loaded cleanly, the settings came up at the documented all-on
  defaults (`0 of 13 differ`), protection was immediately live (nine explosion vetoes), and the first save wrote a
  carrier (`wrote 13 setting(s) into the save`). `holding 0 value(s)` is the correct outcome here, and it is now the
  observed one.
- **Removed and added back (6.8 half 2).** ModTest3 still carried the values set before the mod was removed, so they
  came back once it was installed again, and the mod acted on them (`restored … Tractor = off`, agreed with by the
  independent snapshot thirteen seconds later).
- **No new complaints.** The log contains no load-error summary at all - the string `ERRORS` does not appear once - so
  nothing in that save was left unresolved after the mod returned.

What this session did **not** cover, so it stays owed: no setting was changed in it (the ModTest4 save wrote
`0 of them different from their default`, and there are no `preserve=no` decision lines), so Session A's off-restores-
vanilla pairs - explosion off/on, vehicle off/on - and the look of the settings page after the `SubOptionTo` change are
still unverified.

## The save carrier (round 9: it works)

What round 9 proved, in the order the log showed it: registration of the subsystem class; `PreLoadGame` and
`PostLoadGame` on it, so the save system reaches an actor SML spawned for the world; the new instance's `BeginPlay`
reporting `holding 13 value(s)`; the push at +2 s naming the one changed value; the fifteen-second snapshot agreeing
with it thirteen seconds later; and a second save capturing the same value again. The travel URL for that load still
carried the creation-time snapshot (`SaveTheTrees.Vehicle.Tractor=AgAAAAQAAAABAAAA` = true, and
`SML.ForceAllowCheats=AgAAAAQAAAAAAAAA` = false), which is the F1 mechanism seen directly rather than inferred.

Two things that are **not** faults: `LogSave: Warning: New/Old Root size mismatch!` beside every save is the game's
own and appears in the 28 December logs, before the carrier existed; and `holding 0 value(s) from the save file so
far` on a save made before the mod existed is the expected add-mid-game case (task 6.9).

What is still owed on the carrier is the half that motivated it - removing the mod from a save that carries values,
and adding it back (tasks 6.8/6.9).

## The save carrier (what the 16:11 build is for)

The build installed at 16:11 carries the thirteen values in the save file itself (design F1, tasks 6.6-6.7). It is
also the probe: whether the game's save system serialises an actor that SML spawned for the world has never been
observed in this mod, and whether it does decides if this design stands.

1. Load the test save, change one switch - the Tractor one is easiest to see - and press **Save**.
2. Quit to menu, load the save again, open the settings page. **Expected: the change is still there.** Before this
   build it always went back.
3. Blow something up near a plant so the game saves again, and repeat step 2 once, so it is not a one-time fluke.
4. Run the copy script, and look in the log for lines starting `[STT] save carrier:`.

What each line would tell us:

| line | meaning |
|---|---|
| `wrote 13 setting(s) into the save, N of them different from their default` | the capture ran, so the save system is asking this actor to save |
| `the save system is loading this actor` / `loaded with N stored setting(s) from the save file` | the carrier came back out of the save file - the part that was unknown |
| `restored <id> = off (the session had on)` / `restore finished, N value(s) applied` | the values reached the session, and how long after the load |
| none of those lines at all | subsystems are not serialised. The fallback is a plain level actor or a PlayerState mixin - a change of outer, not a redesign |

Also look at `settings as the mod sees them ...` fifteen seconds in. If it lists the value the save carried, the
restore beat SML's own travel-URL read; if the default is back, two seconds was not enough and the push has to hang
off an event instead of a timer.

## After these sessions

Task 7.5 (trace off by default), 7.7 (release fields in `SaveTheTrees.uplugin`), one repackage, then 7.8
(create the mod page, upload the merged `SaveTheTrees.zip`, set compatibility to Works for Stable and
Experimental). That is why the order matters: the only source change after your sessions is the trace default,
so the binary you tested and the binary that gets uploaded differ by that one line, and no code path you
exercised changes. If anything in the sessions above fails, fixing it comes before 7.5 and we re-test - which is
now what the persistence defect means.
