# Spec Delta: vehicle-flora-safety

## Purpose

Lets the pioneer drive anywhere they like without mowing down the landscape, while keeping vehicles
themselves exactly as they handle today.

## ADDED Requirements

### Requirement: Vehicles do not remove the plants they drive over
A vehicle driven by a player SHALL NOT damage or destroy any plant the game treats as flora when it
drives over or through it, and no record of such a plant having been removed may be written to the save.

#### Scenario: Driving through a grove
- **WHEN** the pioneer drives a tractor straight through a stand of trees, bushes and ferns
- **THEN** the vehicle passes through without leaving a track of cleared ground behind it
- **AND** every plant along the route is still standing afterwards

#### Scenario: Collectible plants are covered too
- **WHEN** the pioneer reverses over a paleberry or nut bush
- **THEN** the bush is not destroyed and its collectible plant is not lost

#### Scenario: Repeated traffic over the same ground
- **WHEN** the pioneer drives the same route back and forth many times over unmodified ground
- **THEN** the flora on that route is unchanged after the last pass

### Requirement: Driving a vehicle is unchanged apart from plant removal
Suppressing plant removal SHALL NOT change how a vehicle drives, collides, or interacts with anything
other than plants.

#### Scenario: Handling over and around plants
- **WHEN** the pioneer drives at a steady speed across ground covered in protected flora
- **THEN** the vehicle's speed, steering and trajectory are the same as in the unmodded game

#### Scenario: Collisions with built objects still behave normally
- **WHEN** a moving vehicle runs into a foundation, wall or conveyor
- **THEN** the vehicle and the built object react exactly as in the unmodded game

### Requirement: All player-driven vehicles behave the same
Every vehicle the pioneer can drive SHALL follow the same rule, with no per-vehicle-type exception.

#### Scenario: A different vehicle type
- **WHEN** the pioneer drives any other vehicle they own over flora
- **THEN** that vehicle does not remove the flora either

### Requirement: Only player-driven vehicles are affected
The vehicle rule SHALL apply to vehicles a player is driving; anything else that moves through the
world, and any other way plants are removed, must behave as in the unmodded game.

#### Scenario: A train crossing vegetation
- **WHEN** a freight train or tram runs along a track that crosses vegetation
- **THEN** that vegetation is affected no differently than in the unmodded game
