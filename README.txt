Warcraft II: Tides of Darkness — new engine prototype
=================================================
This repository is an independent C++20 engine experiment intended to evolve toward an Android port. SDL3 is used as a low-level multimedia library.

Implemented
- C++20/CMake project and SDL3 loop.
- 64x48 deterministic terrain with grass, water, forest, dirt and rock tiles.
- Map bounds, tile mutation and walkability checks.
- Camera navigation with WASD or arrow keys.
- Zoom controls: +/= and -.
- Tile edge rendering and automated map tests via CTest.

Controls
- WASD / Arrow keys: move camera.
- + / =: zoom in.
- -: zoom out.
- Escape: quit.

Planned milestones
1. Android NDK/Gradle packaging and touch input.
2. Camera touch gestures, sprites and asset loading.
3. Units, selection, orders, resources and buildings.
4. Game data format support.
5. LAN networking and simulation synchronization.
6. Compatibility, performance and APK releases.

Game data
This project does not extract or package commercial game data. Use assets from a copy you own and comply with applicable terms. Check any archive in this repository for redistribution rights before public distribution.

Desktop build (C++20, CMake 3.20+):
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure

This is still a terrain-engine prototype, not a playable Warcraft II implementation or Android APK.
Third-party licenses will be documented; SDL3 is an external dependency.
