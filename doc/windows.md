# On Windows

## Install

### From the official release

Download the [latest release]:

 - [`droiddesk-win64-v1.0.0.zip`][direct-win64] (64-bit)  
   <sub>SHA-256: `c605b06a5875f54dcceecc499dcee0eca0e3102ecfacf738660c12dbcbdc78d4`</sub>
 - [`droiddesk-win32-v1.0.0.zip`][direct-win32] (32-bit)  
   <sub>SHA-256: `cc2a110e7caa93f32aa2c9a0cc2d5e8158fabfb07e30e38a276f04839986b641`</sub>
 - [`droiddesk-winarm64-v1.0.0.zip`][direct-winarm64] (ARM 64-bit)  
   <sub>SHA-256: `d8ef91552640f896fd79a8d09e0ed7b8dac7fc43263e26e4203b680c7a287ddc`</sub>

[latest release]: https://github.com/Itamadersomajinc/DroidDesk/releases/latest
[direct-win64]: https://github.com/Itamadersomajinc/DroidDesk/releases/download/v1.0.0/droiddesk-win64-v1.0.0.zip
[direct-win32]: https://github.com/Itamadersomajinc/DroidDesk/releases/download/v1.0.0/droiddesk-win32-v1.0.0.zip
[direct-winarm64]: https://github.com/Itamadersomajinc/DroidDesk/releases/download/v1.0.0/droiddesk-winarm64-v1.0.0.zip

and extract it.


### From a package manager

From [WinGet] (ADB and other dependencies will be installed alongside droiddesk):

```bash
winget install --exact Itamadersomajinc.DroidDesk
```

From [Chocolatey]:

```bash
choco install droiddesk
choco install adb    # if you don't have it yet
```

From [Scoop]:

```bash
scoop install droiddesk
scoop install adb    # if you don't have it yet
```

[WinGet]: https://github.com/microsoft/winget-cli
[Chocolatey]: https://chocolatey.org/
[Scoop]: https://scoop.sh

_See [build.md](build.md) to build and install the app manually._


## Run

_Make sure that your device meets the [prerequisites](/README.md#prerequisites)._

DroidDesk is a command line application: it is mainly intended to be executed from
a terminal with command line arguments.

To open a terminal at the expected location, double-click on
`open_a_terminal_here.bat` in your droiddesk directory, then type your command. For
example, without arguments:

```bash
droiddesk
```

or with arguments (here to disable audio and record to `file.mkv`):

```bash
droiddesk --no-audio --record=file.mkv
```

Documentation for command line arguments is available:
 - `droiddesk --help`
 - on [github](/README.md)

If you plan to always use the same arguments, create a file `myDroidDesk.bat`
(enable [show file extensions] to avoid confusion) containing your command, For
example:

```bash
droiddesk --prefer-text --turn-screen-off --stay-awake
```

Add `--pause-on-exit=if-error` if you want the console to remain open when
droiddesk fails:

```bash
droiddesk --prefer-text --turn-screen-off --stay-awake --pause-on-exit=if-error
```

[show file extensions]: https://www.howtogeek.com/205086/beginner-how-to-make-windows-show-file-extensions/

Then just double-click on that file to run it.

To start droiddesk without opening a terminal, double-click `droiddesk-noconsole.vbs`
(note that errors won't be shown). To pass arguments, edit (a copy of)
`droiddesk-noconsole.vbs` and add the desired arguments.
