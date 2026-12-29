# Save the Trees — every player-visible string, verbatim

Inventory of all text the mod puts in front of the player, transcribed exactly as it stands in the repo (not improved). Line numbers are in the repo copies, paths relative to `satisfactory/save-the-trees/`, taken at 19:45 on 2026-12-29, after the Fluid Truck was given its own switch - they drift by a few lines whenever the file above them changes (the settings table moved by 11 lines when that row was added), so treat them as a hint and jump by searching for the name in them (`AllSettings`, `RegisterSessionSettings`, `mDisplayName`). Rewriting the wording is the owner's job; this file only says what is there and where.

## 1. Mod page (mod-manager listing)

**Mod display name** — `mod/SaveTheTrees.uplugin:7`, field `FriendlyName`:
```
Save the Trees
```
**Description** — the mod page body text — `mod/SaveTheTrees.uplugin:7`:
```
Provides configuration options to prevent explosions and vehicles from destroying decorative objects such as plants, rocks, or trees. Spore Flowers, Gas Pillars, and progression-blocking rocks remain destructible.
```
Rewritten by the owner on 2026-12-29. It names the rocks deliberately: the game files boulders, pebble clusters, rubble and stalactites as foliage types, so they are protected, and the earlier wording said only "world flora", which under-described what the mod does. It opens with "Provides configuration options" because that is what the mod is - fourteen switches, all on by default. The old text's "keep their vanilla behaviour" is gone, jargon aside.

**Where the longer explanation goes:** not here. The releasing guide has this field appearing "when someone looks at your mod in the in-game loaded mods list and configs screen", and the category classes have no description field, so in game there is one line and nothing else. README-style instructions belong on the mod's ficsit.app page (written on the site, not in the package) and in this repository's `README.md`, which `DocsURL` points at.
**DocsURL** (`:12`) and **SupportURL** (`:14`) point at this folder and the issue tracker in `github.com/Avarakri/modding`; `CreatedBy` is `Avarakri` (`:10`), `CreatedByURL` (`:11`) the author's GitHub profile. `MarketplaceURL` (`:13`) is empty — the mod is not sold. These are the mod page's and mod manager's own text, filled in on 2026-12-29 when the repository became public; nothing in the mod reads them, and they are not translated.

## 2. Settings screen — headers

The settings page is the same at save creation and from the pause menu. All three headers are set in the category-class constructors in `mod/Source/SaveTheTrees/Public/SaveTheTreesSettingsCategories.h`.

**Top-level header** the whole block sits under — the "Save the Trees" seen as a section header in game — `SaveTheTreesSettingsCategories.h:18`:
```
Save the Trees
```
**Sub-section header, explosive switches** — `SaveTheTreesSettingsCategories.h:26`:
```
Explosions
```
**Sub-section header, vehicle switches** — `SaveTheTreesSettingsCategories.h:34`:
```
Vehicles
```

## 3. The thirteen switches — label and description

One table drives all of them: `USaveTheTreesGameInstanceModule::AllSettings()`, `mod/Source/SaveTheTrees/Private/SaveTheTreesGameInstanceModule.cpp:1044` onward, thirteen rows. A row is `{ Id, DisplayName(label), ToolTip(description), default }`; the menu lists the master first, then that group's switches in table order. In each block below, line 1 is the option label, line 2 the description shown with it.

### Explosions section

**1 · `SaveTheTrees.PreserveFloraFromExplosions`** — master; defined `:1042-1046`.
```
Preserve flora from explosions
Plants are left standing when these explosions go off nearby. Turn this off to get unmodded behaviour back for every explosive at once.
```
**2 · `SaveTheTrees.Explosion.BasicNobelisk`** — `:1047-1050`.
```
Basic Nobelisk
Nobelisks thrown from the Nobelisk Detonator.
```
**3 · `SaveTheTrees.Explosion.ExplosiveRebar`** — `:1051-1054`.
```
Explosive Rebar
Rebar fired from the Rebar Gun.
```
**4 · `SaveTheTrees.Explosion.Cluster`** — `:1055-1058`.
```
Cluster Nobelisk
The Cluster Nobelisk and the bomblets it scatters.
```
**5 · `SaveTheTrees.Explosion.Gas`** — `:1059-1062`.
```
Gas Nobelisk
The Gas Nobelisk and the poison cloud it leaves behind.
```
**6 · `SaveTheTrees.Explosion.Nuke`** — `:1063-1066`.
```
Nuclear Nobelisk
The Nuclear Nobelisk, and its fallout.
```
**7 · `SaveTheTrees.Explosion.Shockwave`** — `:1067-1070`.
```
Shockwave Nobelisk
The Shockwave Nobelisk.
```

### Vehicles section

**8 · `SaveTheTrees.PreserveFloraFromVehicles`** — master; `:1071-1075`.
```
Preserve flora from vehicles
Driving into plants leaves them standing. Only wheeled vehicles clear plants in this game - trains and drones do not.
```
**9 · `SaveTheTrees.Vehicle.Tractor`** — label at `:1076-1077`; its description is not in the table (`ToolTip` is `TEXT("")`) but generated from the label, see §6. What the player reads:
```
Tractor
Whether Tractor may clear plants while this mod is installed.
```
**10 · `SaveTheTrees.Vehicle.Explorer`** — label `:1078-1079`; same generated form.
```
Explorer
Whether Explorer may clear plants while this mod is installed.
```
**11 · `SaveTheTrees.Vehicle.Truck`** — label `:1091-1092`; generated form. Its stored description used to read `Fuel and fluid trucks.` and became `TEXT("")` when the Fluid Truck got its own switch on 2026-12-29 - the sentence below is what a player sees now.
```
Truck
Whether Truck may clear plants while this mod is installed.
```
**12 · `SaveTheTrees.Vehicle.FluidTruck`** — label `:1093-1094`; same generated form. The fourteenth switch, split off `Vehicle.Truck`: the shipped content carries `BP_FluidTruck` as its own class alongside `BP_Truck`, the build menu offers them as two vehicles, and round 13 caught a Fluid Truck's decisions being counted against the Truck key.
```
Fluid Truck
Whether Fluid Truck may clear plants while this mod is installed.
```
**13 · `SaveTheTrees.Vehicle.Golfcart`** — label `:1095-1096`; same generated form.
```
Golf Cart
Whether Golf Cart may clear plants while this mod is installed.
```
**14 · `SaveTheTrees.Vehicle.Cyberwagon`** — label `:1097-1098`; same generated form.
```
Cyber Wagon
Whether Cyber Wagon may clear plants while this mod is installed.
```

## 4. Log line (game log, category `SaveTheTrees`)

Written when the mod loads — `SaveTheTreesGameInstanceModule.cpp:1019-1023`. It spells the mod name, but is separate text: a display-name rename will not change it.
```
[STT] Save the Trees loaded: %d session setting(s) registered, %d hook(s) %s, decision trace %s%s
```
The `%s` slots are literals on those same lines: `installed` / `already installed earlier, not again`, `ON` / `off`, and `  (add SaveTheTreesTrace for the per-cause lines)`. The other `[STT]` lines — save/restore carrier (`SaveTheTreesSettingsCarrier.cpp:50,61,96,106,116,140,147`) and the decision trace behind the `SaveTheTreesTrace` flag — are diagnostics, not settings copy, and are not inventoried here.

## 5. Expected strings that do NOT exist

- **No description for the mod as a whole on the settings screen — and the game offers nowhere to put one.** `UFGUserSettingCategory` derives from `UFGCategory` (`Source/FactoryGame/Public/FGCategory.h`), whose only content fields are `mDisplayName`, `mMenuPriority` and `mCategoryIcon`. There is no description field on a category or a sub-category, so the gap the player noticed is a limit of the game's settings UI, not a string we left out. The nearest things that do exist: the uplugin description (§1), shown by the mod manager rather than in the menu, and `mCategoryIcon`, an icon on the category.
- **No description lines under any of the three headers.**
- **No stored description for any of the six vehicle switches** — Tractor, Explorer, Truck, Fluid Truck, Golf Cart and Cyber Wagon all carry `ToolTip` `TEXT("")` (`:1088, :1090, :1092, :1094, :1096, :1098`); the sentence a player reads is assembled at runtime from the label (see §6). So each of those descriptions changes on its own when a label is renamed - a convenience or a trap, depending on the day.
- **No DocsURL / SupportURL values** — the fields exist, empty.
- **No other UI text at all** — no buttons, warnings, reset/help copy or header tooltips. Items 1–3 are the complete set.

## 6. How to change this

- **Option labels / descriptions:** edit the rows of `AllSettings()` in `mod/Source/SaveTheTrees/Private/SaveTheTreesGameInstanceModule.cpp` — 2nd quoted field is the label, 3rd the description. Leave the first field (the Id) alone: it is the key stored in save files. Two descriptions are written as adjacent C string literals that concatenate at compile time (`:1044-1045`, `:1073-1074`); if you re-wrap, keep the space where the sentences join (`"unmodded "` + `"behaviour…"`, `"trains "` + `"and drones…"`).
- **Section headers:** `mod/Source/SaveTheTrees/Public/SaveTheTreesSettingsCategories.h:18/26/34`, inside `INVTEXT("…")`.
- **Mod page:** `mod/SaveTheTrees.uplugin:7-8`, plus `:12/:14` to add links — plain JSON, keep quotes and commas.
- **How the strings get built:** `RegisterSessionSettings()` (`SaveTheTreesGameInstanceModule.cpp:915`, run at INITIALIZATION) copies the table: `DisplayName = FText::FromString(Row.DisplayName)` at `:939`; at `:941-943` the description is the row's text when non-empty, otherwise `FString::Printf(TEXT("Whether %s may clear plants while this mod is installed."), Row.DisplayName)` — a Printf over the option's own display name. Renaming any of the six vehicle switches therefore rewrites its description automatically, unless a real ToolTip is written into that row first. Settings are registered at load, so text changes need a game restart to show.
- **FText/INVTEXT:** the UI receives everything as `FText` — headers via the `INVTEXT()` macro, labels/descriptions via `FText::FromString` of plain literals. The mod ships no translation resources (no `.po`/`.locres`), so each source literal is the one and only copy: edit the literal, rebuild, done — there is no separate translation table to update.
- **Rebuild and install** (from `satisfactory\save-the-trees`; compilation happens in the SML checkout, so mirror the source there first — README, "Building it"):
```
robocopy /E mod C:\Source\SatisfactoryModLoader\Mods\SaveTheTrees
.\scripts\package.ps1        # Shipping build + pak — the build the game loads
.\scripts\install.ps1        # unpacks into the game's FactoryGame\Mods
```
`.\scripts\build.ps1` only builds the editor target and installs nothing. Do not run `scripts\sync-from-sml.ps1` after editing here — it copies SML → repo and would overwrite the edits.
