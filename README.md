# Warcraft II: Tides of Darkness — Android/Native Port

An open-source, experimental native C++ port project focused on bringing RTS gameplay systems and a playable foundation to modern platforms, including Android-oriented controls and builds.

## Current implemented foundation
- Tile-based map and walkability checks.
- Unit selection and movement orders with grid pathfinding.
- Worker resource gathering (wood and gold) with economy integration.
- Basic combat units, health, attack damage, and attack range.
- Persistent attack orders: soldiers pursue assigned enemies, re-route when their position changes or movement is obstructed, and stop when the target is defeated.
- Basic idle soldier threat acquisition on both factions, with enemy soldiers automatically engaging nearby opposing units.
- Tactical commander AI with worker danger detection and evacuation, two-unit escort response, low-health soldier withdrawal, safe-base recovery, and threat-aware target valuation for Town Halls, Barracks, Tech Centers, Farms and Guard Towers.
- Multi-stage commander plans with reconnaissance, force muster, probing attacks, main assaults, exploitation, regrouping, strategic withdrawal, and re-planning after casualties or changing power balance.
- Terrain-aware staging formations with separated destinations, a forward melee line, rear positioning for longer-range units, walkability/occupancy checks, and forest-cover scoring. Structure assaults distribute attackers across distinct cardinal approach lanes to create a basic multi-direction surround.
- Tactical opponent memory tracks repeated base raids and enemy-worker activity around gold/wood tiles; the commander shifts toward fortification and raises the priority of disrupting exposed enemy workers when supply pressure is detected.
- Supply disruption target selection prioritizes visible enemy workers under remembered resource pressure, while existing structure scoring continues to value Town Halls, Barracks, Tech Centers and Farms.
- Adaptive strategic RTS AI with worker allocation by gold/wood demand, autonomous scouting and persistent explored-map intelligence, enemy unit/building contact memory, base expansion, guard towers, perimeter walls, technology research, unit upgrades, threat-responsive defense, and coordinated assault waves with structure targeting.
- Faction ownership on buildings; construction workers and produced units inherit the owning building's team.
- Strategic AI regression tests for scouting intel, enemy contacts, tower combat, structure damage, technology upgrades, and faction economy isolation.
- Town Hall worker production queue (75 gold per worker).
- Barracks soldier production queue (100 gold / 50 wood per soldier).
- Building placement costs, construction progress, and worker assignment.
- CMake build and automated unit tests.

## Build (desktop CI)
```bash
cmake -S . -B build -G Ninja
cmake --build build --parallel
```

## Tests
```bash
ctest --test-dir build --output-on-failure
```
CI configures, builds, and runs project tests. The repository remains an evolving port/prototype; it is not yet a complete recreation of Warcraft II.

## Current limitations / roadmap
- Strategic AI is an initial playable layer, not feature-complete: commander plans use deterministic heuristic scoring and phase timers; full terrain-cost path planning, multi-axis squad manoeuvres, and deeper opponent behavior modelling remain future work.  resource depletion is tile-based, and building choices/army composition are fixed heuristics rather than a technology-aware planner. Each faction now has an independent resource stockpile.
- Remaining AI work includes terrain-cost tactical pathfinding, distinct archer/siege/scout production classes (the current simulation still models only Worker and Soldier roles, using attack range to separate front/rear positioning), deeper multi-axis manoeuvres against mobile targets, and a full player-facing fog-of-war rendering layer. Current tactical recovery is a lightweight prototype rule, not a full medical/healing system.
- Building production queues are basic and do not yet provide queue UI, cancellation, or multiple unit types per structure.
- More complete combat rules, ranged attack behavior, damage timing, and animation integration.
- More robust pathfinding, terrain-aware formations, and multi-unit collision resolution.
- RTS command UI and touch gesture refinement.
- More advanced technology trees, distinct unit classes, siege logic, and scenario-specific AI personalities.
- Audio, assets, campaign/mission content and compatibility validation.
- Android packaging, performance profiling and device testing.

## Development
Changes are committed directly to `main`. Build/test status should be checked in GitHub Actions before considering a change verified.
