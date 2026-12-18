package com.Itamadersomajinc.droiddesk.app.ui.screens

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Cable
import androidx.compose.material.icons.filled.Check
import androidx.compose.material.icons.filled.ContentCopy
import androidx.compose.material.icons.filled.Mic
import androidx.compose.material.icons.filled.PhoneAndroid
import androidx.compose.material.icons.filled.SettingsInputComponent
import androidx.compose.material.icons.filled.TouchApp
import androidx.compose.material.icons.filled.Videocam
import androidx.compose.material.icons.filled.Wifi
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.FilterChipDefaults
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.SegmentedButton
import androidx.compose.material3.SegmentedButtonDefaults
import androidx.compose.material3.SingleChoiceSegmentedButtonRow
import androidx.compose.material3.Slider
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.Itamadersomajinc.droiddesk.app.R
import com.Itamadersomajinc.droiddesk.app.model.AudioCodecOption
import com.Itamadersomajinc.droiddesk.app.model.AudioSourceOption
import com.Itamadersomajinc.droiddesk.app.model.ConnectionMode
import com.Itamadersomajinc.droiddesk.app.model.DroidDeskConfig
import com.Itamadersomajinc.droiddesk.app.model.StreamPreset
import com.Itamadersomajinc.droiddesk.app.model.VideoCodecOption
import com.Itamadersomajinc.droiddesk.app.model.VideoSourceOption
import com.Itamadersomajinc.droiddesk.app.ui.DroidDeskUiState
import com.Itamadersomajinc.droiddesk.app.ui.theme.JetBrainsMonoFontFamily
import com.Itamadersomajinc.droiddesk.app.ui.theme.DroidDeskTealDeep
import kotlin.math.roundToInt

@Composable
fun ConnectScreen(
    state: DroidDeskUiState,
    onSelectPreset: (StreamPreset) -> Unit,
    onSelectConnectionMode: (ConnectionMode) -> Unit,
    onUpdateConfig: ((DroidDeskConfig) -> DroidDeskConfig) -> Unit,
    onToggleCommandFormat: (Boolean) -> Unit,
    onCopyCommand: () -> Unit,
    modifier: Modifier = Modifier
) {
    Box(
        modifier = modifier.fillMaxSize(),
        contentAlignment = Alignment.TopCenter
    ) {
        LazyColumn(
            modifier = Modifier
                .widthIn(max = 720.dp)
                .fillMaxSize(),
            contentPadding = PaddingValues(horizontal = 16.dp, vertical = 16.dp),
            verticalArrangement = Arrangement.spacedBy(16.dp)
        ) {
            item {
                DeviceEndpointCard(state = state)
            }

            item {
                LiveCommandCard(
                    command = state.activeCommand,
                    showServerArgs = state.showServerArgs,
                    onToggleFormat = onToggleCommandFormat,
                    onCopyCommand = onCopyCommand
                )
            }

            item {
                PresetStrip(
                    activePreset = state.activePreset,
                    onSelectPreset = onSelectPreset
                )
            }

            item {
                TransportCard(
                    config = state.config,
                    onSelectMode = onSelectConnectionMode,
                    onUpdateConfig = onUpdateConfig
                )
            }

            item {
                VideoStreamCard(
                    config = state.config,
                    onUpdateConfig = onUpdateConfig
                )
            }

            item {
                AudioStreamCard(
                    config = state.config,
                    onUpdateConfig = onUpdateConfig
                )
            }

            item {
                ControlFlagsCard(
                    config = state.config,
                    onUpdateConfig = onUpdateConfig
                )
            }
        }
    }
}

@Composable
private fun DeviceEndpointCard(state: DroidDeskUiState) {
    val identity = state.deviceIdentity
    val primaryDisplay = state.displays.firstOrNull()

    Card(
        shape = MaterialTheme.shapes.large,
        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline),
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .background(
                    Brush.linearGradient(
                        listOf(
                            DroidDeskTealDeep.copy(alpha = 0.72f),
                            MaterialTheme.colorScheme.surfaceContainer
                        )
                    )
                )
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                Surface(
                    shape = RoundedCornerShape(14.dp),
                    color = MaterialTheme.colorScheme.primaryContainer
                ) {
                    Icon(
                        imageVector = Icons.Filled.PhoneAndroid,
                        contentDescription = null,
                        tint = MaterialTheme.colorScheme.primary,
                        modifier = Modifier
                            .padding(10.dp)
                            .size(24.dp)
                    )
                }
                Column(modifier = Modifier.weight(1f)) {
                    Text(
                        text = if (identity != null) {
                            "${identity.manufacturer} ${identity.model}"
                        } else {
                            "Inspecting Android endpoint..."
                        },
                        style = MaterialTheme.typography.titleLarge,
                        color = MaterialTheme.colorScheme.onSurface
                    )
                    Text(
                        text = if (identity != null) {
                            "Android ${identity.androidRelease} (API ${identity.sdkInt}) • ${identity.primaryAbi}"
                        } else {
                            "Reading device telemetry"
                        },
                        style = MaterialTheme.typography.bodyMedium,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }

            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .horizontalScroll(rememberScrollState()),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                val ipText = identity?.ipAddresses?.firstOrNull() ?: "USB / Localhost"
                TelemetryBadge(label = "IP", value = ipText)
                if (primaryDisplay != null) {
                    TelemetryBadge(
                        label = "DISPLAY",
                        value = "${primaryDisplay.width}x${primaryDisplay.height} @ ${primaryDisplay.refreshRate.roundToInt()}Hz"
                    )
                }
                TelemetryBadge(label = "ENCODERS", value = "${state.encoders.size} ready")
                TelemetryBadge(label = "CAMERAS", value = "${state.cameras.size} detected")
            }
        }
    }
}

@Composable
private fun TelemetryBadge(label: String, value: String) {
    Surface(
        shape = RoundedCornerShape(10.dp),
        color = MaterialTheme.colorScheme.surfaceContainerHigh,
        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant)
    ) {
        Row(
            modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Text(
                text = label,
                style = MaterialTheme.typography.labelMedium,
                color = MaterialTheme.colorScheme.primary
            )
            Text(
                text = value,
                style = MaterialTheme.typography.bodyMedium.copy(fontFamily = JetBrainsMonoFontFamily),
                color = MaterialTheme.colorScheme.onSurface
            )
        }
    }
}

@Composable
private fun LiveCommandCard(
    command: String,
    showServerArgs: Boolean,
    onToggleFormat: (Boolean) -> Unit,
    onCopyCommand: () -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        border = BorderStroke(1.dp, MaterialTheme.colorScheme.primary.copy(alpha = 0.45f)),
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainerLow)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text(
                    text = if (showServerArgs) "DroidDesk Server Process" else "DroidDesk Stream Command",
                    style = MaterialTheme.typography.titleMedium,
                    color = MaterialTheme.colorScheme.primary
                )
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(4.dp)
                ) {
                    FilterChip(
                        selected = !showServerArgs,
                        onClick = { onToggleFormat(false) },
                        label = { Text("CLI") },
                        modifier = Modifier.testTag("cmd_format_cli")
                    )
                    FilterChip(
                        selected = showServerArgs,
                        onClick = { onToggleFormat(true) },
                        label = { Text("Server") },
                        modifier = Modifier.testTag("cmd_format_server")
                    )
                    IconButton(
                        onClick = onCopyCommand,
                        modifier = Modifier.testTag("copy_command_icon_button")
                    ) {
                        Icon(
                            imageVector = Icons.Filled.ContentCopy,
                            contentDescription = stringResource(R.string.cd_copy_command),
                            tint = MaterialTheme.colorScheme.primary
                        )
                    }
                }
            }

            Surface(
                shape = RoundedCornerShape(12.dp),
                color = MaterialTheme.colorScheme.background,
                border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant)
            ) {
                Text(
                    text = command,
                    style = MaterialTheme.typography.bodyMedium.copy(
                        fontFamily = JetBrainsMonoFontFamily,
                        fontSize = 12.sp,
                        lineHeight = 18.sp
                    ),
                    color = MaterialTheme.colorScheme.onBackground,
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(12.dp)
                        .testTag("generated_command_text")
                )
            }

            Button(
                onClick = onCopyCommand,
                modifier = Modifier
                    .fillMaxWidth()
                    .height(48.dp)
                    .testTag("copy_command_button"),
                colors = ButtonDefaults.buttonColors(
                    containerColor = MaterialTheme.colorScheme.primary,
                    contentColor = MaterialTheme.colorScheme.onPrimary
                )
            ) {
                Icon(
                    imageVector = Icons.Filled.ContentCopy,
                    contentDescription = null,
                    modifier = Modifier.size(18.dp)
                )
                Spacer(Modifier.width(8.dp))
                Text("Copy Command", fontWeight = FontWeight.SemiBold)
            }
        }
    }
}

@Composable
private fun PresetStrip(
    activePreset: StreamPreset,
    onSelectPreset: (StreamPreset) -> Unit
) {
    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Text(
            text = "Stream Profiles",
            style = MaterialTheme.typography.titleMedium,
            color = MaterialTheme.colorScheme.onBackground
        )
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .horizontalScroll(rememberScrollState()),
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            StreamPreset.entries.forEach { preset ->
                val selected = preset == activePreset
                FilterChip(
                    selected = selected,
                    onClick = { onSelectPreset(preset) },
                    leadingIcon = if (selected) {
                        {
                            Icon(
                                imageVector = Icons.Filled.Check,
                                contentDescription = null,
                                modifier = Modifier.size(16.dp)
                            )
                        }
                    } else null,
                    label = { Text(preset.label) },
                    colors = FilterChipDefaults.filterChipColors(
                        selectedContainerColor = MaterialTheme.colorScheme.primaryContainer,
                        selectedLabelColor = MaterialTheme.colorScheme.onPrimaryContainer
                    ),
                    modifier = Modifier.testTag("preset_${preset.name.lowercase()}")
                )
            }
        }
    }
}

@Composable
private fun TransportCard(
    config: DroidDeskConfig,
    onSelectMode: (ConnectionMode) -> Unit,
    onUpdateConfig: ((DroidDeskConfig) -> DroidDeskConfig) -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Icon(
                    imageVector = if (config.connectionMode == ConnectionMode.TCPIP) {
                        Icons.Filled.Wifi
                    } else {
                        Icons.Filled.Cable
                    },
                    contentDescription = null,
                    tint = MaterialTheme.colorScheme.secondary
                )
                Text("ADB Transport", style = MaterialTheme.typography.titleMedium)
            }

            SingleChoiceSegmentedButtonRow(modifier = Modifier.fillMaxWidth()) {
                ConnectionMode.entries.forEachIndexed { index, mode ->
                    SegmentedButton(
                        selected = config.connectionMode == mode,
                        onClick = { onSelectMode(mode) },
                        shape = SegmentedButtonDefaults.itemShape(
                            index = index,
                            count = ConnectionMode.entries.size
                        ),
                        modifier = Modifier.testTag("transport_${mode.name.lowercase()}")
                    ) {
                        Text(mode.label)
                    }
                }
            }

            if (config.connectionMode == ConnectionMode.TCPIP) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    OutlinedTextField(
                        value = config.tcpHost,
                        onValueChange = { host -> onUpdateConfig { it.copy(tcpHost = host) } },
                        label = { Text("Device IP") },
                        singleLine = true,
                        modifier = Modifier
                            .weight(2f)
                            .testTag("tcp_host_input")
                    )
                    OutlinedTextField(
                        value = config.tcpPort,
                        onValueChange = { port -> onUpdateConfig { it.copy(tcpPort = port) } },
                        label = { Text("Port") },
                        singleLine = true,
                        modifier = Modifier
                            .weight(1f)
                            .testTag("tcp_port_input")
                    )
                }
                Text(
                    text = "Run `adb tcpip ${config.tcpPort.ifBlank { "5555" }}` over USB once, then launch DroidDesk wirelessly.",
                    style = MaterialTheme.typography.bodyMedium,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            } else {
                Text(
                    text = "Direct USB ADB tunnel — lowest latency with automatic reverse/forward socket fallback.",
                    style = MaterialTheme.typography.bodyMedium,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            }
        }
    }
}

@Composable
private fun VideoStreamCard(
    config: DroidDeskConfig,
    onUpdateConfig: ((DroidDeskConfig) -> DroidDeskConfig) -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Icon(
                        imageVector = Icons.Filled.Videocam,
                        contentDescription = null,
                        tint = MaterialTheme.colorScheme.primary
                    )
                    Text("Video Pipeline", style = MaterialTheme.typography.titleMedium)
                }
                Switch(
                    checked = config.videoEnabled,
                    onCheckedChange = { enabled -> onUpdateConfig { it.copy(videoEnabled = enabled) } },
                    modifier = Modifier.testTag("video_enabled_switch")
                )
            }

            if (config.videoEnabled) {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    VideoSourceOption.entries.forEach { src ->
                        FilterChip(
                            selected = config.videoSource == src,
                            onClick = { onUpdateConfig { it.copy(videoSource = src) } },
                            label = { Text(src.label) },
                            modifier = Modifier.testTag("video_source_${src.cliName}")
                        )
                    }
                }

                Text(
                    text = "Video Codec",
                    style = MaterialTheme.typography.labelLarge,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    VideoCodecOption.entries.forEach { codec ->
                        FilterChip(
                            selected = config.videoCodec == codec,
                            onClick = {
                                onUpdateConfig { it.copy(videoCodec = codec, videoEncoder = "") }
                            },
                            label = { Text(codec.label) },
                            modifier = Modifier.testTag("video_codec_${codec.cliName}")
                        )
                    }
                }

                if (config.videoEncoder.isNotBlank()) {
                    Text(
                        text = "Pinned Encoder: ${config.videoEncoder}",
                        style = MaterialTheme.typography.bodyMedium.copy(fontFamily = JetBrainsMonoFontFamily),
                        color = MaterialTheme.colorScheme.secondary
                    )
                }

                Text(
                    text = "Bitrate: ${config.videoBitRateMbps} Mbps",
                    style = MaterialTheme.typography.labelLarge
                )
                Slider(
                    value = config.videoBitRateMbps.toFloat(),
                    onValueChange = { v -> onUpdateConfig { it.copy(videoBitRateMbps = v.roundToInt()) } },
                    valueRange = 2f..24f,
                    steps = 10,
                    modifier = Modifier.testTag("video_bitrate_slider")
                )

                Text(
                    text = "Max Dimension & FPS Cap",
                    style = MaterialTheme.typography.labelLarge,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                Row(
                    modifier = Modifier.horizontalScroll(rememberScrollState()),
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    listOf(0 to "Native", 1920 to "1920px", 1280 to "1280px", 1024 to "1024px").forEach { (px, label) ->
                        FilterChip(
                            selected = config.maxSize == px && !config.newDisplayEnabled,
                            onClick = {
                                onUpdateConfig { it.copy(maxSize = px, newDisplayEnabled = false) }
                            },
                            label = { Text(label) },
                            modifier = Modifier.testTag("max_size_$px")
                        )
                    }
                }

                Row(
                    modifier = Modifier.horizontalScroll(rememberScrollState()),
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    listOf(0 to "Unlimited FPS", 30 to "30 fps", 60 to "60 fps", 120 to "120 fps").forEach { (fps, label) ->
                        FilterChip(
                            selected = config.maxFps == fps,
                            onClick = { onUpdateConfig { it.copy(maxFps = fps) } },
                            label = { Text(label) },
                            modifier = Modifier.testTag("max_fps_$fps")
                        )
                    }
                }

                if (config.videoSource == VideoSourceOption.DISPLAY) {
                    HorizontalDivider(color = MaterialTheme.colorScheme.outlineVariant)
                    ToggleRow(
                        label = "Create Virtual Display (--new-display)",
                        checked = config.newDisplayEnabled,
                        tag = "virtual_display_switch",
                        onCheckedChange = { enabled ->
                            onUpdateConfig { it.copy(newDisplayEnabled = enabled) }
                        }
                    )
                    if (config.newDisplayEnabled) {
                        OutlinedTextField(
                            value = config.newDisplaySpec,
                            onValueChange = { spec ->
                                onUpdateConfig { it.copy(newDisplaySpec = spec) }
                            },
                            label = { Text("Virtual display spec (WxH/dpi)") },
                            singleLine = true,
                            modifier = Modifier
                                .fillMaxWidth()
                                .testTag("virtual_display_spec_input")
                        )
                    }
                }
            }
        }
    }
}

@Composable
private fun AudioStreamCard(
    config: DroidDeskConfig,
    onUpdateConfig: ((DroidDeskConfig) -> DroidDeskConfig) -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Icon(
                        imageVector = Icons.Filled.Mic,
                        contentDescription = null,
                        tint = MaterialTheme.colorScheme.tertiary
                    )
                    Text("Audio Forwarding", style = MaterialTheme.typography.titleMedium)
                }
                Switch(
                    checked = config.audioEnabled,
                    onCheckedChange = { enabled -> onUpdateConfig { it.copy(audioEnabled = enabled) } },
                    modifier = Modifier.testTag("audio_enabled_switch")
                )
            }

            if (config.audioEnabled) {
                Row(
                    modifier = Modifier.horizontalScroll(rememberScrollState()),
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    AudioSourceOption.entries.forEach { src ->
                        FilterChip(
                            selected = config.audioSource == src,
                            onClick = { onUpdateConfig { it.copy(audioSource = src) } },
                            label = { Text(src.label) },
                            modifier = Modifier.testTag("audio_source_${src.cliName}")
                        )
                    }
                }

                Row(
                    modifier = Modifier.horizontalScroll(rememberScrollState()),
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    AudioCodecOption.entries.forEach { codec ->
                        FilterChip(
                            selected = config.audioCodec == codec,
                            onClick = { onUpdateConfig { it.copy(audioCodec = codec) } },
                            label = { Text(codec.label) },
                            modifier = Modifier.testTag("audio_codec_${codec.cliName}")
                        )
                    }
                }
            }
        }
    }
}

@Composable
private fun ControlFlagsCard(
    config: DroidDeskConfig,
    onUpdateConfig: ((DroidDeskConfig) -> DroidDeskConfig) -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Icon(
                    imageVector = Icons.Filled.TouchApp,
                    contentDescription = null,
                    tint = MaterialTheme.colorScheme.primary
                )
                Text("Device Control & Power", style = MaterialTheme.typography.titleMedium)
            }

            ToggleRow(
                label = "Enable Remote Input Control",
                checked = config.controlEnabled,
                tag = "control_enabled_switch",
                onCheckedChange = { v -> onUpdateConfig { it.copy(controlEnabled = v) } }
            )
            if (config.controlEnabled) {
                ToggleRow(
                    label = "Stay Awake While Mirroring (--stay-awake)",
                    checked = config.stayAwake,
                    tag = "stay_awake_switch",
                    onCheckedChange = { v -> onUpdateConfig { it.copy(stayAwake = v) } }
                )
                ToggleRow(
                    label = "Show Touch Indicators (--show-touches)",
                    checked = config.showTouches,
                    tag = "show_touches_switch",
                    onCheckedChange = { v -> onUpdateConfig { it.copy(showTouches = v) } }
                )
                ToggleRow(
                    label = "Turn Screen Off on Start (--turn-screen-off)",
                    checked = config.turnScreenOff,
                    tag = "turn_screen_off_switch",
                    onCheckedChange = { v -> onUpdateConfig { it.copy(turnScreenOff = v) } }
                )
                ToggleRow(
                    label = "Clipboard Autosync",
                    checked = config.clipboardAutosync,
                    tag = "clipboard_autosync_switch",
                    onCheckedChange = { v -> onUpdateConfig { it.copy(clipboardAutosync = v) } }
                )
            }

            if (config.startAppPackage.isNotBlank()) {
                HorizontalDivider(color = MaterialTheme.colorScheme.outlineVariant)
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Row(
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(8.dp),
                        modifier = Modifier.weight(1f)
                    ) {
                        Icon(
                            imageVector = Icons.Filled.SettingsInputComponent,
                            contentDescription = null,
                            tint = MaterialTheme.colorScheme.secondary
                        )
                        Text(
                            text = "--start-app=${config.startAppPackage}",
                            style = MaterialTheme.typography.bodyMedium.copy(fontFamily = JetBrainsMonoFontFamily)
                        )
                    }
                    FilterChip(
                        selected = false,
                        onClick = { onUpdateConfig { it.copy(startAppPackage = "") } },
                        label = { Text("Clear") },
                        modifier = Modifier.testTag("clear_start_app_chip")
                    )
                }
            }
        }
    }
}

@Composable
private fun ToggleRow(
    label: String,
    checked: Boolean,
    tag: String,
    onCheckedChange: (Boolean) -> Unit
) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(
            text = label,
            style = MaterialTheme.typography.bodyLarge,
            modifier = Modifier
                .weight(1f)
                .padding(end = 12.dp)
        )
        Switch(
            checked = checked,
            onCheckedChange = onCheckedChange,
            modifier = Modifier.testTag(tag)
        )
    }
}
