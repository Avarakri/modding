# Testing log

This is the running record of what has actually been exercised in the game, and the plan for the rounds that
have not. Per-round evidence lives in `docs/test-reports/`; this file is the index and the checklist.

## Established so far

| Round | Build | Result |
|---|---|---|
| 1-2 | 1-5 | How the game removes a plant: four foliage sinks, radial damage, and actor damage/destroy for the collectible plants. `docs/notes-2026-12-28.md` |
| 3 | 6 | First protection pass; showed the game's own tags leave out exactly the plants meant to be safe, which is why the rule is cause-based (D3), not species-based |
| 4 | 7 | **User verdict: "Test was completely successful."** Explosions and the tractor vetoed on berry bushes (245 vetoes on one bush, still standing), Spore Flowers still destructible, special Nobelisks and nuclear/cluster/shockwave left vanilla, no errors. `docs/test-reports/round-4-flora-and-vehicles.md` |
| 5 | 9 | **The settings page renders.** Menu check 2026-12-29 afternoon: the thirteen switches are there, grouped as two sections - Explosions and Vehicles - with each master switch listed first in its section, and the per-type switches have no effect while their master is off. That gating is the design (`DecidePreserve` = master AND per-type), not a fault. The layout is flatter than intended; see "Menu structure" below. Tooltips and wording went uncommented, so those stay unverified |
| 6 | 9 (log of 14:52-15:01, read via `copy-game-log.ps1`) | Client log read for the first time. Banner confirms the settings build in the client: `13 session setting(s) registered, 11 hook(s) installed`; the log's last write is 15:01, before the 15:11 install, so this session ran the 14:31 binary - it can say nothing about the SubOptionTo change. No `LogSaveTheTrees` Error/Warning lines and no fatal/crash lines in the file. The vehicle pair happened: 29,025 causes `preserve=yes by SaveTheTrees.Vehicle.Tractor` and 7,000 `preserve=no by SaveTheTrees.PreserveFloraFromVehicles` (master off). A special Nobelisk was switched on and honoured: 54 `yes by SaveTheTrees.Explosion.Cluster`, plus BasicNobelisk 5, ExplosiveRebar 4. 161 sink lines show `VETOED by explosion` on bushes/mushrooms/flower bushes; 673 plant end-play and 108 plant-destroy lines, collectibles `protected=yes -> allowed` as designed. Nothing mod-side errored | 
| - | current | Linux and dedicated-server targets compile; the mod loads headless on a Windows dedicated server (`[STT] Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed`, no error) |

## What is owed, and who can do it

Everything below needs someone in the game. I read the logs afterwards, so "done" means you played it and told
me - you do not have to interpret anything. The trace is on by default in this build, so every step below
leaves `[STT]` evidence I can check.

**The build to play is the one installed now** (2026-12-29 15:11, `FactoryGameSteam-SaveTheTrees-Win64-Shipping.dll`
161,280 B, SML release 3.12.1; the previous one was 160,768 B and differed only by the settings-page wiring).
The first line of each session's log tells me whether the right build ran:
`Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed`. If the count of settings is 0,
the wrong build was loaded and nothing else in the session is worth reading.

### Session A - single player, about 20 minutes

1. ~~Settings page~~ **done 2026-12-29** - see round 5 in the table, and `#menu-structure` below for what came of it.
1b. **Re-check the page after the SubOptionTo change (task 6.1 follow-up).** Same place, one minute: does each per-type
   switch now sit *under* its master instead of beside it? Whatever it looks like is the answer - if it is unchanged or
   odd, the change comes back out and the flat layout ships.
2. **Off restores vanilla exactly (task 6.5).** Turn `Preserve flora from explosions` off. Throw a basic
   Nobelisk next to a berry bush: it must die as if the mod were not installed. Turn it back on, throw
   another: the bush must survive. Same pair of shots with a Spore Flower: it must die **both** times -
   the mod never touches those.
3. **Vehicles (tasks 5.2, 6.5).** Turn `Preserve flora from vehicles` off, drive the tractor through a bush:
   removed. Turn it on, drive through another: left alone. Also worth a glance: does the tractor handle
   normally while protected - no change to how it drives or collects?
4. **Persistence (task 6.2).** Turn `Preserve flora from explosions` off, save, quit to the main menu,
   reload that save. The switch must still be off, and a Nobelisk must still destroy a bush. Then turn it
   back on, save, reload: on again.

### Getting the client log

The game writes its log into your profile (`…\AppData\Local\FactoryGame\Saved\Logs`), and that directory is
access-denied to the account I run under - measured, not assumed: `Test-Path` returns *Access is denied*. So for
the Session A and B steps to leave evidence I can read, launch the game with

    -abslog=C:\Sessions\satisfactory-mod\_scratch\client-abs.log

in its launch options (Steam: Satisfactory → Properties → Launch Options). That is the same argument I used for
the dedicated server run, and it puts the log somewhere I can open. Without it I still get everything you tell me,
just not the `[STT]` lines.

### Session B - dedicated server, about 15 minutes (I start the server; you only join)

5. **Server authority (tasks 6.3, 6.4).** I start the local dedicated server; you join it and host a new
   world. In that session, flip `Preserve flora from vehicles` off from your client and drive a vehicle
   through flora; the removals must happen, and the `[STT]` lines must be in the **server's** log, not
   because your client decided anything. Then flip it back on and confirm the same drive protects. This is
   the test that the enforcement is server-side and that a connected player's settings are the session's
   settings.
6. Save from the client and exit. I read `FactoryServer.log` from the server install afterwards.

A real second player (a friend joining a hosted session) would strengthen 6.3 further - two clients disagreeing
about nothing - but it is not needed for the above.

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
repeating the same answer. It costs nothing once 7.5 turns tracing off, but tracing is what a
player is asked to turn on when reporting a problem, so 7.5 should also make that line say something once per change
rather than once per tick (the per-occurrence decision lines - `sink …`, `radial damage …`, `plant destroy …` - are
few and are the useful ones; they stay as they are).

## After these sessions

Task 7.5 (trace off by default), 7.7 (release fields in `SaveTheTrees.uplugin`), one repackage, then 7.8
(create the mod page, upload the merged `SaveTheTrees.zip`, set compatibility to Works for Stable and
Experimental). That is why the order matters: the only source change after your sessions is the trace default,
so the binary you tested and the binary that gets uploaded differ by that one line, and no code path you
exercised changes. If anything in the sessions above fails, fixing it comes before 7.5, and we re-test.
