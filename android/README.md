# Android port scaffold

This directory is an Android packaging scaffold, not yet a verified APK.

The engine remains SDL3/CMake based. To complete a runnable Android application, integrate SDL3's Android Java/activity and native bootstrap files from the SDL release, configure the Android SDK/NDK, and wire touch controls to the engine input layer. Do not bundle proprietary Warcraft II data; users must supply legally obtained game data themselves.

Planned touch controls: drag edge-pan, pinch zoom, tap-to-select, tap terrain-to-order, dedicated gather/build/train buttons.