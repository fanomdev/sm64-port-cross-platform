# Super Mario 64 — Windows + Android binaries

Native Windows x64 port (Direct3D 11) and native ARM64 Android APK of Super Mario 64.

## Files

- `sm64-windows-x64.zip` — Windows executable, default config, README and test report. Extract anywhere and run `sm64.us.exe`. On first launch you must point the settings window at your own legally owned Super Mario 64 (USA) ROM.
- `sm64-port-arm64.apk` — signed ARM64 APK. Install with `adb install -r sm64-port-arm64.apk`.

## Controls (Windows)

WASD move, arrow keys C buttons, Space jump, Shift crouch, Enter start, Ctrl Z, R. Press Tab (or F1) for settings: ROM path, resolution, fullscreen, vibration and key remapping.

## Verification

- Windows: built, launched, title screen, gameplay, HUD, movement, settings and remapping verified on PC.
- Android: NDK build succeeded; APK signature verified with apksigner (v1/v2/v3). No device was attached, so on-device testing was not performed.

## Notice

These binaries contain game data extracted from a Super Mario 64 ROM. Nintendo owns the game and its assets; use only with a legally owned copy and in accordance with applicable law.
