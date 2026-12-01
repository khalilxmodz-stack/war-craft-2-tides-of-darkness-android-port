# Warcraft II Android port

The Android app uses SDL 3.2.10's Android Java activity and builds the C++ engine as
`libmain.so`. The native renderer reads the extracted W2SP sprite and terrain assets
through SDL file I/O from the APK assets directory.

## Build a debug APK

Install JDK 17, Android SDK platform 35, Android NDK 27.2.12479018, and CMake 3.22.1.
From the repository root run:

```sh
python3 tools/extract_dosbox_assets.py DOSBOX_WAR2.ZIP android/app/src/main/assets/warcraft2
gradle --no-daemon -p android assembleDebug
```

The APK is written to `android/app/build/outputs/apk/debug/app-debug.apk`.
The GitHub Actions workflow performs the extraction and APK build automatically.

The converter reads Warcraft II `MAINDAT.WAR` palette, GRP animation and terrain
mini-tile entries, then writes compact RGBA W2SP frames. The APK bundles only the
converted graphics, not the DOSBox executable, setup utilities, or sound archive.
