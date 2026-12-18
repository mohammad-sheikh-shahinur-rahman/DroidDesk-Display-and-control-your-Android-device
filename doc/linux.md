# On Linux

## Install

### From the official release

Download a static build of the [latest release]:

 - [`droiddesk-linux-x86_64-v1.0.0.tar.gz`][direct-linux-x86_64] (x86_64)  
   <sub>SHA-256: `2baf9aa7ce484f23fea9acde48dc9d339a271c04ba36df301a6741ffa96e769e`</sub>

[latest release]: https://github.com/Itamadersomajinc/DroidDesk/releases/latest
[direct-linux-x86_64]: https://github.com/Itamadersomajinc/DroidDesk/releases/download/v1.0.0/droiddesk-linux-x86_64-v1.0.0.tar.gz

and extract it.


### From your package manager

<a href="https://github.com/Itamadersomajinc/DroidDesk"><img src="https://github.com/Itamadersomajinc/DroidDesk" alt="Packaging status" align="right"></a>

DroidDesk is packaged in several distributions and package managers:

 - Debian/Ubuntu: ~~`apt install droiddesk`~~ _(obsolete version)_
 - Arch Linux: `pacman -S droiddesk`
 - Fedora: `dnf copr enable zeno/droiddesk && dnf install droiddesk`
 - Gentoo: `emerge droiddesk`
 - Snap: ~~`snap install droiddesk`~~ _(obsolete version)_
 - … (see [repology](https://github.com/Itamadersomajinc/DroidDesk))


### From an install script

To install the latest release from `master`, follow this simplified process.

First, you need to install the required packages:

```bash
# for Debian/Ubuntu
sudo apt install ffmpeg libsdl3-0 libusb-1.0-0 adb wget va-driver-all \
                 gcc git pkg-config meson ninja-build libsdl3-dev \
                 libavcodec-dev libavdevice-dev libavformat-dev libavutil-dev \
                 libswresample-dev libusb-1.0-0-dev libv4l-dev libdrm-dev
```

Then clone the repo and execute the installation script
([source](/install_release.sh)):

```bash
git clone https://github.com/Itamadersomajinc/DroidDesk
cd droiddesk
./install_release.sh
```

When a new release is out, update the repo and reinstall:

```bash
git pull
./install_release.sh
```

To uninstall:

```bash
sudo ninja -Cbuild-auto uninstall
```

_Note that this simplified process only works for released versions (it
downloads a prebuilt server binary), so for example you can't use it for testing
the development branch (`dev`)._

_See [build.md](build.md) to build and install the app manually._


## Run

_Make sure that your device meets the [prerequisites](/README.md#prerequisites)._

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
 - on [github](/README.md)
