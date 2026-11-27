# v1.0.1 — Android startup + icon fix

Fixes the immediate crash reported with v1.0.0 and adds a proper app icon.

## What changed

- Java classes and Android resources are now compiled from source with
  `aapt2` + `javac` + `d8` instead of reusing the upstream prebuilt DEX/resource
  blob. This removes the Java/resource mismatch that could crash on launch.
- Added a real launcher icon (`res/mipmap-*/ic_launcher.png`) and app label
  "SM64 Port", visible in the launcher and app switcher.
- APK now contains only ARM64 native libraries and is 16 KB page-aligned
  (`zipalign -p 16384`) for current Android versions.
- `build-android.ps1` reproduces this exact build.

## Files

- `sm64-port-arm64.apk` — fixed signed ARM64 APK (v1.0.1, versionCode 2).

## Verification

`aapt dump badging` confirms label/icon/launchable activity; `apksigner verify`
passes v1/v2/v3. On-device startup still needs confirmation from a device owner
(no Android device was attached to the build machine).

The Windows binary is unchanged from v1.0.0.

These binaries contain game data extracted from a Super Mario 64 ROM. Use only
with a legally owned copy.
