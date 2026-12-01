# Warcraft II: Tides of Darkness — Android/Native Port

An open-source, experimental native C++ port project focused on bringing RTS gameplay systems and a playable foundation to modern platforms, including Android-oriented controls and builds.

## Current implemented foundation
- Tile-based map and walkability checks.
- Unit selection and movement orders with grid pathfinding.
- Worker resource gathering (wood and gold) with economy integration.
- Basic combat units, health, attack damage, and attack range.
- Persistent attack orders: soldiers pursue assigned enemies, re-route when their position changes or movement is obstructed, and stop when the target is defeated.
- Basic idle soldier threat acquisition.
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
- More complete combat rules, ranged attack behavior, damage timing, and animation integration.
- More robust pathfinding and formation movement.
- RTS command UI and touch gesture refinement.
- AI economy, base-building, production, and scenario logic.
- Audio, assets, campaign/mission content and compatibility validation.
- Android packaging, performance profiling and device testing.

## Development
Changes are committed directly to `main`. Build/test status should be checked in GitHub Actions before considering a change verified.
