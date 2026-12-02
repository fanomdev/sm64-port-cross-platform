<p align="center">
  <img src="docs/banner.svg" alt="Super Mario 64 cross-platform port" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Windows-x64-0078D6?logo=windows&amp;logoColor=white" alt="Windows x64">
  <img src="https://img.shields.io/badge/Android-ARM64-3DDC84?logo=android&amp;logoColor=white" alt="Android ARM64">
  <img src="https://img.shields.io/badge/build-passing-brightgreen" alt="Build passing">
  <img src="https://img.shields.io/badge/release-v1.0.3-orange" alt="Release v1.0.3">
  <img src="https://img.shields.io/badge/language-C%2FC%2B%2B-blue" alt="C and C++">
</p>

<p align="center">
  <b>A genuine decompilation-based Super Mario 64 port.</b><br>
  One shared game core. Two native platform layers. No emulation, no engine rewrite.
</p>

<p align="center">
  <a href="https://github.com/fanomdev/sm64-port-cross-platform"><b>Repository</b></a> ·
  <a href="https://github.com/fanomdev/sm64-port-cross-platform/releases"><b>Releases &amp; binaries</b></a> ·
  <a href="#quick-start"><b>Quick start</b></a> ·
  <a href="#testing"><b>Testing</b></a>
</p>

---

## Scope &amp; legal notice

This repository is a **Super Mario 64** port, not Mario Kart 64. The game core comes from the public
[`sm64-port/sm64-port`](https://github.com/sm64-port/sm64-port) decompilation. No Nintendo ROM, texture,
sound, or other extracted asset is stored in git — assets are generated locally from a ROM **you supply**.
Nintendo owns the game and its assets; use this only with a legally owned copy and in accordance with
applicable law.

| | Detail |
|---|---|
| Source ROM | `Super Mario 64 (USA).z64` — SHA-1 `9bef1128717f958171a4afac3ed78ee2bb4e86ce` |
| Game core | Decompiled C/C++, shared by both platforms |
| Windows output | `sm64.us.exe` — native x64, Direct3D 11 |
| Android output | `sm64-port-arm64.apk` — native ARM64, SDL2 + OpenGL ES 2 |

---

## Highlights

| Feature | Windows | Android |
|---|:---:|:---:|
| Original SM64 physics, levels, camera, 120 stars | ✅ | ✅ |
| Native executable / APK (not a wrapper) | ✅ | ✅ |
| Direct3D 11 renderer | ✅ | — |
| OpenGL ES 2 renderer (SDL2) | — | ✅ |
| Native settings window (Tab / F1) | ✅ | — |
| Full keyboard remapping | ✅ | — |
| ROM picker on first launch | ✅ | — |
| Resolution presets + fullscreen toggle | ✅ | — |
| XInput gamepad + vibration toggle | ✅ | ✅ (SDL gamepad) |
| Multi-touch virtual stick + action buttons | — | ✅ |
| 30 FPS pacing, one render per tick | — | ✅ |
| App-scoped persistent saves | ✅ | ✅ |

---

## Screenshots

<table>
  <tr>
    <td align="center"><b>Windows — title</b><br><img src="docs/windows-title.png" width="420" alt="Windows title screen"></td>
    <td align="center"><b>Windows — gameplay</b><br><img src="docs/windows-gameplay.png" width="420" alt="Windows gameplay with HUD"></td>
  </tr>
  <tr>
    <td align="center"><b>Android — title + touch controls</b><br><img src="docs/android-title.png" width="420" alt="Android title screen"></td>
    <td align="center"><b>Android — gameplay</b><br><img src="docs/android-gameplay.png" width="420" alt="Android gameplay"></td>
  </tr>
</table>

<p align="center">
  <img src="docs/windows-settings.png" width="560" alt="Native Windows settings window">
  <br><i>Native Win32 settings — ROM path, resolution, fullscreen, vibration, all key bindings.</i>
</p>

---

## Architecture

<p align="center"><img src="docs/architecture.svg" alt="Architecture diagram" width="100%"></p>

The decompiled game core is unchanged in behavior. Each platform has a thin adapter:
- **Windows** — `src/pc/gfx/gfx_dxgi.cpp` (D3D11), `src/pc/settings_ui.c` (Win32 UI), `src/pc/ultra_reimplementation.c` (XInput rumble, saves).
- **Android** — `android/game` (SDL2/GLES2, touch controller, Android saves), `android/project/jni` (NDK build), `android/app` (manifest, Java, launcher icon).

---

## Controls

<p align="center"><img src="docs/controls.svg" alt="Default controls diagram" width="100%"></p>

### Windows

| Action | Default key |
|---|---|
| A / Jump | `Space` |
| B / Crouch | `Left Shift` |
| START / Pause | `Enter` |
| Z | `Left Ctrl` |
| R | `R` |
| C buttons | `↑` `↓` `←` `→` |
| Movement stick | `W` `A` `S` `D` |
| Settings | `Tab` (or `F1`) |

Click any binding in Settings, then press a key to remap. Bindings persist in `sm64config.txt`.

### Android

| Control | Function |
|---|---|
| Left virtual stick | Movement |
| A | Jump / confirm (double- and triple-jump chains work) |
| B | Crouch / ground pound / cancel |
| Z, R | Secondary actions |
| START button | Pause / menu |

Bluetooth/USB gamepads are supported through SDL2 (analog stick, buttons, camera controls, menu navigation).

---

## Quick start

### Prerequisites

- **Windows 10/11 x64**: Python 3.8+, MinGW-w64 GCC, GNU make, Git for Windows (Unix utilities)
- **Android build**: JDK 17, Android SDK (build-tools 35.0.0, platform 35), NDK 27, 7-Zip
- A legally owned **Super Mario 64 (USA)** ROM

Tool paths are configured at the top of `build.ps1` and `build-android.ps1`; edit them to match your machine.

### Build &amp; run

```powershell
# Windows — produces build\us_pc\sm64.us.exe
.\build.ps1

# Android — produces sm64-port-arm64.apk
.\build-android.ps1

# Install on a connected ARM64 device
adb install -r .\sm64-port-arm64.apk
```

On first Windows launch, the app asks you to point it at your own ROM. Run from `build\us_pc` so
`sm64config.txt` and `sm64_save_file.bin` stay beside the executable.

Ready-made binaries are on the [Releases page](https://github.com/fanomdev/sm64-port-cross-platform/releases).

---

## Configuration

`sm64config.txt` (plain text, edited by the Windows settings UI or by hand):

| Key | Meaning | Default |
|---|---|---|
| `fullscreen` | Start in fullscreen | `false` |
| `window_width` / `window_height` | Startup resolution | `960` / `720` |
| `vibration` | XInput rumble enabled | `true` |
| `rom_path` | Path to your own USA ROM | `baserom.us.z64` |
| `key_a` … `key_stickright` | Remappable key scancodes | native PC layout |

Saves live in `sm64_save_file.bin` (Windows) and the app's scoped storage (Android).

---

## Project structure

```text
sm64-port-cross-platform/
├── actors/ levels/ data/ src/ lib/ sound/ text/   # shared decompiled game
├── src/pc/                                        # Windows platform layer
│   ├── pc_main.c  configfile.*  settings_ui.*
│   ├── ultra_reimplementation.c                   # saves + XInput rumble
│   └── gfx/                                       # D3D11 / DXGI / SDL / GL backends
├── android/
│   ├── game/                                      # Android-adapted game sources
│   ├── project/jni/                               # NDK build (arm64-v8a)
│   ├── app/                                       # manifest, Java, launcher icon
│   └── SDL/include/                               # SDL2 headers
├── docs/                                          # banners, diagrams, screenshots
├── bin/                                           # Windows build shims
├── build.ps1  build-android.ps1                   # one-command builds
├── README.md  TEST_REPORT.md
└── LICENSE.md                                     # upstream decomp license
```

---

## Testing

Full details in [`TEST_REPORT.md`](TEST_REPORT.md).

| Area | Status |
|---|---|
| Windows: build, launch, title, gameplay, HUD, movement | ✅ Verified |
| Windows: Tab settings, key remapping, ROM gate, icon | ✅ Verified |
| Android: native ARM64 compile + APK signature (v1/v2/v3) | ✅ Verified |
| Android: startup, title, touch START, touch controls, audio init | ✅ Verified in Android 15 emulator (x86_64 test build) |
| Android: physical ARM64 device run / FPS | ⚠️ Not tested (no device attached) |
| Android: all 15 courses / 120 stars | ⚠️ Not tested end-to-end |

**Release history:** [v1.0.0](https://github.com/fanomdev/sm64-port-cross-platform/releases/tag/v1.0.0) ·
[v1.0.1](https://github.com/fanomdev/sm64-port-cross-platform/releases/tag/v1.0.1) ·
[v1.0.2](https://github.com/fanomdev/sm64-port-cross-platform/releases/tag/v1.0.2) ·
[v1.0.3](https://github.com/fanomdev/sm64-port-cross-platform/releases/tag/v1.0.3)

---

## Known limitations

- USA (NTSC) ROM only; other regions were not built or tested.
- Android graphics presets, in-game control-position/size/opacity editors and controller remapping are not implemented.
- The Windows build is x64-only; 32-bit is not supported.
- Direct3D 12 and OpenGL Windows backends are present but untested; D3D11 is the tested default.
- On-device ARM64 performance and battery life were not measured.

---

## Credits

Port built by **fanomdev** from the community [`sm64-port/sm64-port`](https://github.com/sm64-port/sm64-port)
decompilation. The project owner supplied the legally owned Super Mario 64 (USA) ROM that makes the
build possible. The Android platform layer is derived from the open-source
[`VDavid003/sm64-port-android-base`](https://github.com/VDavid003/sm64-port-android-base) SDL2/GLES work.

Original reverse engineering of Super Mario 64's source code was done by the `sm64-port`/decomp community —
that work is the game core here; it was not written from scratch for this project. Super Mario 64 and all
associated assets are © Nintendo. No Nintendo assets are redistributed in this repository.
