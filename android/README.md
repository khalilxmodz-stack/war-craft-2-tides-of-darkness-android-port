# Warcraft II Android port

The Android app uses SDL 3.2.10's Android Java activity and builds the C++ engine as
`libmain.so`. The native renderer reads the extracted W2SP sprite and terrain assets
through SDL file I/O from the APK assets directory.

## Build a debug APK

Install JDK 17, Android SDK platform 35, Android NDK 27.2.12479018, and CMake 3.22.1.
From the repository root run:

```sh
gradle --no-daemon -p android :app:assembleDebug
```

The APK is written to `android/app/build/outputs/apk/debug/app-debug.apk`.
The GitHub Actions workflow builds and uploads the debug APK without converting or bundling external game textures.

The converter reads Warcraft II `MAINDAT.WAR` palette, GRP animation and terrain
mini-tile entries, then writes compact RGBA W2SP frames. The APK bundles only the
converted graphics, not the DOSBox executable, setup utilities, or sound archive.


## Install external textures on a phone

1. Launch Warcraft II once so it creates its media folder.
2. Open internal storage in a file manager and navigate to
   `Android/media/org.warcraft2.prototype/Warcraft2`.
3. Copy the converted `.w2sp` files into `sprites` and `tiles` subfolders.
4. Restart the game. The engine checks this location before its legacy private folder.

The original DOS `.WAR` and `.GRP` resources cannot be loaded directly by the renderer;
they must first be converted to the W2SP format expected by `SpriteAssets`.
