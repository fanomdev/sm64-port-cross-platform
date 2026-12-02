# v1.0.2 — Android crash fix (emulator verified)

Fixes the immediate crash and missing launcher icon from v1.0.0/v1.0.1.

## What was wrong

- `resources.arsc` was compressed by the packaging step; Android 14+ (targetSdk
  35) refuses such APKs. The icon PNGs were also flattened into a single root
  file by `7z e`, so no launcher icon appeared.
- The bundled SDL2 Java code registered broadcast receivers without
  `RECEIVER_NOT_EXPORTED`, causing `SecurityException` on Android 14+ at
  `HIDDeviceManager.initializeUSB` → immediate crash before the logo.
- The native SDL window path walked Windows keycode tables; on Android this
  caused a `SIGSEGV` in `gfx_init`. Also fixed `stat(path, NULL)`.

## Fixes

- Store `resources.arsc` uncompressed and extract with `7z x` so all
  `res/mipmap-*` icon paths are preserved.
- Use `Context.RECEIVER_NOT_EXPORTED` on API 33+ for USB and Bluetooth
  receivers.
- Identity scancode map on Android; real `struct stat` passed to `stat()`.
- `build-android.ps1` reproduces this exact build.

## Verification

Installed an x86_64 test build in a local Android 15 emulator (WHPX) and
captured logcat: app launches, title screen renders, touch START enters
gameplay, touch controls and audio initialize, no FATAL/SIGSEGV. Screenshots:
`android-emulator-shot.png`, `android-emulator-shot2.png`.

The ARM64 APK is compiled and signature-verified (v1/v2/v3), but was **not**
run on a physical ARM64 device (none attached).

The Windows executable is unchanged; it remains available in release v1.0.0
as `sm64-windows-x64.zip`.

Contains game data extracted from a Super Mario 64 ROM. Use only with a
legally owned copy.
