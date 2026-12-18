package com.Itamadersomajinc.droiddesk.app.ui

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.Itamadersomajinc.droiddesk.app.BuildConfig
import com.Itamadersomajinc.droiddesk.app.data.DeviceInspector
import com.Itamadersomajinc.droiddesk.app.model.AudioCodecOption
import com.Itamadersomajinc.droiddesk.app.model.AudioSourceOption
import com.Itamadersomajinc.droiddesk.app.model.CameraSummary
import com.Itamadersomajinc.droiddesk.app.model.CodecEncoderInfo
import com.Itamadersomajinc.droiddesk.app.model.ConnectionMode
import com.Itamadersomajinc.droiddesk.app.model.DeviceIdentity
import com.Itamadersomajinc.droiddesk.app.model.DisplaySummary
import com.Itamadersomajinc.droiddesk.app.model.InstalledAppSummary
import com.Itamadersomajinc.droiddesk.app.model.DroidDeskConfig
import com.Itamadersomajinc.droiddesk.app.model.StreamPreset
import com.Itamadersomajinc.droiddesk.app.model.VideoCodecOption
import com.Itamadersomajinc.droiddesk.app.model.VideoSourceOption
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch

enum class InspectCategory(val label: String) {
    ENCODERS("Encoders"),
    DISPLAYS("Displays"),
    CAMERAS("Cameras"),
    APPS("Apps")
}

data class DroidDeskUiState(
    val isScanning: Boolean = true,
    val deviceIdentity: DeviceIdentity? = null,
    val displays: List<DisplaySummary> = emptyList(),
    val encoders: List<CodecEncoderInfo> = emptyList(),
    val cameras: List<CameraSummary> = emptyList(),
    val installedApps: List<InstalledAppSummary> = emptyList(),
    val activePreset: StreamPreset = StreamPreset.BALANCED,
    val config: DroidDeskConfig = DroidDeskConfig(),
    val showServerArgs: Boolean = false,
    val inspectCategory: InspectCategory = InspectCategory.ENCODERS,
    val inspectSearch: String = "",
    val shortcutSearch: String = "",
    val clipboardBuffer: String = "",
    val statusBanner: String? = null
) {
    val activeCommand: String
        get() = if (showServerArgs) {
            config.buildServerArgsCommand(BuildConfig.VERSION_NAME)
        } else {
            config.buildDesktopCliCommand()
        }
}

class DroidDeskViewModel(application: Application) : AndroidViewModel(application) {

    private val _uiState = MutableStateFlow(DroidDeskUiState())
    val uiState: StateFlow<DroidDeskUiState> = _uiState.asStateFlow()

    init {
        refreshDiagnostics()
        refreshClipboard()
    }

    fun refreshDiagnostics() {
        val context = getApplication<Application>()
        _uiState.update { it.copy(isScanning = true) }
        viewModelScope.launch(Dispatchers.Default) {
            val identity = DeviceInspector.inspectDeviceIdentity()
            val displays = DeviceInspector.inspectDisplays(context)
            val encoders = DeviceInspector.inspectEncoders()
            val cameras = DeviceInspector.inspectCameras(context)
            val apps = DeviceInspector.inspectLaunchableApps(context)
            val defaultIp = identity.ipAddresses.firstOrNull() ?: "127.0.0.1"
            _uiState.update { current ->
                val updatedHost = if (current.config.tcpHost == "127.0.0.1") {
                    defaultIp
                } else {
                    current.config.tcpHost
                }
                val updatedCamera = if (current.config.cameraId.isBlank()) {
                    cameras.firstOrNull()?.id.orEmpty()
                } else {
                    current.config.cameraId
                }
                current.copy(
                    isScanning = false,
                    deviceIdentity = identity,
                    displays = displays,
                    encoders = encoders,
                    cameras = cameras,
                    installedApps = apps,
                    config = current.config.copy(
                        tcpHost = updatedHost,
                        cameraId = updatedCamera
                    )
                )
            }
        }
    }

    fun applyPreset(preset: StreamPreset) {
        _uiState.update { state ->
            val base = state.config
            val firstCam = state.cameras.firstOrNull()?.id.orEmpty()
            val next = when (preset) {
                StreamPreset.BALANCED -> base.copy(
                    videoEnabled = true,
                    videoSource = VideoSourceOption.DISPLAY,
                    videoCodec = VideoCodecOption.H264,
                    videoEncoder = "",
                    maxSize = 1920,
                    videoBitRateMbps = 8,
                    maxFps = 60,
                    audioEnabled = true,
                    audioCodec = AudioCodecOption.OPUS,
                    newDisplayEnabled = false
                )
                StreamPreset.LOW_LATENCY -> base.copy(
                    videoEnabled = true,
                    videoSource = VideoSourceOption.DISPLAY,
                    videoCodec = VideoCodecOption.H264,
                    maxSize = 1280,
                    videoBitRateMbps = 12,
                    maxFps = 60,
                    audioEnabled = true,
                    newDisplayEnabled = false
                )
                StreamPreset.HIGH_QUALITY -> base.copy(
                    videoEnabled = true,
                    videoSource = VideoSourceOption.DISPLAY,
                    videoCodec = VideoCodecOption.H265,
                    videoEncoder = "",
                    maxSize = 0,
                    videoBitRateMbps = 16,
                    maxFps = 60,
                    audioEnabled = true,
                    newDisplayEnabled = false
                )
                StreamPreset.AUDIO_ONLY -> base.copy(
                    videoEnabled = false,
                    audioEnabled = true,
                    audioSource = AudioSourceOption.OUTPUT,
                    audioCodec = AudioCodecOption.OPUS
                )
                StreamPreset.VIRTUAL_DISPLAY -> base.copy(
                    videoEnabled = true,
                    videoSource = VideoSourceOption.DISPLAY,
                    newDisplayEnabled = true,
                    newDisplaySpec = "1920x1080/240",
                    audioEnabled = true
                )
                StreamPreset.CAMERA_MIRROR -> base.copy(
                    videoEnabled = true,
                    videoSource = VideoSourceOption.CAMERA,
                    cameraId = base.cameraId.ifBlank { firstCam },
                    newDisplayEnabled = false,
                    audioEnabled = false
                )
            }
            state.copy(activePreset = preset, config = next)
        }
    }

    fun updateConfig(transform: (DroidDeskConfig) -> DroidDeskConfig) {
        _uiState.update { it.copy(config = transform(it.config)) }
    }

    fun toggleCommandFormat(serverArgs: Boolean) {
        _uiState.update { it.copy(showServerArgs = serverArgs) }
    }

    fun selectConnectionMode(mode: ConnectionMode) {
        updateConfig { it.copy(connectionMode = mode) }
    }

    fun selectInspectCategory(category: InspectCategory) {
        _uiState.update { it.copy(inspectCategory = category, inspectSearch = "") }
    }

    fun updateInspectSearch(query: String) {
        _uiState.update { it.copy(inspectSearch = query) }
    }

    fun updateShortcutSearch(query: String) {
        _uiState.update { it.copy(shortcutSearch = query) }
    }

    fun selectEncoderForStream(encoder: CodecEncoderInfo) {
        if (encoder.isVideo) {
            val codec = VideoCodecOption.entries.firstOrNull { it.cliName == encoder.codecName }
                ?: VideoCodecOption.H264
            updateConfig {
                it.copy(
                    videoEnabled = true,
                    videoCodec = codec,
                    videoEncoder = encoder.encoderName
                )
            }
            setStatus("Selected video encoder ${encoder.encoderName}")
        } else {
            val codec = AudioCodecOption.entries.firstOrNull { it.cliName == encoder.codecName }
                ?: AudioCodecOption.OPUS
            updateConfig {
                it.copy(
                    audioEnabled = true,
                    audioCodec = codec
                )
            }
            setStatus("Selected audio codec ${codec.label}")
        }
    }

    fun selectDisplayForStream(displayId: Int) {
        updateConfig {
            it.copy(
                videoEnabled = true,
                videoSource = VideoSourceOption.DISPLAY,
                newDisplayEnabled = false,
                displayId = displayId
            )
        }
        setStatus("Targeting display #$displayId")
    }

    fun selectCameraForStream(cameraId: String) {
        updateConfig {
            it.copy(
                videoEnabled = true,
                videoSource = VideoSourceOption.CAMERA,
                cameraId = cameraId
            )
        }
        setStatus("Targeting camera #$cameraId")
    }

    fun selectStartApp(packageName: String) {
        updateConfig { it.copy(startAppPackage = packageName) }
        setStatus("Added --start-app=$packageName")
    }

    fun copyActiveCommand() {
        val context = getApplication<Application>()
        val cmd = _uiState.value.activeCommand
        if (DeviceInspector.writeClipboard(context, "droiddesk_command", cmd)) {
            _uiState.update { it.copy(clipboardBuffer = cmd) }
            setStatus("Copied command to clipboard")
        }
    }

    fun refreshClipboard() {
        val context = getApplication<Application>()
        val text = DeviceInspector.readClipboard(context)
        _uiState.update { it.copy(clipboardBuffer = text) }
    }

    fun updateClipboardBuffer(text: String) {
        _uiState.update { it.copy(clipboardBuffer = text) }
    }

    fun pushClipboardToSystem() {
        val context = getApplication<Application>()
        val text = _uiState.value.clipboardBuffer
        if (DeviceInspector.writeClipboard(context, "droiddesk_sync", text)) {
            setStatus("Synced text to Android clipboard")
        }
    }

    fun launchInstalledApp(packageName: String) {
        val context = getApplication<Application>()
        val launched = DeviceInspector.launchApp(context, packageName)
        setStatus(if (launched) "Launched $packageName" else "Unable to launch $packageName")
    }

    fun clearStatusBanner() {
        _uiState.update { it.copy(statusBanner = null) }
    }

    private fun setStatus(message: String) {
        _uiState.update { it.copy(statusBanner = message) }
    }
}
