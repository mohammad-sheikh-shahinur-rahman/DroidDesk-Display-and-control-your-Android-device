# DroidDesk (v1.0.0)

<img src="app/data/droiddesk.svg" width="128" height="128" alt="DroidDesk" align="right" />

DroidDesk lets you mirror and control your Android device from your computer
(video, audio, keyboard, mouse and more) over USB or Wi-Fi. It does not require
_root_ access or any app installed on the device. It works on _Linux_,
_Windows_, and _macOS_.

![screenshot](assets/screenshot-debian-600.jpg)

## What is new in DroidDesk?

- 🖥️ **DroidDesk Launcher (Windows GUI)** — `droiddesk-gui.exe`:
  - device list (USB + Wi-Fi) with model and state
  - one-click Mirror / Audio / Screen-off / Stay-awake / Always-on-top options
  - presets for max size, FPS and video bitrate
  - screen, virtual display and camera mirroring modes
  - **Wireless pairing wizard**: QR code (Android 11+) and pairing-code modes,
    plus Wi-Fi quick connect and mDNS discovery of pairing services
  - **saved profiles** (stored in `%APPDATA%\DroidDesk\profiles.ini`)
  - recording to file, one-click screenshot
  - **Phone Control Panel**: always-on-top sidebar with volume, navigation,
    rotation, DPI, screenshot, screen recording, clipboard paste, file push,
    wake/sleep and lock/unlock
  - **drag & drop** an APK to install it, or any file to push it to `/sdcard/Download/`
  - **system tray** integration
  - **English / বাংলা** interface (toggle with the button in the top-right)
  - built-in update check
- 📦 **Windows installer** (`DroidDesk-Setup-*.exe`): Start Menu and Desktop
  shortcuts, Add/Remove Programs entry, uninstaller.
- 📦 **Single-file friendly build**: `droiddesk-server` APK is embedded in
  `droiddesk.exe`; a standalone `droiddesk-server` next to the exe still takes
  priority if present.
- 🧹 **Configuration file**: put default options in `droiddesk.conf`.
- 🎨 Original DroidDesk logo/icon.
- 🔤 CLI tool with the full set of DroidDesk options.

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
- and more…

[hid-keyboard]: doc/keyboard.md#physical-keyboard-simulation
[hid-mouse]: doc/mouse.md#physical-mouse-simulation

## Prerequisites

The Android device requires at least API 21 (Android 5.0).
[Audio forwarding](doc/audio.md) is supported for API >= 30 (Android 11+).

Make sure you [enabled USB debugging][enable-adb] on your device(s).
On some devices (especially Xiaomi), you may also need to enable
`USB debugging (Security Settings)`.

[enable-adb]: https://developer.android.com/studio/debug/dev-options#enable

## Windows

### Installer (recommended)

Run `DroidDesk-Setup-1.0.0.exe` and follow the wizard. After installation launch
**DroidDesk** from the Start Menu or Desktop — this opens the DroidDesk Launcher.

### Portable

Extract the `droiddesk-win64-1.0.0.zip` archive anywhere and run either:

- `droiddesk-gui.exe` — the graphical launcher
- `droiddesk.exe` — the command-line tool (console)

The zip is self-contained: `adb.exe`, required DLLs and (in portable mode)
`droiddesk-server` are included.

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

### Windows (cross-compile from Linux / WSL)

```bash
sudo apt install meson ninja-build nasm mingw-w64 mingw-w64-tools \
    libz-mingw-w64-dev cmake autoconf automake libtool nsis osslsigncode
export VERSION=1.0.0
release/build_server.sh          # optional: build server APK (needs JDK + Android SDK)
release/build_windows.sh 64      # builds droiddesk.exe, droiddesk-gui.exe and dist/
release/package_client.sh win64 zip
release/build_installer.sh       # creates release/output/DroidDesk-Setup-1.0.0.exe
```

### Code signing

Get an Authenticode certificate (`.pfx`) and run:

```bash
DROIDDESK_PFX=cert.pfx DROIDDESK_PFX_PASSWORD='***' \
release/sign_windows.sh \
    release/work/build-win64/dist/droiddesk.exe \
    release/work/build-win64/dist/droiddesk-gui.exe \
    release/output/DroidDesk-Setup-1.0.0.exe
```

Without signing, Windows SmartScreen may show an "Unknown publisher" warning.

### Linux / macOS

```bash
export VERSION=1.0.0
release/build_server.sh
release/build_linux.sh x86_64        # or build_macos.sh arm64 / x86_64
release/package_client.sh linux-x86_64 tar.gz
```

See [doc/build.md](doc/build.md) and [doc/develop.md](doc/develop.md) for details.

## Resources

- [FAQ](FAQ.md)
- [Build instructions](doc/build.md)
- [Developers](doc/develop.md)

## License

    Copyright (C) 2026 Itamadersomajinc

Licensed under the Apache License, Version 2.0 (see `LICENSE` and `NOTICE`).
