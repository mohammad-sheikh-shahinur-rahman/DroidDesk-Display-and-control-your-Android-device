# OTG

By default, _DroidDesk_ injects input events at the Android API level. As an
alternative, it is possible to send HID events, so that droiddesk behaves as if it
was a [physical keyboard] and/or a [physical mouse] connected to the Android
device (see [keyboard](keyboard.md) and [mouse](mouse.md)).

[physical keyboard]: keyboard.md#physical-keyboard-simulation
[physical mouse]: mouse.md#physical-mouse-simulation

A special mode (OTG) allows to control the device using AOA
[keyboard](keyboard.md#aoa), [mouse](mouse.md#aoa) and
[gamepad](gamepad.md#aoa), without using _adb_ at all (so USB debugging is not
necessary). In this mode, video and audio are disabled, and `--keyboard=aoa` and
`--mouse=aoa` are implicitly set. However, gamepads are disabled by default, so
`--gamepad=aoa` (or `-G` in OTG mode) must be explicitly set.

Therefore, it is possible to run _DroidDesk_ with only physical keyboard, mouse and
gamepad simulation, as if the computer keyboard, mouse and gamepads were plugged
directly to the device via an OTG cable.

To enable OTG mode:

```bash
droiddesk --otg
# Pass the serial if several USB devices are available
droiddesk --otg -s 0123456789abcdef
```

The serial may also be provided via the environment variable `ANDROID_SERIAL`
(see [connection](connection.md#selection)).

It is possible to disable keyboard or mouse:

```bash
droiddesk --otg --keyboard=disabled
droiddesk --otg --mouse=disabled
```

and to enable gamepads:

```bash
droiddesk --otg --gamepad=aoa
droiddesk --otg -G  # short version
```

It only works if the device is connected over USB.

## OTG issues on Windows

See [FAQ](/FAQ.md#otg-issues-on-windows).


## Control only

Note that the purpose of OTG is to control the device without USB debugging
(adb).

If you want to solely control the device without mirroring while USB debugging
is enabled, then OTG mode is not necessary.

Instead, disable video and audio, and select UHID (or AOA):

```bash
droiddesk --no-video --no-audio --keyboard=uhid --mouse=uhid --gamepad=uhid
droiddesk --no-video --no-audio -KMG  # short version
droiddesk --no-video --no-audio --keyboard=aoa --mouse=aoa --gamepad=aoa
```

One benefit of UHID is that it also works wirelessly.
