# Test report — Super Mario 64 native Windows port

Date: 2026-11-27. Machine: Windows 10 x64, MinGW-w64 GCC 16.2.0, Python 3.14.4,
1920x1080 desktop.

| # | Test | Result | Evidence |
|---|------|--------|----------|
| 1 | Identify supplied ROM | PASS | Internal name `SUPER MARIO 64`, 8,388,608 bytes, SHA-256 `17CE0773...21D91`, SHA-1 matches `sm64.us.sha1` |
| 2 | Extract assets from ROM | PASS | `extract_assets.py us` produced textures, sound samples, bank sets, skyboxes, level data under `build/us_pc/` |
| 3 | Build build-tools | PASS after fix | `armips` compiled after adding `<cstdint>` and wide Win32 API calls |
| 4 | Compile all game sources | PASS | Full compile of game, audio, levels, goddard, PC platform code |
| 5 | Link executable | PASS after fix | `build/us_pc/sm64.us.exe`, 15,523,749 bytes; `MapViewOfFileNuma2` shim fixed missing import |
| 6 | Launch / startup | PASS after fix | Window title `Super Mario 64 PC-Port (Direct3D 11)`; title screen with Mario logo rendered (screenshot2.png) |
| 7 | Crash at audio init | FIXED | Caused by empty `sound_data.ctl.inc.c` left by a failed earlier step; regenerated (581,215 bytes) and rebuilt |
| 8 | Crash in shadow rendering | FIXED | Caused by GCC 16 AVX aligned-store bug from `-march=native`; switched to generic x86-64 build |
| 9 | Intro / menu navigation | PASS | Space advanced from title into intro and then into gameplay |
| 10 | Enter gameplay | PASS | Bob-omb Battlefield with HUD (lives, stars, coins) rendered (screenshot5.png) |
| 11 | Movement / jump | PASS | Right + A inputs moved Mario from hillside into castle courtyard; camera and collision followed (screenshot6.png) |
| 12 | Runtime stability | PASS | Process stayed alive through ~60 s of menu + gameplay; no unhandled exception |
| 13 | Save/config files | PASS | `sm64config.txt` and `sm64_save_file.bin` created in executable's directory |
| 14 | Settings persistence | PARTIAL | Config file generated and parsed at startup; changing values by UI was not exercised |
| 15 | Gamepad input | NOT TESTED | No controller attached |
| 16 | OpenGL / DX12 backends | NOT TESTED | Default DX11 backend used |
| 17 | All 15 courses / 120 stars | NOT TESTED | Only first course entered |
| 18 | Repeated launch/shutdown | PARTIAL | Multiple launches and forced shutdowns; no corrupted save observed |

Artifacts: `screenshot2.png` (title), `screenshot5.png` (gameplay HUD),
`screenshot6.png` (movement result), `build2.log` (full build log).

## Android (added 2026-11-27)

| # | Test | Result | Evidence |
|---|------|--------|----------|
| 19 | Android SDK/NDK inventory | PASS | JDK 17, NDK 27 (`D:\Android\Sdk\ndk\27.0.12077973`), platforms 35–37, build-tools 35, adb available |
| 20 | Native ARM64 build | PASS | `ndk-build` exit 0; `android/project/libs/arm64-v8a/libmain.so` 14,917,488 bytes |
| 21 | APK assembly | PASS | `sm64-port-arm64.apk`, 8,377,771 bytes, contains classes.dex, resources.arsc, binary manifest, libSDL2/libhidapi/libmain for arm64-v8a |
| 22 | APK signature | PASS | `apksigner verify`: v1/v2/v3 schemes true, 1 signer `CN=SM64Port` |
| 23 | Device install/startup | NOT TESTED | `adb devices` reported no attached device |
| 24 | Touch/gamepad/audio/save on device | NOT TESTED | requires a physical ARM64 device |

Windows build still succeeds after adding the Android subtree (`android/` is
not part of the Windows make file list). Tab/F1 settings hotkey and key
remapping were verified on the Windows executable.

### v1.0.1 startup-fix rebuild

| # | Test | Result | Evidence |
|---|------|--------|----------|
| 25 | Android DEX/resources rebuilt from source | PASS | aapt2 compile/link + javac + d8 produced `classes.dex` 82,892 bytes and `resources.apk` 33,249 bytes |
| 26 | App icon | PASS | `aapt dump badging` lists `application-icon-160/240/320/480/640` and label `SM64 Port` |
| 27 | Rebuilt APK | PASS | 6,689,688 bytes, only `arm64-v8a` native libs, zipalign 16384, apksigner v1/v2/v3 verified |
| 28 | On-device startup after fix | NOT TESTED (user reported v1.0.0 crash; needs retest) |

### v1.0.2 — emulator-verified crash fixes

Installed an x86_64 test build in a local Android 15 emulator (WHPX) and
captured logcat. Fixed three real startup blockers:

| # | Bug | Root cause | Fix |
|---|-----|-----------|-----|
| 29 | APK would not install / no icon | `resources.arsc` was compressed by 7-Zip, illegal for targetSdk 35; `7z e` also flattened `res/mipmap-*/ic_launcher.png` to one file | store `resources.arsc` uncompressed; use `7z x` to keep resource paths |
| 30 | Instant Java crash on launch | Old SDL2 `HIDDeviceManager` called `registerReceiver()` without `RECEIVER_EXPORTED/NOT_EXPORTED`, illegal on Android 14+ | pass `Context.RECEIVER_NOT_EXPORTED` on API 33+ (USB + Bluetooth receivers) |
| 31 | Native SIGSEGV in `gfx_init` | Android SDL window init walked Windows-keycode tables; also `stat(userdir, NULL)` | identity scancode map on Android; pass a real `struct stat` |

Verified in emulator after fixes: app launches, title screen renders, touch
START button enters gameplay, touch controls overlay visible, audio players
initialize, no FATAL/SIGSEGV in logcat. Screenshots:
`android-emulator-shot.png`, `android-emulator-shot2.png`.

### v1.0.3 — performance fix

Cause found in the Android SDL layer, not the decompiled game: `test_vsync()`
set `render_multiplier` to 2–3 on phones, so every game tick redrew the same
display list 2–3 times at full native resolution. That multiplied GPU work
while SM64 only needs 30 FPS.

Fix: on Android, `render_multiplier = 1` and `sync_framerate_with_timer()`
paces the loop to 30 FPS; the timer now resets correctly instead of drifting.
A half-resolution window was tried and reverted because SDL on Android
letterboxes instead of scaling it.

Emulator verification: full-screen title screen and gameplay still render,
touch input works, app stays alive, no crash. Expected GPU work is halved
(one render per 30 FPS tick instead of 2–3). Physical-device FPS not measured.

Remaining risks: ARM64 build is compile+signature verified; on-device ARM64
run still unverified. Touch-control customization, graphics presets and
in-game gamepad remapping are not implemented.
