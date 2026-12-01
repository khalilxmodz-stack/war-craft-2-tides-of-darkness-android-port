Warcraft II: Tides of Darkness — Android Port (from scratch)
==========================================================
Goal: build a new C++ engine and Android port. This is not a fork of a ready-made game engine. SDL3 is used as a low-level library.

Milestone 0 — Engine foundation
- C++20 and CMake project structure.
- SDL3 window/renderer initialization and game loop.
- Deterministic placeholder tile map and rendering.
- Basic map bounds test and GitHub Actions workflow.

Planned milestones
1. Android NDK/Gradle packaging and touch input.
2. Game map formats and local asset loading.
3. Camera, sprites, animation and UI.
4. Units, selection, orders, resources and buildings.
5. LAN networking and simulation synchronization.
6. Compatibility, performance and APK releases.

Game data
The code does not extract or package commercial data. Use assets from a copy you own, in accordance with applicable terms. The DOSBox archive in this repository should be checked for redistribution rights before public distribution.

Desktop build (C++20, CMake 3.20+, SDL3):
cmake -S . -B build
cmake --build build

This initial prototype displays placeholder terrain only; it is not yet playable and does not load original game data.

Project and third-party licenses will be documented as they are established. SDL3 is an external dependency.
