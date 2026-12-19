# On Linux

## Install

### Installer (.deb, Debian / Ubuntu)

Download `DroidDesk-1.0.0-linux-amd64.deb` from the
[latest release][latest release] and install it:

```bash
sudo apt install ./DroidDesk-1.0.0-linux-amd64.deb
```

The package requires glibc 2.35 or newer (Ubuntu 22.04+, Debian 12+) and
`libudev1`. It installs the client, `adb`, the server package, desktop entries,
icons, manual page and shell completions under `/opt/droiddesk` and
`/usr/share`, with `/usr/bin/droiddesk` as the launcher.

To uninstall:

```bash
sudo apt remove droiddesk
```

[latest release]: https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/releases/latest

### Portable archive

Download `droiddesk-linux-x86_64-1.0.0.tar.gz` from the
[latest release][latest release] and extract it:

```bash
tar xzf droiddesk-linux-x86_64-1.0.0.tar.gz
cd droiddesk-linux-x86_64-1.0.0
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
