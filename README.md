# Warcraft II: Tides of Darkness — Android/Native Port

An open-source, experimental native C++ port project focused on bringing RTS gameplay systems and a playable foundation to modern platforms, including Android-oriented controls and builds.

## Current implemented foundation
- Tile-based map and walkability checks.
- Unit selection and movement orders with grid pathfinding.
- Worker resource gathering (wood and gold) with economy integration.
- Basic combat units, health, attack damage, and attack range.
- Persistent attack orders: soldiers pursue assigned enemies, re-route when their position changes or movement is obstructed, and stop when the target is defeated.
- Basic idle soldier threat acquisition on both factions, with enemy soldiers automatically engaging nearby opposing units.
- Deterministic strategic AI scheduler with a computer-controlled worker, autonomous resource gathering, Town Hall bootstrap, worker recruitment, farm/barracks construction, soldier production, base defense, and attack-wave orders.
- Faction ownership on buildings; construction workers and produced units inherit the owning building's team.
- Strategic AI regression test included in CTest.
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
- Strategic AI is an initial playable layer, not feature-complete: both factions currently draw from the same economy stock, resource depletion is tile-based, and building choices/army composition are fixed heuristics rather than a technology-aware planner.
- Defensive structures, scouting, fog-of-war intelligence, threat scoring, multi-worker task allocation, independent faction economies, and adaptive difficulty remain future work.
- Building production queues are basic and do not yet provide queue UI, cancellation, or multiple unit types per structure.
- More complete combat rules, ranged attack behavior, damage timing, and animation integration.
- More robust pathfinding and formation movement.
- RTS command UI and touch gesture refinement.
- Independent faction economies, richer strategic planning, scouting, technology progression, and tactical formations.
- Audio, assets, campaign/mission content and compatibility validation.
- Android packaging, performance profiling and device testing.

## Development
Changes are committed directly to `main`. Build/test status should be checked in GitHub Actions before considering a change verified.
