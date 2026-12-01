Warcraft II: Tides of Darkness — engine prototype
================================================
Independent C++20/SDL3 engine experiment. No proprietary game content is included.

Implemented prototype systems
- SDL3 game loop and tile-based terrain map.
- 64x48 map with grass, water, forest, dirt and rock.
- Camera navigation and zoom.
- Unit entity data and visible placeholder unit rendering.
- Unit selection and move-order input.
- BFS grid pathfinding around blocked terrain and other units.
- Terrain walkability and basic occupancy checks.
- Unit health fields for future combat.
- Automated map/unit tests through CTest.

Controls
- WASD / Arrow keys: move camera.
- + or =: zoom in; -: zoom out.
- Left click unit: select.
- Left click empty walkable tile: order movement.
- Escape: quit.

Build and test (desktop)
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure

Not yet Android packaged or a complete Warcraft II implementation. Next milestones: combat, resource gathering, buildings, sprite/assets pipeline, touch controls and Android packaging. Use game assets from a legally obtained copy; this repository does not redistribute copyrighted assets.