# On macOS

## Install

### From the official release

Download a static build of the [latest release]:

 - [`droiddesk-macos-aarch64-v1.0.0.tar.gz`][direct-macos-aarch64] (aarch64)  
   <sub>SHA-256: `7b7a3323ab4936bcfee60b4312c58406a8367339f528f5d3a0b871798a8eaa26`</sub>
 - [`droiddesk-macos-x86_64-v1.0.0.tar.gz`][direct-macos-x86_64] (x86_64)  
   <sub>SHA-256: `54a6b3184c72d6fb1a0dda7cb1f38cc6c83ea76f1d8d5ff221fe1a6870a2af93`</sub>

[latest release]: https://github.com/Itamadersomajinc/DroidDesk/releases/latest
[direct-macos-aarch64]: https://github.com/Itamadersomajinc/DroidDesk/releases/download/v1.0.0/droiddesk-macos-aarch64-v1.0.0.tar.gz
[direct-macos-x86_64]: https://github.com/Itamadersomajinc/DroidDesk/releases/download/v1.0.0/droiddesk-macos-x86_64-v1.0.0.tar.gz

and extract it.


### From a package manager

DroidDesk is available in [Homebrew]:

```bash
brew install droiddesk
```

[Homebrew]: https://brew.sh/

You need `adb`, accessible from your `PATH`. If you don't have it yet:

```bash
brew install --cask android-platform-tools
```

Alternatively, DroidDesk is also available in [MacPorts], which sets up `adb` for you:

```bash
sudo port install droiddesk
```

[MacPorts]: https://www.macports.org/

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
