package com.Itamadersomajinc.droiddesk.app.model

enum class ConnectionMode(val label: String) {
    USB("USB Cable"),
    TCPIP("Wireless TCP/IP")
}

enum class VideoSourceOption(val cliName: String, val label: String) {
    DISPLAY("display", "Display"),
    CAMERA("camera", "Camera")
}

enum class VideoCodecOption(val cliName: String, val mimeType: String, val label: String) {
    H264("h264", "video/avc", "H.264 (AVC)"),
    H265("h265", "video/hevc", "H.265 (HEVC)"),
    AV1("av1", "video/av01", "AV1")
}

enum class AudioSourceOption(val cliName: String, val label: String) {
    OUTPUT("output", "Device Output"),
    PLAYBACK("playback", "Playback (Dup)"),
    MIC("mic", "Microphone")
}

enum class AudioCodecOption(val cliName: String, val mimeType: String, val label: String) {
    OPUS("opus", "audio/opus", "Opus"),
    AAC("aac", "audio/mp4a-latm", "AAC"),
    FLAC("flac", "audio/flac", "FLAC"),
    RAW("raw", "audio/raw", "PCM Raw")
}

enum class StreamPreset(val label: String, val subtitle: String) {
    BALANCED("Balanced", "1080p • 8 Mbps • H.264"),
    LOW_LATENCY("60fps Crisp", "1280px • 12 Mbps • 60fps"),
    HIGH_QUALITY("Studio HEVC", "Native • 16 Mbps • H.265"),
    AUDIO_ONLY("Audio Only", "No video • Opus output"),
    VIRTUAL_DISPLAY("Virtual Screen", "1920x1080 virtual display"),
    CAMERA_MIRROR("Camera Webcam", "Back/Front camera stream")
}

data class DroidDeskConfig(
    val connectionMode: ConnectionMode = ConnectionMode.TCPIP,
    val tcpHost: String = "127.0.0.1",
    val tcpPort: String = "5555",
    val videoEnabled: Boolean = true,
    val videoSource: VideoSourceOption = VideoSourceOption.DISPLAY,
    val videoCodec: VideoCodecOption = VideoCodecOption.H264,
    val videoEncoder: String = "",
    val displayId: Int = 0,
    val cameraId: String = "",
    val maxSize: Int = 1920,
    val videoBitRateMbps: Int = 8,
    val maxFps: Int = 60,
    val audioEnabled: Boolean = true,
    val audioSource: AudioSourceOption = AudioSourceOption.OUTPUT,
    val audioCodec: AudioCodecOption = AudioCodecOption.OPUS,
    val audioBitRateKbps: Int = 128,
    val controlEnabled: Boolean = true,
    val stayAwake: Boolean = true,
    val showTouches: Boolean = false,
    val turnScreenOff: Boolean = false,
    val powerOffOnClose: Boolean = false,
    val clipboardAutosync: Boolean = true,
    val newDisplayEnabled: Boolean = false,
    val newDisplaySpec: String = "1920x1080/240",
    val startAppPackage: String = ""
) {
    fun buildDesktopCliCommand(): String {
        val parts = mutableListOf("droiddesk")

        if (connectionMode == ConnectionMode.TCPIP && tcpHost.isNotBlank()) {
            val cleanPort = tcpPort.trim().ifEmpty { "5555" }
            parts += "--tcpip=${tcpHost.trim()}:$cleanPort"
        }

        if (!videoEnabled) {
            parts += "--no-video"
        } else {
            if (videoSource == VideoSourceOption.CAMERA) {
                parts += "--video-source=camera"
                if (cameraId.isNotBlank()) {
                    parts += "--camera-id=$cameraId"
                }
            } else {
                if (newDisplayEnabled) {
                    parts += if (newDisplaySpec.isBlank()) "--new-display" else "--new-display=${newDisplaySpec.trim()}"
                } else if (displayId != 0) {
                    parts += "--display-id=$displayId"
                }
            }

            if (videoCodec != VideoCodecOption.H264) {
                parts += "--video-codec=${videoCodec.cliName}"
            }
            if (videoEncoder.isNotBlank()) {
                parts += "--video-encoder=$videoEncoder"
            }
            if (maxSize > 0 && !newDisplayEnabled) {
                parts += "--max-size=$maxSize"
            }
            if (videoBitRateMbps != 8) {
                parts += "--video-bit-rate=${videoBitRateMbps}M"
            }
            if (maxFps > 0) {
                parts += "--max-fps=$maxFps"
            }
        }

        if (!audioEnabled) {
            parts += "--no-audio"
        } else {
            if (audioSource != AudioSourceOption.OUTPUT) {
                if (audioSource == AudioSourceOption.PLAYBACK) {
                    parts += "--audio-source=playback"
                    parts += "--audio-dup"
                } else {
                    parts += "--audio-source=${audioSource.cliName}"
                }
            }
            if (audioCodec != AudioCodecOption.OPUS) {
                parts += "--audio-codec=${audioCodec.cliName}"
            }
            if (audioBitRateKbps != 128 && audioCodec != AudioCodecOption.RAW && audioCodec != AudioCodecOption.FLAC) {
                parts += "--audio-bit-rate=${audioBitRateKbps}K"
            }
        }

        if (!controlEnabled) {
            parts += "--no-control"
        } else {
            if (stayAwake) parts += "--stay-awake"
            if (showTouches) parts += "--show-touches"
            if (turnScreenOff) parts += "--turn-screen-off"
            if (powerOffOnClose) parts += "--power-off-on-close"
            if (!clipboardAutosync) parts += "--no-clipboard-autosync"
        }

        if (startAppPackage.isNotBlank()) {
            parts += "--start-app=${startAppPackage.trim()}"
        }

        return parts.joinToString(" ")
    }

    fun buildServerArgsCommand(serverVersion: String = "1.0.0"): String {
        val args = mutableListOf(
            "adb shell CLASSPATH=/data/local/tmp/droiddesk-server app_process / com.Itamadersomajinc.droiddesk.Server $serverVersion"
        )
        args += "video=$videoEnabled"
        args += "audio=$audioEnabled"
        args += "control=$controlEnabled"
        if (videoEnabled) {
            args += "video_source=${videoSource.cliName}"
            args += "video_codec=${videoCodec.cliName}"
            args += "video_bit_rate=${videoBitRateMbps * 1_000_000}"
            if (maxSize > 0 && !newDisplayEnabled) args += "max_size=$maxSize"
            if (maxFps > 0) args += "max_fps=$maxFps"
            if (videoEncoder.isNotBlank()) args += "video_encoder=$videoEncoder"
            if (videoSource == VideoSourceOption.CAMERA && cameraId.isNotBlank()) {
                args += "camera_id=$cameraId"
            } else if (newDisplayEnabled) {
                args += "new_display=${newDisplaySpec.trim()}"
            } else if (displayId != 0) {
                args += "display_id=$displayId"
            }
        }
        if (audioEnabled) {
            args += "audio_source=${if (audioSource == AudioSourceOption.PLAYBACK) "playback" else audioSource.cliName}"
            if (audioSource == AudioSourceOption.PLAYBACK) args += "audio_dup=true"
            args += "audio_codec=${audioCodec.cliName}"
            args += "audio_bit_rate=${audioBitRateKbps * 1000}"
        }
        if (controlEnabled) {
            if (stayAwake) args += "stay_awake=true"
            if (showTouches) args += "show_touches=true"
            if (powerOffOnClose) args += "power_off_on_close=true"
            if (!clipboardAutosync) args += "clipboard_autosync=false"
        }
        return args.joinToString(" ")
    }
}

data class DeviceIdentity(
    val manufacturer: String,
    val brand: String,
    val model: String,
    val androidRelease: String,
    val sdkInt: Int,
    val primaryAbi: String,
    val ipAddresses: List<String>
)

data class DisplaySummary(
    val displayId: Int,
    val name: String,
    val width: Int,
    val height: Int,
    val refreshRate: Float,
    val densityDpi: Int,
    val stateLabel: String
)

data class CodecEncoderInfo(
    val codecName: String,
    val isVideo: Boolean,
    val encoderName: String,
    val accelerationType: String,
    val isVendor: Boolean,
    val isAlias: Boolean,
    val canonicalName: String?
)

data class CameraSummary(
    val id: String,
    val facing: String,
    val sensorSize: String,
    val fpsRanges: String,
    val zoomRange: String?,
    val videoSizes: List<String>
)

data class InstalledAppSummary(
    val label: String,
    val packageName: String,
    val isSystem: Boolean
)

data class ShortcutSpec(
    val action: String,
    val shortcut: String,
    val category: String
)

data class ControlProtocolSpec(
    val typeId: Int,
    val constantName: String,
    val summary: String
)

object DroidDeskReferenceData {
    val shortcuts = listOf(
        ShortcutSpec("Switch fullscreen mode", "MOD + f | F11", "Window"),
        ShortcutSpec("Resize window 1:1 (pixel-perfect)", "MOD + g", "Window"),
        ShortcutSpec("Remove black borders", "MOD + w | Double-left-click", "Window"),
        ShortcutSpec("Rotate display left / right", "MOD + ← / →", "Window"),
        ShortcutSpec("Pause / Unpause display", "MOD + z / MOD + Shift + z", "Video"),
        ShortcutSpec("Reset video capture & encoder", "MOD + Shift + r", "Video"),
        ShortcutSpec("Click HOME / BACK / APP_SWITCH", "MOD + h / b / s", "Navigation"),
        ShortcutSpec("Turn device screen off (keep mirroring)", "MOD + o", "Power"),
        ShortcutSpec("Turn device screen on", "MOD + Shift + o", "Power"),
        ShortcutSpec("Rotate device screen", "MOD + r", "Device"),
        ShortcutSpec("Expand notifications / settings", "MOD + n / MOD + n + n", "Panels"),
        ShortcutSpec("Collapse panels", "MOD + Shift + n", "Panels"),
        ShortcutSpec("Copy / Cut / Sync & Paste clipboard", "MOD + c / x / v", "Clipboard"),
        ShortcutSpec("Toggle camera torch (camera mode)", "MOD + t / Shift + t", "Camera"),
        ShortcutSpec("Pinch-to-zoom & rotate", "Ctrl + click-and-move", "Touch"),
        ShortcutSpec("Install APK via drag & drop", "Drop .apk onto window", "Files")
    )

    val controlMessages = listOf(
        ControlProtocolSpec(0, "TYPE_INJECT_KEYCODE", "Injects Android KeyEvent (down/up, repeat, metaState)"),
        ControlProtocolSpec(1, "TYPE_INJECT_TEXT", "Injects UTF-8 text or key composition sequence"),
        ControlProtocolSpec(2, "TYPE_INJECT_TOUCH_EVENT", "Injects MotionEvent pointer position & pressure"),
        ControlProtocolSpec(3, "TYPE_INJECT_SCROLL_EVENT", "Injects smooth horizontal/vertical scroll deltas"),
        ControlProtocolSpec(4, "TYPE_BACK_OR_SCREEN_ON", "Sends BACK if awake, or wakes screen if off"),
        ControlProtocolSpec(5, "TYPE_EXPAND_NOTIFICATION_PANEL", "Expands Android status bar notifications"),
        ControlProtocolSpec(6, "TYPE_EXPAND_SETTINGS_PANEL", "Expands Quick Settings panel"),
        ControlProtocolSpec(7, "TYPE_COLLAPSE_PANELS", "Collapses open notification/settings shade"),
        ControlProtocolSpec(8, "TYPE_GET_CLIPBOARD", "Reads device clipboard (with optional copy/cut)"),
        ControlProtocolSpec(9, "TYPE_SET_CLIPBOARD", "Writes host clipboard to Android & optionally pastes"),
        ControlProtocolSpec(10, "TYPE_SET_DISPLAY_POWER", "Toggles physical display power mode"),
        ControlProtocolSpec(11, "TYPE_ROTATE_DEVICE", "Toggles portrait/landscape orientation"),
        ControlProtocolSpec(12, "TYPE_UHID_CREATE", "Registers virtual USB-HID keyboard/mouse/gamepad"),
        ControlProtocolSpec(16, "TYPE_START_APP", "Launches app by package name on target display"),
        ControlProtocolSpec(17, "TYPE_RESET_VIDEO", "Resets SurfaceEncoder pipeline on demand"),
        ControlProtocolSpec(21, "TYPE_RESIZE_DISPLAY", "Resizes virtual display dynamically")
    )
}
