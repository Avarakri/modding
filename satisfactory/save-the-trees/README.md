# Save the Trees

A Satisfactory mod that stops explosions and player-driven vehicles from destroying plants.

Source: <https://github.com/Avarakri/modding> - this folder is the whole project: the plugin source, the build
scripts, and the design record. Questions and bug reports go to
[issues](https://github.com/Avarakri/modding/issues). The mod page on [ficsit.app](https://ficsit.app) comes when
the release is uploaded; its link will be added here and in the `.uplugin`, whose `DocsURL` and `SupportURL`
already point at the repository.

What the game files as **foliage** stays where it is when a Nobelisk goes off nearby or you drive into it: trees,
bushes, ferns, flowers, ivy, the harvestable bushes — and the decorative rocks, because the game scatters those as
foliage too (`SM_Boulder_*`, `SM_PebbleCluster_*`, `SM_Rubble_*`, `SM_Cave_Stalactite_*` are all `_FoliageType`
assets, and one of them appears in our own log being declined: `type=SM_Boulder_02_FoliageType
identifiers=ExplosiveDestroyable`).

Objects the game files as breakable actors keep their normal behaviour, because they are not on the foliage path at
all: Spore Flowers, Gas Pillars, and the cracked, resource-bearing and progression-blocking rocks. That is the line
the mod draws — the game's foliage set versus its destructible actors — not plants versus stone.

Nothing is removed from the world that the game did not already intend to remove; the mod declines the
removal at the moment the game asks for it, which is why no plant is relocated, respawned or cloned.

## Which version this is

Built and tested against:

| | |
|---|---|
| Satisfactory | 1.2.5.3 (Steam), runtime changelist 588266 |
| SML | 3.12.1 (tag `v3.12.1`, commit `0170e5fe`) |
| Engine | the game's own custom Unreal Engine 5.6.1-CSS build, not the Epic launcher's |
| Compiler | Visual Studio 2022 (MSVC 14.43); Unreal Build Tool warns it is not the preferred version and builds anyway |

The `.uplugin` asks for SML `^3.12.1` and game version `>=520140`. The game version is SML 3.12.1's own requirement,
copied from its manifest rather than guessed at, so the mod asks for exactly the range of game builds its dependency
supports.

## Building it

SML compiles mods from inside its own project tree, so the mod has to sit in an SML checkout:

```
git clone https://github.com/satisfactorymodding/SatisfactoryModLoader
cd SatisfactoryModLoader && git checkout v3.12.1
# copy this folder's mod/ directory into <SML>\Mods\SaveTheTrees
robocopy /E mod <SML>\Mods\SaveTheTrees
```

Then, from this folder, with the paths adjusted to your machine if they differ:

```
.\scripts\build.ps1                              # editor target, for iterating
.\scripts\package.ps1                            # Shipping game target + pak, what the game loads
.\scripts\install.ps1                            # unpack the pak into the game's Mods folder
.\scripts\verify-dll.ps1                         # confirm the installed binary carries this build
```

`package.ps1` runs the Shipping link against the game's imported library, which is the build that catches a
hook signature the editor tolerates and the game cannot link — worth running before any test, not just for
release. On a machine with little free commit memory, copy `scripts\BuildConfiguration.xml` to
`<SML>\Saved\UnrealBuildTool\BuildConfiguration.xml`; it turns off Unreal Build Acceleration and caps parallel
actions, which is what lets the compile finish here.

Because SML compiles from its own tree, the copy that builds and the copy that is versioned here are different
files. `scripts\sync-from-sml.ps1` copies the source back from `<SML>\Mods\SaveTheTrees` into `mod\`, so the two
can be kept identical; run it after any change and before committing.

To play it, the game itself needs SML in `FactoryGame\Mods\SML` — the official release, not the source
checkout. `install.ps1` reports whether it is there.

## The settings

They are the game's own session settings, so they appear under a **"Save the Trees"** heading on the
session-settings page, offered both when a save is created and from the pause menu, and they take effect
immediately rather than needing a restart. A cause is protected only when its master switch **and** its own
switch are on.

**A changed setting belongs to the save, and a save survives the mod being added or removed.** Set one off, save, quit and reload: it is still off when the save loads,
and the mod acts on it. That is not how the game treats session settings normally — they ride the map travel URL and
a save only replays the values from when the session was created, which is why SML's own settings do not survive a
reload either — so the mod carries its own copy of the fourteen values in the save file and feeds them back on load.
The mod can be added to or removed from a save mid-game; see Status.

| Group | Switch | Default |
|---|---|---|
| Explosions | Preserve flora from explosions (master) | on |
| | Basic Nobelisk, Explosive Rebar | on |
| | Cluster, Gas, Nuclear, Shockwave Nobelisks | on (turn these off for unmodded behaviour) |
| Vehicles | Preserve flora from vehicles (master) | on |
| | Tractor, Explorer, Truck, Fluid Truck, Golf Cart, Cyber Wagon | on |

Trains and drones have no switch because they never clear plants: the foliage collision step exists only on
`AFGWheeledVehicle`, and the vehicle, rail-vehicle and drone classes contain no foliage code at all. A vehicle
type the mod has not seen falls back to the master switch, and says so in the log with its class name, so the
gap can be closed rather than silently left unprotected.

The settings are built in code from one table (`USaveTheTreesGameInstanceModule::AllSettings()`), which is also
the table the hooks consult — see design decision D11 for why that works without any content assets.

## How it works, briefly

Two causes are intercepted where the game itself acts on them:

- **Explosions** — `UFGRadialDamageType::ProcessDamage`. The game's own `mShouldRemoveFoliage` flag says
  whether that damage type kills plants; the mod opens a short window for the causes it should protect and
  declines the resulting `AFGFoliageRemovalSubsystem::RemoveFoliageInstance` / `…Instances` /
  `…InstanceHashes` calls inside it.
- **Vehicles** — the game's per-vehicle foliage collision step on `AFGWheeledVehicle`, which is where the
  tractor (a Blueprint of `BP_WheeledVehicle`) does this.

Harvestable plants are actors rather than foliage (`BP_BerryBush_C` → `BP_Edible_C` → `BP_Pickup_C`), so they
are handled through `AActor::TakeDamage` / `Destroy` instead. Protection is decided by **cause**, never by
species: most plants in the world carry no identifying tag at all, which is what an early species-list
approach got wrong.

The mod logs to the log category `SaveTheTrees` with the prefix `[STT]`. In a normal session that is a handful of
lines: which build loaded, what the save held and restored, and the first time it meets an explosion or vehicle it
has no rule for - which it still handles, using the master switch, and says so once. Add `SaveTheTreesTrace` to the game's command line
(a Steam launch option) to get the full decision trace - every plant the mod protected, and which setting decided it.
That is what the development rounds were run with, and it is what makes a bug report like "one particular plant still
breaks" answerable.

## Where the design and the reasoning live

`openspec/` is an [OpenSpec](https://github.com/Fission-AI/OpenSpec) project holding this change: `proposal.md`
(why), `design.md` (the decisions D1–D13, each with the evidence that forced it), `specs/` (the behaviour, as
requirements and scenarios) and `tasks.md` (the work, with dated results).

```
cd satisfactory\save-the-trees
openspec validate save-the-trees --strict
```

`docs/test-reports/` holds what has been checked in the running game, most recently
`round-4-flora-and-vehicles.md`. `docs/notes-2026-12-28.md` is an early SDK-research note kept for its
gotchas; the header of that file says which parts have since been superseded.

## Status

Working and verified across the live test rounds recorded in `docs/testing.md`: explosions and vehicles leave flora standing, spore flowers and
gas pillars still break, the chainsaw and hand-harvesting still work, progression rocks are unaffected, the settings
page renders the fourteen switches from code with no content assets, and changed settings come back with the save.
Every claim in `docs/testing.md` names the round and the log line that supports it.

**The mod can be added to or removed from a save in progress**, and both directions have been run. With the mod out,
a save that had it loads and plays: the game reports the mod's saved objects as a class it no longer has, skips them,
and finds no load errors. Reinstalled, the same save comes back exactly as it was left — the settings it carried are
restored and acted on. A save that never had the mod gets the documented defaults immediately, and its next save keeps
them.

Still pre-release: a multi-player and dedicated-server check is outstanding, the `[STT]` trace is still on by default,
and one detail of the in-game settings page has not been looked at since it was changed. What was checked by playing
rather than by a log line is listed as such in `docs/testing.md`, which also carries a row-by-row table of what each
spec promises against what has actually been observed, so the gaps are written down rather than assumed away.

## What publishing still needs

The scripts build one target today: the Windows Steam client, Shipping. A mod on ficsit.app is expected to be
compiled for three — Windows client (Steam and Epic variants), Windows Server and Linux Server — and the site
shows per-version dedicated-server support as a tick or a cross, so shipping one target reads as no server
support. Cross-compiling the C++ needs the Unreal Cross-Compile Toolchain v25 (clang-18.1.0), which the
modding docs name for this engine version. Design decision D13 records the requirements and the order of work;
tasks 7.4–7.8 track it. Also open before any public build: turning the `[STT]` trace off by default.

One dedicated-server quirk is worth knowing in advance: the server's own save-creation screen cannot set mod
savegame settings, so on a server a save has to be created client-side with the settings wanted and then
uploaded. These settings apply instantly mid-session, which is the part that does work on a running server.

## Licence

Copyright (c) 2026 Avarakri. GPL-3.0, the same licence as SML — the full text is `LICENSE` at the repository root. The mod links against SML, which is
GPL-3.0, and the other large C++ mod in the same position (FicsIt-Networks) is licensed the same way; the mod
repository itself stores no licence, so this is a choice about what others may do with the code rather than a
submission requirement. In short: use it, change it, redistribute it, but pass the same terms on and keep the
source available. The game and SML themselves are not covered by this licence.
