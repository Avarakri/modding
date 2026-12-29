# Testing log

This is the running record of what has actually been exercised in the game, and the plan for the rounds that
have not. Per-round evidence lives in `docs/test-reports/`; this file is the index and the checklist.

## Established so far

| Round | Build | Result |
|---|---|---|
| 1-2 | 1-5 | How the game removes a plant: four foliage sinks, radial damage, and actor damage/destroy for the collectible plants. `docs/notes-2026-12-28.md` |
| 3 | 6 | First protection pass; showed the game's own tags leave out exactly the plants meant to be safe, which is why the rule is cause-based (D3), not species-based |
| 4 | 7 | **User verdict: "Test was completely successful."** Explosions and the tractor vetoed on berry bushes (245 vetoes on one bush, still standing), Spore Flowers still destructible, special Nobelisks and nuclear/cluster/shockwave left vanilla, no errors. `docs/test-reports/round-4-flora-and-vehicles.md` |
| 5 | 9 | Never played. 13 session settings became real (registered at runtime), so the settings page became worth looking at |
| - | current | Linux and dedicated-server targets compile; the mod loads headless on a Windows dedicated server (`[STT] Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed`, no error) |

## What is owed, and who can do it

Everything below needs someone in the game. I read the logs afterwards, so "done" means you played it and told
me - you do not have to interpret anything. The trace is on by default in this build, so every step below
leaves `[STT]` evidence I can check.

**The build to play is the one installed now** (2026-12-29 14:31, `FactoryGameSteam-SaveTheTrees-Win64-Shipping.dll`
160,768 B, SML release 3.12.1). The first line of each session's log tells me whether the right build ran:
`Save the Trees loaded: 13 session setting(s) registered, 11 hook(s) installed`. If the count of settings is 0,
the wrong build was loaded and nothing else in the session is worth reading.

### Session A - single player, about 20 minutes

1. **Settings page (round 5, task 6.1 - the one thing never seen).** Load your usual save, open
   Session Settings, and look for the **Save the Trees** category. Expected: two groups, Explosions and
   Vehicles, with two master switches and eleven per-cause switches. Tell me what you actually see -
   including anything wrong with wording, tooltips, or order. Nothing else in this session matters if the
   controls are not there.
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

## After these sessions

Task 7.5 (trace off by default), 7.7 (release fields in `SaveTheTrees.uplugin`), one repackage, then 7.8
(create the mod page, upload the merged `SaveTheTrees.zip`, set compatibility to Works for Stable and
Experimental). That is why the order matters: the only source change after your sessions is the trace default,
so the binary you tested and the binary that gets uploaded differ by that one line, and no code path you
exercised changes. If anything in the sessions above fails, fixing it comes before 7.5, and we re-test.
