# Warcraft II: Tides of Darkness — Android/Native Port

An open-source, experimental native C++ port project focused on bringing RTS gameplay systems and a playable foundation to modern platforms, including Android-oriented controls and builds.

## Android first launch: select your game folder

On the first launch, Warcraft II opens a **SELECT FOLDER** setup screen. Choose the folder that directly contains:

```text
Warcraft2/
├── sprites/
│   ├── worker_human_00.w2sp
│   └── ...
├── tiles/
│   ├── terrain_grass.w2sp
│   └── ...
└── asset_manifest.json
```

Android's system folder picker grants access only to the folder you choose. The launcher copies the converted `.w2sp` files into the game's app-specific media directory:

`Internal storage/Android/media/org.warcraft2.prototype/Warcraft2/`

The app then starts the native SDL game. The imported files stay in that location, so the folder picker is not shown again while the graphics remain available. No broad storage permission is requested. If the selected folder is invalid or cannot be read, the setup screen stays open and explains what needs to be corrected.

Only converted W2SP graphics are copied. The original DOS `.WAR` and `.GRP` resources cannot be loaded directly by the renderer; they must first be converted with `tools/extract_dosbox_assets.py`.

## Current implemented foundation

- Tile-based map and walkability checks.
- Unit selection and movement orders with grid pathfinding.
- Worker resource gathering (wood and gold) with economy integration.
- Distinct combat classes: melee Soldiers, long-range Archers, heavy Siege engines with bonus structure damage, and Scouts with extended reconnaissance vision.
- Typed Barracks production queues with class-specific costs, health, attack, range, technology-gated Siege production, an eight-entry queue cap, per-role training times, queue cancellation with a 50% resource refund, and visible progress queries; Town Halls continue to train Workers.
- Specialist squad participation in strategic staging, target selection, defensive response, and multi-axis structure assaults.
- Persistent attack orders and tactical commander AI.
- Terrain-weighted Dijkstra pathfinding and terrain-aware staging formations.
- Adaptive strategic RTS AI with scouting, base expansion, guard towers, perimeter walls, technology research, unit upgrades, and coordinated assault waves.
- Drag-box selection, four saved army groups (G1-G4), formation movement, and two-finger pan/zoom.
- Fog of War with hidden/explored/currently-visible states.
- Warcraft II DOS GRP unit/building sprites and winter terrain mini-tiles converted to compact RGBA W2SP assets.
- Android native shared-library and Gradle APK build path, plus regression tests for WAR, GRP, palette transparency and W2SP conversion.
- CMake build and automated unit tests.

## Build (desktop CI)

```bash
cmake -S . -B build -G Ninja
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Android build

Install JDK 17, Android SDK platform 35, Android NDK 27.2.12479018, and CMake 3.22.1. From the repository root run:

```sh
gradle --no-daemon -p android :app:assembleDebug
```

The APK is written to `android/app/build/outputs/apk/debug/app-debug.apk`. GitHub Actions builds and uploads the debug APK for ARMv7 and ARM64.

## Current limitations / roadmap

The repository remains an evolving port/prototype, not yet a complete recreation of Warcraft II. Campaign/mission content, audio, broader asset coverage, compatibility validation, and device testing remain future work.

## Development

Changes are committed directly to `main`. Build/test status should be checked in GitHub Actions before considering a change verified.
