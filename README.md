# Warcraft II: Tides of Darkness — Android/Native Port

## Native startup diagnostics

The Android diagnostic export includes messages from the C++ entry point, SDL initialization, window and renderer creation, and the game loop exit event. This distinguishes graphics initialization failures from an early SDL quit event.

## Android crash diagnostics

The launcher records Java crashes, SDL activity/library-loading milestones, device and Android-version details, and previous-process exit information supplied by Android. On Android 12 and newer, the system may also provide a native-crash tombstone trace. The log is kept in the app's media directory as:

`Internal storage/Android/media/org.warcraft2.prototype/warcraft2_diagnostics.txt`

After an interrupted game session, or when the SDL native entrypoint exits almost immediately, the launcher stays on its setup screen instead of immediately relaunching the game. Tap **EXPORT DIAGNOSTIC LOG**, choose a location such as Downloads, then attach `warcraft2_diagnostics.txt` to a message. No broad storage permission is requested.

## Android first launch: select your game folder

On the first launch of this version, Warcraft II opens a **SELECT FOLDER** setup screen. Choose the folder that directly contains:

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

The Android system folder picker grants access to the folder you choose. The launcher copies converted `.w2sp` files into:

`Internal storage/Android/media/org.warcraft2.prototype/Warcraft2/`

The app remembers that setup after a successful import, so the picker is not shown again while the graphics remain available. No broad storage permission is requested. If the selected folder is invalid or cannot be read, the setup screen remains open and explains what needs to be corrected.

Only converted W2SP graphics are copied. Original DOS `.WAR` and `.GRP` resources must first be converted with `tools/extract_dosbox_assets.py`.

An open-source, experimental native C++ port project focused on bringing RTS gameplay systems and a playable foundation to modern platforms, including Android-oriented controls and builds.

## Current implemented foundation
- Tile-based map and walkability checks.
- Unit selection and movement orders with grid pathfinding.
- Worker resource gathering (wood and gold) with economy integration.
- Distinct combat classes: melee Soldiers, long-range Archers, heavy Siege engines with bonus structure damage, and Scouts with extended reconnaissance vision.
- Typed Barracks production queues with class-specific costs, health, attack, range, technology-gated Siege production, an eight-entry queue cap, per-role training times, queue cancellation with a 50% resource refund, and visible progress queries; Town Halls continue to train Workers.
- Specialist squad participation in strategic staging, target selection, defensive response, and multi-axis structure assaults.
- Persistent attack orders: soldiers pursue assigned enemies, re-route when their position changes or movement is obstructed, and stop when the target is defeated.
- Basic idle soldier threat acquisition on both factions, with enemy soldiers automatically engaging nearby opposing units.
- Tactical commander AI with worker danger detection and evacuation, two-unit escort response, low-health soldier withdrawal, safe-base recovery, and threat-aware target valuation for Town Halls, Barracks, Tech Centers, Farms and Guard Towers.
- Multi-stage commander plans with reconnaissance, force muster, probing attacks, main assaults, exploitation, regrouping, strategic withdrawal, and re-planning after casualties or changing power balance.
- Terrain-weighted Dijkstra pathfinding: Grass, Dirt, Forest and Gold have different traversal costs; movement and combat approach selection prefer lower-cost reachable routes. Structure assaults choose separated flanking firing positions based on route cost, including ranged Siege/Archer standoff positions.
- Terrain-aware staging formations with separated destinations, a forward melee line, rear positioning for longer-range units, walkability/occupancy checks, and forest-cover scoring.
- Tactical opponent memory tracks repeated base raids and enemy-worker activity around gold/wood tiles; the commander shifts toward fortification and raises the priority of disrupting exposed enemy workers when supply pressure is detected.
- Supply disruption target selection prioritizes visible enemy workers under remembered resource pressure, while existing structure scoring continues to value Town Halls, Barracks, Tech Centers and Farms.
- Adaptive strategic RTS AI with worker allocation by gold/wood demand, autonomous scouting and persistent explored-map intelligence, enemy unit/building contact memory, base expansion, guard towers, perimeter walls, technology research, unit upgrades, threat-responsive defense, and coordinated assault waves with structure targeting.
- Faction ownership on buildings; construction workers and produced units inherit the owning building's team.
- Strategic AI regression tests for scouting intel, enemy contacts, tower combat, structure damage, technology upgrades, and faction economy isolation.
- Town Hall worker production queue (75 gold per worker).
- Barracks specialist queues: Soldier (100 gold / 50 wood), Archer (125 gold / 75 wood), Scout (90 gold / 35 wood), Siege (220 gold / 180 wood; requires a completed Tech Center).
- The mobile RTS HUD now has labeled command buttons, live resource/selection status, and a selected-building production panel with construction/training progress and row-level queue cancellation.
- Drag-box selection works with mouse and touch; four saved army groups (G1-G4) and line/column/wedge formation movement; group movement spreads units across distinct reachable tiles, group attack orders target enemy units, and two-finger gestures pan and zoom the battlefield.
- Context commands send selected Workers to gather from resource tiles while selected combat units move to the same area; attack-move mode lets a group advance and acquire nearby threats.
- Building placement costs, multi-worker construction speed, worker assignment cleanup, and destroyed-building tile release.
- Tile-based player Fog of War with hidden/explored/currently-visible states, scout/building vision radii, and rock-blocked visibility rays; hidden enemy units/buildings are not rendered.\n- AI doctrine priority corrected so tactical defense, recovery, fortification, preparation and assault choices are not overwritten by a fallback economy state.\n- Fog of War visibility regression tests cover reveal radius, explored memory, and rock occlusion.\n- Warcraft II DOS GRP unit/building sprites and winter terrain mini-tiles are converted to compact RGBA W2SP assets during APK packaging; SDL renders their frame offsets, nearest-neighbour pixels and unit animation frames.\n- Android native shared-library and Gradle APK build path, plus regression tests for WAR, GRP, palette transparency and W2SP conversion.\n- CMake build and automated unit tests.

## External Android textures (recommended)

The APK does not need to contain the game textures. On first launch, the engine creates and checks this user-accessible folder:

`Internal storage/Android/media/org.warcraft2.prototype/Warcraft2/`

Place the converted W2SP files in this structure:

```text
Warcraft2/
├── sprites/
│   ├── worker_human_00.w2sp
│   ├── worker_orc_00.w2sp
│   ├── soldier_human_00.w2sp
│   ├── soldier_orc_00.w2sp
│   └── ... other sprite groups and frames ...
└── tiles/
    ├── terrain_grass.w2sp
    ├── terrain_water.w2sp
    ├── terrain_forest.w2sp
    ├── terrain_dirt.w2sp
    ├── terrain_rock.w2sp
    └── terrain_gold.w2sp
```

Copy the contents of the converted `warcraft2` output folder (not the original WAR/GRP archive files) into this folder, then restart the app. The engine loads this public app-specific media directory first, keeps the previous private `files_wr2/warcraft2` location as a compatibility fallback, and finally checks APK-bundled `warcraft2` assets. If no W2SP textures are present, the RTS still starts with fallback visuals.

The Android media directory is created automatically. No broad storage permission is requested.

## Complete DOS asset conversion

The workflow scans every entry in MAINDAT.WAR and REZDAT.WAR and converts each decodable GRP group into W2SP frames. It exports every decoded 32x32 terrain mega-tile, extracts RIFF/WAVE sound effects and mission speech from SFXDAT.SUD and SNDDAT.WAR, and extracts Smacker video/audio from MAINDAT.WAR and MUDDAT.CUD. W2SP is an image format; audio is stored as standard WAV and cutscenes are transcoded to MP4. CI publishes a separate `warcraft2-complete-assets` artifact containing the ready-to-import `warcraft2/` folder and `asset_manifest.json`.

Local conversion (ffmpeg is needed for cutscene transcoding):

```bash
python3 tools/convert_all_assets.py DOSBOX_WAR2.ZIP build/warcraft2
```

Select the extracted `warcraft2/` folder in the Android setup screen. The importer copies all W2SP and WAV files and preserves the `sprites/`, `tiles/`, and `audio/` folders. The manifest records decoded groups, frame counts, audio metadata, video conversions, and GRP-like entries that could not be decoded.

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
- Strategic AI is an initial playable layer, not feature-complete: commander plans use deterministic heuristic scoring and phase timers; defense now raises guard-tower and melee production priorities under nearby combat pressure, while deeper opponent modeling and coordinated maneuvers against moving formations remain future work.  resource depletion is tile-based, and building choices/army composition are fixed heuristics rather than a technology-aware planner. Each faction now has an independent resource stockpile.
- Remaining AI work includes deeper multi-axis manoeuvres against mobile targets, squad-specific formations and target doctrine, advanced projectile impact effects (splash damage, elevation and destructible cover), more nuanced unit-vs-unit body blocking, and a full player-facing fog-of-war rendering layer. Current tactical recovery is a lightweight prototype rule, not a full medical/healing system.
- Selecting a friendly building opens a visual production panel showing construction progress, active training progress, role-colored queue entries, and tap-to-cancel queue controls with refunds.
- Physical projectile simulation for ranged units, Siege engines and Guard Towers, with visible in-flight shots, travel time, target validation, and terrain collision.
- Siege-engine explosive impact radius (2.25 tiles for mobile siege shells and 2.0 tiles for structure bombardment) with shared distance-falloff damage against enemy units and structures; allies are excluded. Structure targets receive their direct hit once, while nearby enemy buildings receive only the blast contribution. Blast impacts clear forests and grass into dirt within the radius, opening new tactical lanes; water and rock remain intact. Destroyed structures release their occupied map tiles.
- Line-of-fire checks prevent shots passing through forests, rock, water, walls and occupied building tiles; blocked lanes force units to reposition before firing. Siege shots have a slower, heavier travel profile.
- Swept projectile-vs-unit collision resolves impacts along each frame's movement segment, including units that move into a shot lane after launch; allied units physically intercept shots without taking friendly-fire damage.
- Siege bombardment now also checks moving-unit interception along the flight segment, so a unit can absorb a shell before it reaches the structure; terrain/building blockers still cancel obstructed shells.
- More robust pathfinding, terrain-aware formations, and multi-unit collision resolution.
- Remaining UI work includes accessibility scaling, visual selection feedback polish, and additional gesture customization; core touch selection, two-finger pan/zoom, labeled commands, and production queue controls are implemented.
- Scenario-specific AI personalities and further formation navigation refinements remain future work.
- Audio, assets, campaign/mission content and compatibility validation.
- Android packaging, performance profiling and device testing.

## Development
Changes are committed directly to `main`. Build/test status should be checked in GitHub Actions before considering a change verified.
