Warcraft II: Tides of Darkness — independent engine prototype
==========================================================
C++20/CMake experiment using SDL3. This is an engine prototype and does not include proprietary game content.

Implemented
- SDL3 game loop and tile map.
- 64x48 terrain map: grass, water, forest, dirt and rock.
- Camera controls and zoom.
- Basic unit entities, selection and click-to-move orders.
- Unit collision checks and terrain walkability checks.
- Automated map and unit tests via CTest.

Controls
- WASD / Arrow keys: move camera.
- + / =: zoom in.
- -: zoom out.
- Left click a unit: select it.
- Left click an open walkable tile: issue a move order to the selected unit.
- Escape: quit.

Next milestones: pathfinding, buildings/resources, sprites and asset loading, Android packaging/touch controls, networking and data compatibility.

Game data: This repository does not extract or distribute commercial game content. Use assets from a copy you own and comply with applicable terms.

Desktop build:
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure

Not yet an Android APK or complete Warcraft II implementation. SDL3 third-party license will be documented.