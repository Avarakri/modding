# Spec Delta: flora-preservation

## Purpose

Keeps the world's plants standing when an explosion the player aimed somewhere else goes off, while
leaving the intended targets of those explosions — poison-producing plants and boulders — fully
destructible.

## ADDED Requirements

### Requirement: Protected explosions do not remove plants
Plain Nobelisk explosions and Explosive Rebar explosions SHALL NOT damage or destroy any plant the
game treats as flora (trees, bushes, flowers, mushroom and coral plants, vine ladders, and
collectible plants), and no record of such a plant having been removed may be written to the save.

#### Scenario: Clearing a boulder leaves the surrounding forest standing
- **WHEN** the pioneer sets a plain Nobelisk off beside a cracked boulder that is surrounded by trees,
  bushes and flowers
- **THEN** the cracked boulder is removed exactly as in the unmodded game
- **AND** every tree, bush and flower in the blast radius is still there, undamaged

#### Scenario: Clearing a spore-flower patch leaves the undergrowth standing
- **WHEN** the pioneer detonates a plain Nobelisk in the middle of a patch of Spore Flowers that sits
  inside a stand of mushroom trees and bushes
- **THEN** the Spore Flowers are removed
- **AND** the mushroom trees and bushes around them are unaffected

#### Scenario: Explosive Rebar is covered too
- **WHEN** the pioneer shoots Explosive Rebar at a target surrounded by flora
- **THEN** the target is affected as in the unmodded game
- **AND** the surrounding flora is not damaged or removed

### Requirement: Poison-producing plants stay destructible
Spore Flowers and Gas Pillars SHALL remain destructible by the protected explosion sources, and
destroying one of them SHALL still stop the poison gas it was producing.

#### Scenario: Gas pillar cleared as intended
- **WHEN** the pioneer detonates a plain Nobelisk next to a Gas Pillar
- **THEN** the Gas Pillar is destroyed as in the unmodded game
- **AND** its poison gas stops being produced

#### Scenario: Nobelisk chain reaction still works
- **WHEN** an explosion damages a cluster of unexploded Nobelisks lying on the ground
- **THEN** those Nobelisks detonate as they do in the unmodded game

### Requirement: Protected plants remain harvestable
Protection SHALL apply only to the covered explosion sources: the pioneer MUST still be able to remove
protected plants by picking them or cutting them, exactly as in the unmodded game.

#### Scenario: Hand-picking a collectible plant
- **WHEN** the pioneer picks a berry, nut or mushroom plant that the mod protects
- **THEN** the plant is harvested and its item is collected as in the unmodded game

#### Scenario: Clearing land with the chainsaw
- **WHEN** the pioneer clears a construction site with the chainsaw
- **THEN** the plants cut in that area are removed as in the unmodded game

### Requirement: Everything else in the world is unchanged
Interactions that are not plant removal by a covered source SHALL behave as in the unmodded game,
including creatures, buildings, resource nodes, cracked boulders and other equipment. Which explosion sources
are covered is set by the settings spec, not here.

#### Scenario: A Nobelisk variant with no switch keeps its vanilla effect
- **WHEN** the pioneer detonates a Pulse or Snowball Nobelisk next to flora
- **THEN** that flora behaves as it does in the unmodded game, because the mod has no switch for that variant
  and so does not treat it as a covered source

#### Scenario: A Nobelisk variant that has a switch is covered while it is on
- **WHEN** the pioneer detonates a Cluster, Gas, Nuclear or Shockwave Nobelisk while that variant's switch is on
- **THEN** the surrounding flora is left standing, like any other covered source

(Corrected 2026-12-29, on the coverage check: this requirement used to name all the special variants as
behaving unmodded, which stopped being true when the defaults were changed to protect every cause the mod can
protect - design D10 as revised, round 7.)

#### Scenario: Creatures are unaffected
- **WHEN** a protected explosion goes off near a creature
- **THEN** the creature is affected exactly as in the unmodded game

### Requirement: Plants already gone stay gone
The mod SHALL only prevent plant removal from the moment it is in effect; plants removed earlier MUST
NOT be restored, and no part of the world MUST be altered by installing or enabling the mod.

#### Scenario: A clearing made before the mod was installed
- **WHEN** the pioneer loads a save in which an area was cleared before the mod was installed
- **THEN** that area is still cleared, with no plants added and none removed
