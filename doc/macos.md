# On macOS

## Install

### Installer (.dmg / .pkg)

Download the installer for your Mac from the [latest release][latest release]:

| Mac | Disk image | Standalone package |
| --- | --- | --- |
| Apple Silicon (arm64) | `DroidDesk-1.0.0-macos-arm64.dmg` | `DroidDesk-1.0.0-macos-arm64.pkg` |
| Intel (x86_64) | `DroidDesk-1.0.0-macos-x86_64.dmg` | `DroidDesk-1.0.0-macos-x86_64.pkg` |

Open the `.dmg`, double-click the `.pkg` inside and follow the Installer (or
double-click the standalone `.pkg`). DroidDesk is installed in `/usr/local`:

- `/usr/local/bin/droiddesk` — command-line launcher
- `/usr/local/lib/droiddesk/` — client, server, `adb` and icons
- manual page and shell completions under `/usr/local/share`

The installer is not code-signed. If macOS blocks it, open
**System Settings → Privacy & Security**, choose **Open Anyway** for the
package, then run the Installer again.

[latest release]: https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/releases/latest

### Portable archive

Download `droiddesk-macos-aarch64-1.0.0.tar.gz` (Apple Silicon) or
`droiddesk-macos-x86_64-1.0.0.tar.gz` (Intel) from the
[latest release][latest release] and extract it:

```bash
tar xzf droiddesk-macos-aarch64-1.0.0.tar.gz
cd droiddesk-macos-aarch64-1.0.0
./droiddesk
```

The archive is self-contained: it includes `adb`, the server package, icons and
the manual page.

### Build from source

See [build.md](build.md) and the [README](../README.md#build-from-source).

## Run

_Make sure that your device meets the [prerequisites](../README.md#prerequisites)._

Once installed, run from a terminal:

```bash
droiddesk
```

or with arguments (here to disable audio and record to `file.mkv`):

```bash
droiddesk --no-audio --record=file.mkv
```

Documentation for command line arguments is available:

- `man droiddesk`
- `droiddesk --help`
- [README](../README.md)
