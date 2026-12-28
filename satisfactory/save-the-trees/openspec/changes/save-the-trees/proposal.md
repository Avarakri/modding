# Proposal: Save the Trees

## Why

In Satisfactory, removing a plant is permanent. The world's plant positions live in the game map
(they are not stored in each save); the save only stores **foliage removal markers**, and those are
created by the chainsaw, by hand-picking and by Nobelisk explosions — nothing regrows
([Chainsaw and Foliage, docs.ficsit.app](https://docs.ficsit.app/satisfactory-modding/latest/Development/Satisfactory/Chainsawable.html)).

The best tool for clearing the things you *do* want gone — cracked boulders, Spore Flowers
(the "poison flowers") and Gas Pillars (the "poison towers") — is the Nobelisk Detonator, whose
explosions "can be used to remove cracked boulders, Spore Flowers, Gas Pillars, Flora and Fauna"
([Nobelisk Detonator, satisfactory.wiki.gg](https://satisfactory.wiki.gg/wiki/Nobelisk_Detonator)).
A single blast therefore flattens every tree, bush and collectible plant in its radius, and driving a
tractor through a grove has the same effect, because vehicles carry a plant-destroying collider
([Plant Safe Vehicles](https://github.com/budak7273/PlantSafeVehicles)).

So the quickest way to clear one Spore Flower is also the fastest way to permanently destroy a
hectare of forest. Players who want a green base either stop using Nobelisks or install a second mod
to replant afterwards (for example Gardener Toolkit's `/regrow`). This mod removes the conflict:
the clearing tool stays useful, the collateral deforestation stops.

## What Changes

- A new Satisfactory mod, **Save the Trees** (working mod reference `SaveTheTrees`), that stops two
  named sources from removing flora:
  - **Priority 1 — explosions:** plain **Nobelisk** explosions and **Explosive Rebar** explosions no
    longer damage or destroy flora.
  - **Priority 2 — vehicles:** player-driven vehicles no longer destroy the flora they drive over.
- Everything else behaves exactly as in the base game:
  - **Spore Flowers and Gas Pillars stay destructible** by those same explosions and stop producing
    poison gas when destroyed — the intended use of the tool is untouched.
  - Cracked boulders, resource nodes, creatures, buildings, other equipment and Nobelisk chain
    reactions are unaffected; special Nobelisk variants (Pulse, Cluster, Nuke, Gas, Snowball) keep
    their vanilla behaviour.
- "Regular plants" means everything the game classifies as flora, collectible plants included
  (paleberry, beryl nut, bacon agaric, mycelia). Protecting them must not stop the pioneer from
  picking them by hand or cutting them with the chainsaw.
- Configuration is per game save, in the in-game **Mod Savegame Settings** menu (SML Session
  Settings): a switch per protected source group, replicated to every player, with the plant-saving
  decision taken by the host/server.
- Multiplayer behaviour is a first-class requirement: one consistent rule per save, enforced where the
  game has authority, working for single player, guest/host sessions and dedicated servers.
- **Out of scope** for this change (stated so they are not assumed):
  - Restoring, replanting or regrowing flora that was already removed before the mod was installed.
  - Changing chainsaw, hand-picking or construction clearances.
  - Changes to creatures, Nobelisk damage/radius, or any other equipment.
  - Publishing: no Satisfactory Mod Repository release, mod page, versioned release process, icon or
    download statistics. This is personal use first; packaging is limited to installing the mod
    locally for the user's own game and server.
  - Compatibility testing against other mods beyond noting the overlap described under Impact.

## Capabilities

### New Capabilities

- `flora-preservation`: which plants are protected from the covered explosion sources, what must stay
  destructible or harvestable, and what happens to plants already removed.
- `vehicle-flora-safety`: player-driven vehicles must not remove flora on their path, without changing
  how vehicles drive or collide.
- `flora-protection-settings`: per-save configuration of the protection, and how that configuration
  presents and behaves in multiplayer (host, clients, dedicated server).

### Modified Capabilities

None — this project has no existing specs (`openspec/specs/` is empty).

## Impact

- **New mod project.** An Unreal Engine plugin built on the Satisfactory modding starter project and
  the Satisfactory Mod Loader. SMR data from 2026-12-20 shows current mod releases declaring
  `sml_version: ^3.12.1` against game build `>=588266 <588267`; the exact SML and game versions are
  pinned when the project is created.
- **Game internals it depends on** (design covers the how): the game's foliage-removal path, the
  plant-destroying collider on `AFGWheeledVehicle` — publicly reachable through
  `Config/AccessTransformers.ini`, as used by Plant Safe Vehicles — SML Session Settings, and the
  mod's Game World/Game Instance Module entry points.
- **Save data.** No new save structures and no migration: the mod prevents removal markers from being
  created. Session Settings values travel with the save (they are stored in the map travel URL).
  Uninstalling the mod leaves the world as the save describes it.
- **Multiplayer.** Enforcement has to run where the game has authority, and the mod must be present on
  the server for the rule to hold: build targets Windows, WindowsServer and LinuxServer.
- **Overlap with existing mods.** A census of all 1911 SMR mods on 2026-12-28 found **no mod named
  "Save the Trees"** and none combining these two protections. `PlantSafeVehicles` already covers the
  vehicle half alone (3.6k downloads); running it together with this mod is redundant rather than
  conflicting. `GardenerTools` (19.9k downloads) and `FloraRegrowthEnhanced` restore flora after the
  fact and are complementary.
- **Main risk.** The exact point at which an explosion removes a plant has to be identified inside the
  project (an early spike, not a documented API). If the plain Nobelisk and Explosive Rebar cannot be
  told apart from the special Nobelisk variants, the scope decision above must be brought back to the
  user instead of being quietly widened.
