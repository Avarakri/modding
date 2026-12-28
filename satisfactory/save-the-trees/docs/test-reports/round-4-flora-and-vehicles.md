# Live test 4 — round-4 report (build 7, 2026-12-28 21:1x)

**User verdict: "Test was completely successful. Everything worked as desired."**
Log verified by me: `_scratch/game-logs/FactoryGame_.log`, 22,060,594 B, session
`2026.12.28-07.59.49 -> 08.11.33` (11 min, 112,847 lines), banner
`Save the Trees loaded: 0 session setting(s) registered, 11 hook(s) installed` — 11 hooks confirms build 7 was
the build played. Analysis: `_scratch/stt-round4-analysis.txt`, `_scratch/probe81-out.txt`, `probe82-out.txt`.

## What the log proves, item by item

| Claim | Evidence |
|---|---|
| The collectible plants are now protected from **explosions** | 7 × `plant damage: actor=BP_BerryBush305_185 chain=BP_BerryBush_C <- BP_Edible_C <- BP_Pickup_C <- FGItemPickup … causer=BP_NobeliskExplosive_C_… protected=yes -> VETOED by explosion` |
| …and from the **tractor** | 236 × `plant destroy: actor=BP_BerryBush305_185 … protected=yes -> VETOED by vehicle`, plus 2 × `VETOED by explosion`. 245 vetoes in total on one bush, and it is still there. |
| The tractor really is a wheeled vehicle | `vehicle foliage step: vehicle=BP_Tractor_C_2147463842 chain=BP_Tractor_C <- BP_WheeledVehicle_C <- FGWheeledVehicle <- FGVehicle …` — and the new logging cap held it to **3** lines instead of round 3's 19,610 |
| Spore Flowers stay destructible | 6 × `… BP_SporeFlower_C <- FGSporeFlower … protected=NO -> allowed` (damage from a basic Nobelisk amount=50.0, from Explosive Rebar amount=21.0, and their destroys), then 2 × `plant end play: … reason=0` = `EEndPlayReason::Destroyed` (`EngineTypes.h:3382`). They died, as required. |
| Special Nobelisks stay vanilla | `radial damage … causer=BP_NobeliskCluster_C_… covered=no`, 4 × `BP_NobeliskClusterProjectile_C_… covered=no`, `BP_NobeliskNuke_C_… covered=no` — while `BP_NobeliskExplosive_C_… covered=yes` ×8 and `BP_Rebar_Explosive_C_… covered=yes` ×17 |
| The foliage half still works | 59 × `sink RemoveFoliageInstances … -> VETOED`, 30 radial damage events all classified; no crash, no error, no Fatal, no assertion (`problem lines: 0`) |
| Nothing died that should have been saved | Of every protected-plant teardown in the session, **698 were `reason=3` = `RemovedFromWorld`** (level streaming as the player drove around — not destruction), and only 3 were `reason=0` = `Destroyed`: two Spore Flowers (correct) and one `BP_BerryBush1260_59` whose destroy was `allowed` because no covered cause was in flight — consistent with the player harvesting it, which is required to keep working |
| The settings path is live | 23 × `setting SaveTheTrees.PreserveFloraFromExplosions resolved for this cause`, and 2 × `session setting asset not present … (using the default)` — the documented default (on) is what ran |

## Two notes worth keeping

- The `plant end play` diagnostic earned its keep: it is what distinguishes "the mod failed to protect this"
  (`reason=0 Destroyed`) from ordinary streaming (`reason=3 RemovedFromWorld`). Without it, round 4's 701 teardown
  lines would have been unreadable, and round 3's silence about how the bushes died is what cost two build cycles.
- The survey also recorded the save's foliage again (16 types): `SM_BerryFlower_01` ×2879, `SM_BallFlower_01`
  ×2284, `SM_Cliff_Ivy_02` ×310, `SM_Cave_Ivy_01`, `SM_CaveLantern_02`, `SM_Rubble_Small_01` — all with **no
  identifiers at all**, and all protected anyway. That is the final confirmation that a tag-based species rule
  could never have worked, and that the cause-based rule (D3) is the one that does.

## Still open after this round

1. **Settings UI (task 6.1).** The two booleans are read per occurrence and default on, but the
   `USMLSessionSetting` assets do not exist yet, so there is nothing to toggle in the in-game menu — hence
   `session setting asset not present`, and tasks 6.2/6.5 cannot be tested.
2. Tasks not yet exercised in game: 5.2 (vehicle handling unchanged), 5.3 (other vehicle types / train),
   6.3/6.4 (multiplayer and dedicated server), 3.2 (non-gameplay checks), 7.1 fresh+existing save check,
   7.2 README, 7.3 end-to-end spec walk.
3. The mod still logs by default. `SaveTheTreesQuiet` on the command line silences it; making quiet the default
   before release is a decision for the release step, not a defect.
