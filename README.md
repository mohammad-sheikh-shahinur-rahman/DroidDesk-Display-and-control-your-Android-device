# DroidDesk

[![Latest release](https://img.shields.io/github/v/release/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device?style=flat-square&label=release)](https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/releases/latest)
[![Release Build](https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/actions/workflows/release.yml/badge.svg)](https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/actions/workflows/release.yml)
[![License: Apache 2.0](https://img.shields.io/badge/license-Apache--2.0-blue?style=flat-square)](LICENSE)
[![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-0ea5e9?style=flat-square)](#downloads)

<img src="app/data/droiddesk.svg" width="128" height="128" alt="DroidDesk" align="right" />

DroidDesk lets you mirror and control your Android device from your computer
(video, audio, keyboard, mouse and more) over USB or Wi-Fi. It does not require
_root_ access or any app installed on the device. It works on **Windows**,
**Linux**, and **macOS**.

![screenshot](assets/screenshot-debian-600.jpg)

## Downloads

Get the latest builds from the [Releases](https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/releases/latest) page. Every
release is built automatically by GitHub Actions for all three platforms.

| Platform | Package | Notes |
| --- | --- | --- |
| Windows (x64) | `DroidDesk-Setup-1.0.0.exe` | Installer (recommended), Start Menu / Desktop shortcuts |
| Windows (x64) | `droiddesk-win64-1.0.0.zip` | Portable — includes `droiddesk-gui.exe`, `droiddesk.exe`, `adb.exe` and DLLs |
| Linux (x86_64) | `DroidDesk-1.0.0-linux-amd64.deb` | Debian/Ubuntu installer — `sudo apt install ./DroidDesk-1.0.0-linux-amd64.deb` |
| Linux (x86_64) | `droiddesk-linux-x86_64-1.0.0.tar.gz` | Portable — extract and run `./droiddesk` |
| macOS (Apple Silicon) | `DroidDesk-1.0.0-macos-arm64.dmg` / `.pkg` | Installer disk image / standalone installer |
| macOS (Intel) | `DroidDesk-1.0.0-macos-x86_64.dmg` / `.pkg` | Installer disk image / standalone installer |
| macOS (Apple Silicon) | `droiddesk-macos-aarch64-1.0.0.tar.gz` | Portable — extract and run `./droiddesk` |
| macOS (Intel) | `droiddesk-macos-x86_64-1.0.0.tar.gz` | Portable — extract and run `./droiddesk` |
| Server | `droiddesk-server-v1.0.0` | Standalone server package (also embedded in the clients) |

`SHA256SUMS.txt` is attached to every release.

## What is new in DroidDesk?

- **DroidDesk Launcher (Windows GUI)** — `droiddesk-gui.exe`:
  - device list (USB + Wi-Fi) with model and state
  - one-click Mirror / Audio / Screen-off / Stay-awake / Always-on-top options
  - presets for max size, FPS and video bitrate
  - screen, virtual display and camera mirroring modes
  - **Wireless pairing wizard**: QR code (Android 11+) and pairing-code modes,
    plus Wi-Fi quick connect and mDNS discovery of pairing services
  - **saved profiles** (stored in `%APPDATA%\DroidDesk\profiles.ini`)
  - recording to file, one-click screenshot
  - **Phone Control Panel**: a floating controller button docked inside the
    mirror window expands with a smooth animation into a dark control panel —
    volume, navigation, rotation, DPI, screenshot, screen recording, clipboard
    paste, file push, wake/sleep, lock/unlock and power
  - **drag & drop** an APK to install it, or any file to push it to `/sdcard/Download/`
  - **system tray** integration
  - **English / বাংলা** interface (toggle with the button in the top-right)
  - built-in update check for the latest GitHub release
- **Installers for every platform**: Windows `DroidDesk-Setup-*.exe`, Linux
  Debian/Ubuntu `.deb`, and macOS `.pkg` + `.dmg`.
- **Single-file friendly build**: `droiddesk-server` is embedded in the client
  binary; a standalone `droiddesk-server` next to the executable still takes
  priority if present.
- **Configuration file**: put default options in `droiddesk.conf`.
- **Original DroidDesk logo/icon**.
- **CLI tool** with the full set of DroidDesk options on Windows, Linux and macOS.

## Features

- [audio forwarding](doc/audio.md) (Android 11+)
- [recording](doc/recording.md)
- [virtual display](doc/virtual-display.md)
- mirroring with [Android device screen off](doc/device.md#turn-screen-off)
- [copy-paste](doc/control.md#copy-paste) in both directions
- [configurable quality](doc/video.md)
- [camera mirroring](doc/camera.md) (Android 12+)
- physical [keyboard][hid-keyboard] and [mouse][hid-mouse] simulation (HID)
- [gamepad](doc/gamepad.md) support
- [OTG mode](doc/otg.md)
- and more… (see the [user documentation](#user-documentation))

[hid-keyboard]: doc/keyboard.md#physical-keyboard-simulation
[hid-mouse]: doc/mouse.md#physical-mouse-simulation

## Prerequisites

The Android device requires at least API 21 (Android 5.0).
[Audio forwarding](doc/audio.md) is supported for Android 11+ (API >= 30).

Make sure you [enabled USB debugging][enable-adb] on your device(s).
On some devices (especially Xiaomi), you may also need to enable
`USB debugging (Security Settings)`.

[enable-adb]: https://developer.android.com/studio/debug/dev-options#enable

## Windows

### Installer (recommended)

Run `DroidDesk-Setup-1.0.0.exe` and follow the wizard. After installation launch
**DroidDesk** from the Start Menu or Desktop — this opens the DroidDesk Launcher.

### Portable

Extract `droiddesk-win64-1.0.0.zip` anywhere and run either:

- `droiddesk-gui.exe` — the graphical launcher
- `droiddesk.exe` — the command-line tool (console)

The zip is self-contained: `adb.exe`, required DLLs and `droiddesk-server` are
included.

## Linux

### Installer (.deb, Debian / Ubuntu)

```bash
sudo apt install ./DroidDesk-1.0.0-linux-amd64.deb
droiddesk
```

The package installs the client, `adb`, the server, desktop entries, icons,
manual page and shell completions. Remove it with `sudo apt remove droiddesk`.

### Portable

Download `droiddesk-linux-x86_64-1.0.0.tar.gz` from
[Releases](https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/releases/latest),
extract it, and run the binary:

```bash
tar xzf droiddesk-linux-x86_64-1.0.0.tar.gz
cd droiddesk-linux-x86_64-1.0.0
./droiddesk
```

## macOS

### Installer (.dmg / .pkg)

Open `DroidDesk-1.0.0-macos-arm64.dmg` (Apple Silicon) or
`DroidDesk-1.0.0-macos-x86_64.dmg` (Intel), then double-click the `.pkg` inside
and follow the Installer. The standalone `.pkg` files are also available. After
installation run `droiddesk` from Terminal.

The macOS installer is not code-signed. If macOS blocks it, open
**System Settings → Privacy & Security** and choose **Open Anyway**, then run
the Installer again.

### Portable

Download `droiddesk-macos-aarch64-1.0.0.tar.gz` (Apple Silicon) or
`droiddesk-macos-x86_64-1.0.0.tar.gz` (Intel), extract it, and run
`./droiddesk`. The archive already includes `adb`, the server package and the
required files.

## Quick start (CLI)

```bash
# Mirror (video + audio)
droiddesk

# Limit size and frame rate, no audio
droiddesk --max-size=1024 --max-fps=30 --no-audio

# Record the device screen
droiddesk --record=file.mp4

# Wireless (after pairing / adb connect)
adb connect 192.168.1.20:5555
droiddesk -s 192.168.1.20:5555
```

See `droiddesk --help` or the [user documentation](#user-documentation) below.

## Configuration file (`droiddesk.conf`)

Options may be put in a configuration file so you do not need to type them each
time. Command-line options override the file content.

Search order:

1. `%DROIDDESK_CONFIG%` (explicit path)
2. `droiddesk.conf` in the current directory (portable)
3. `%APPDATA%\DroidDesk\droiddesk.conf` on Windows
   (`~/.config/droiddesk/droiddesk.conf` on Linux/macOS)

Example `droiddesk.conf`:

```
# One or more options per line; '#' starts a comment
--max-size=1024
--max-fps=60
--video-bit-rate=8M
--stay-awake
```

## User documentation

- [Connection](doc/connection.md)
- [Video](doc/video.md)
- [Audio](doc/audio.md)
- [Control](doc/control.md)
- [Keyboard](doc/keyboard.md)
- [Mouse](doc/mouse.md)
- [Gamepad](doc/gamepad.md)
- [Device](doc/device.md)
- [Window](doc/window.md)
- [Recording](doc/recording.md)
- [Virtual display](doc/virtual-display.md)
- [Tunnels](doc/tunnels.md)
- [OTG](doc/otg.md)
- [Camera](doc/camera.md)
- [Video4Linux](doc/v4l2.md)
- [Shortcuts](doc/shortcuts.md)

## Build from source

### GitHub Actions (all platforms)

Pushing a version tag (for example `v1.0.0`) runs
[`.github/workflows/release.yml`](.github/workflows/release.yml), which:

1. builds `droiddesk-server` on Ubuntu with JDK 17 and Android SDK;
2. builds the **Windows x64** client, Win32 launcher, portable ZIP and NSIS installer on Ubuntu;
3. builds the **Linux x86_64** client archive and `.deb` installer on Ubuntu 22.04;
4. builds the **macOS arm64** (Apple Silicon) and **macOS x86_64** (Intel) archives, `.pkg` installers and `.dmg` disk images on macOS runners;
5. generates `SHA256SUMS.txt` and attaches every file to the GitHub Release.

You can also trigger the workflow manually from the **Actions** tab
(`Release Build & Publish` → *Run workflow*) and pass a version such as
`1.0.0`. Manual runs without publishing are supported by disabling the
`publish` option.

### Windows (cross-compile from Linux / WSL)

```bash
sudo apt install meson ninja-build nasm mingw-w64 mingw-w64-tools \
    libz-mingw-w64-dev cmake autoconf automake libtool nsis
export VERSION=1.0.0
bash release/build_server.sh          # optional: build server (needs JDK + Android SDK)
bash release/build_windows.sh 64      # builds droiddesk.exe, droiddesk-gui.exe and dist/
bash release/package_client.sh win64 zip
bash release/build_installer.sh       # creates release/output/DroidDesk-Setup-1.0.0.exe
```

### Linux

```bash
export VERSION=1.0.0
bash release/build_server.sh
bash release/build_linux.sh x86_64
bash release/package_client.sh linux-x86_64 tar.gz
bash release/build_linux_installer.sh x86_64   # creates release/output/DroidDesk-1.0.0-linux-amd64.deb
```

### macOS

```bash
export VERSION=1.0.0
bash release/build_server.sh
bash release/build_macos.sh aarch64              # or x86_64
bash release/package_client.sh macos-aarch64 tar.gz
bash release/package_macos_installer.sh aarch64  # creates .pkg and .dmg
```

See [doc/build.md](doc/build.md) and [doc/develop.md](doc/develop.md) for details.

### Code signing (Windows)

Get an Authenticode certificate (`.pfx`) and run:

```bash
DROIDDESK_PFX=cert.pfx DROIDDESK_PFX_PASSWORD='***' \
release/sign_windows.sh \
    release/work/build-win64/dist/droiddesk.exe \
    release/work/build-win64/dist/droiddesk-gui.exe \
    release/output/DroidDesk-Setup-1.0.0.exe
```

Without signing, Windows SmartScreen may show an "Unknown publisher" warning.

## Resources

- [FAQ](FAQ.md)
- [Build instructions](doc/build.md)
- [Developers](doc/develop.md)
- [Release workflow](.github/workflows/release.yml)

## License

    Copyright (C) 2026 Itamadersomajinc

Licensed under the Apache License, Version 2.0 (see `LICENSE` and `NOTICE`).
