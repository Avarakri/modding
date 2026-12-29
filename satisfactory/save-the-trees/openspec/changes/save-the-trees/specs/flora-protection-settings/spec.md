# Spec Delta: flora-protection-settings

## Purpose

Gives the player a per-save switch for the plant protection and makes sure that switch means the same
thing for everyone sharing the world.

## ADDED Requirements

### Requirement: Protection is configured per game save
The mod SHALL offer its options as save-scoped game settings, reachable both when a save is created
and from the in-game settings menu while playing, and each option SHALL state in plain language what
it controls.

#### Scenario: Choosing the options when starting a save
- **WHEN** the pioneer creates a new game save and opens the mod's settings section
- **THEN** the mod's options are listed under its own heading, grouped into protection from explosions
  and protection from vehicles, each option with a description of what it does

#### Scenario: Changing an option mid-session
- **WHEN** the pioneer opens the settings menu during a session and turns one protection switch off
- **THEN** the change takes effect in the current session without restarting the game

### Requirement: A master switch, and a switch per cause
The settings SHALL include one master switch for protection from explosions and one for protection from
vehicles, and beneath each a switch for every cause the mod covers.

#### Scenario: The causes the player can switch
- **WHEN** the pioneer opens the mod's settings
- **THEN** the explosion group lists the basic Nobelisk, Explosive Rebar, Cluster, Gas, Nuclear and
  Shockwave Nobelisks, and the vehicle group lists the Tractor, Explorer, Truck, Fluid Truck, Golf Cart and
  Cyber Wagon

### Requirement: A cause is protected only when both its switches are on
A cause SHALL be covered only when its own switch and the master switch above it are both on, and
turning a master off SHALL disable the causes beneath it without discarding their individual settings.

#### Scenario: One cause off, the rest protected
- **WHEN** the pioneer turns the Truck's switch off and leaves the rest as they are, then drives a
  Truck and a Tractor into separate bushes
- **THEN** the Truck clears the bushes and the Tractor does not

#### Scenario: The two trucks are switched separately
- **WHEN** the pioneer turns the Fluid Truck's switch off, leaves the Truck's on, and drives a Fluid Truck and a
  Truck into separate bushes
- **THEN** the Fluid Truck clears the bushes and the Truck does not

#### Scenario: Opting a special Nobelisk in
- **WHEN** the pioneer turns the Cluster Nobelisk's switch on and throws one next to a bush
- **THEN** the bush is left standing, although it was cleared before that switch was turned on

#### Scenario: Turning a master off and back on
- **WHEN** the pioneer turns the explosions master off, later turns it back on, and then throws a
  basic Nobelisk next to a bush
- **THEN** the bush is standing again, and the individual cause switches are as the pioneer left them

### Requirement: An unlisted cause keeps its master's answer
For a cause of the kind a master switch governs that the mod has no separate switch for, the master
switch SHALL decide, and the mod SHALL record in its log what kind of cause that was.

#### Scenario: That record is visible without turning anything on
- **WHEN** an unlisted cause is answered in a session started without `SaveTheTreesTrace`
- **THEN** the cause is still named once in the log, because it is the one decision line deliberately left outside
  the opt-in trace (task 7.5), bounded to the first sighting of each distinct cause and to twenty of them

#### Scenario: A cause the mod has not seen
- **WHEN** an explosion the mod does not name clears foliage and explosion protection is on
- **THEN** the plants are preserved anyway, and the log names the cause so a switch can be added for it

### Requirement: Every switch is on by default
A newly created save with untouched settings SHALL have every switch in the mod's list enabled, so the mod
protects every cause it can protect without the player configuring anything. Turning a switch off is how a
player asks for unmodded behaviour for that cause.

#### Scenario: First run with no configuration
- **WHEN** the pioneer starts a new save without opening the mod's settings at all
- **THEN** a plain Nobelisk, a Cluster Nobelisk and a tractor all fail to remove the flora they are near

#### Scenario: Getting the unmodded explosive back
- **WHEN** the pioneer turns the Cluster Nobelisk switch off in a save that had never been configured
- **THEN** a Cluster Nobelisk removes flora as the unmodded game does, while the other switches keep their effect

### Requirement: One rule for everyone in the session
The protection in effect SHALL be a single value for the whole session: every player in that session
sees the same outcome, any player may change it, and a change reaches all other players in that
session.

#### Scenario: A guest changes the setting
- **WHEN** a guest in a hosted or dedicated-server session turns vehicle protection off
- **THEN** the host and every other player see vehicles removing flora again from that point on

#### Scenario: Two players see the same world
- **WHEN** two players stand in the same area while a protected explosion goes off next to them
- **THEN** neither player sees plants destroyed that the other sees standing

### Requirement: Settings are stored with the save
Chosen option values SHALL be saved with the game save and reused when that save is loaded again.

#### Scenario: Reloading a configured save
- **WHEN** the pioneer saves a game in which vehicle protection was turned off, quits and reloads it
- **THEN** vehicle protection is still off in the reloaded session

### Requirement: The mod can be added to or removed from a save in progress
Installing or uninstalling the mod SHALL NOT make an existing save unusable, and neither action SHALL leave
the world in a half-protected state: while the mod is absent the game behaves as unmodded, and while it is
present the protection follows its documented defaults unless the save carries other values.

#### Scenario: A save is loaded without the mod
- **WHEN** the pioneer removes the mod and loads a save that was last played with it installed
- **THEN** the save loads and plays, the game behaves as unmodded, and nothing about the mod is reported as
  an error beyond what the game itself says about content it no longer has

#### Scenario: The mod is added to a save that never had it
- **WHEN** the pioneer installs the mod and loads a save created without it
- **THEN** the settings page shows the mod's options at their defaults, every cause the mod covers is
  protected from that moment, and the next save remembers those values

#### Scenario: The mod is removed and added back
- **WHEN** the pioneer plays a save with the mod, turns one switch off and saves, removes the mod and plays
  on, then installs it again and loads that save
- **THEN** the save still loads, and the settings come up at the values that save carries - the ones the
  player chose before removing the mod - because the save holds them; a save that carries no values of its
  own comes up at the documented defaults

(The THEN clause was corrected on 2026-12-29 after round 11: the scenario used to say the settings would come
up at the defaults "rather than values the player cannot see or reach", which is what happens only when the
save has no stored values. Measured, a save that kept its carrier through the removal gives the player's own
values back, which is the better outcome and the one the requirement's opening sentence already asks for.)

### Requirement: Turning a protection off restores the unmodded behaviour
With a protection switch turned off, the matching source SHALL behave exactly as it does in the
unmodded game, with no partial effect left behind.

#### Scenario: Explosion protection disabled
- **WHEN** explosion protection is off and the pioneer detonates a plain Nobelisk beside a tree
- **THEN** the tree is destroyed exactly as in the unmodded game
