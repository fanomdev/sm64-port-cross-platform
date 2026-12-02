# v1.0.3 — Android performance fix

Decompilation does not change game speed; the lag was in the Android SDL
platform layer. `test_vsync()` set `render_multiplier` to 2–3 on phones, so
every game tick redrew the same display list 2–3 times at full native
resolution. A 30 FPS game was doing 60–90 renders per second.

## Fix

- Android now renders **once per game tick** (`render_multiplier = 1`).
- The loop is paced to SM64's native **30 FPS** with a corrected timer
  (no catch-up drift).
- Result: roughly half the GPU work of v1.0.2 at the same game speed.

A half-resolution window was tested and reverted: SDL on Android letterboxes
a smaller window instead of scaling it, so native fullscreen was kept.

## Verification

x86_64 test build installed in a local Android 15 emulator: full-screen title
screen and gameplay render, touch input works, app stays alive, no crash.
ARM64 APK is compiled and signature-verified (v1/v2/v3). Physical-device FPS
was not measured (no ARM64 device attached).

Windows exe is unchanged (release v1.0.0). Contains ROM-extracted Nintendo
data; use only with a legally owned copy.
