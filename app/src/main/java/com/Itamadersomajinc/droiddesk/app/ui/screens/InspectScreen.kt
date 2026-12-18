package com.Itamadersomajinc.droiddesk.app.ui.screens

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.OpenInNew
import androidx.compose.material.icons.filled.CameraAlt
import androidx.compose.material.icons.filled.CheckCircle
import androidx.compose.material.icons.filled.DesktopWindows
import androidx.compose.material.icons.filled.Memory
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material.icons.filled.Search
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import com.Itamadersomajinc.droiddesk.app.R
import com.Itamadersomajinc.droiddesk.app.model.CameraSummary
import com.Itamadersomajinc.droiddesk.app.model.CodecEncoderInfo
import com.Itamadersomajinc.droiddesk.app.model.DisplaySummary
import com.Itamadersomajinc.droiddesk.app.model.InstalledAppSummary
import com.Itamadersomajinc.droiddesk.app.ui.InspectCategory
import com.Itamadersomajinc.droiddesk.app.ui.DroidDeskUiState
import com.Itamadersomajinc.droiddesk.app.ui.theme.JetBrainsMonoFontFamily
import kotlin.math.roundToInt

@Composable
fun InspectScreen(
    state: DroidDeskUiState,
    onSelectCategory: (InspectCategory) -> Unit,
    onSearchChange: (String) -> Unit,
    onRefresh: () -> Unit,
    onSelectEncoder: (CodecEncoderInfo) -> Unit,
    onSelectDisplay: (Int) -> Unit,
    onSelectCamera: (String) -> Unit,
    onSelectStartApp: (String) -> Unit,
    onLaunchApp: (String) -> Unit,
    modifier: Modifier = Modifier
) {
    val query = state.inspectSearch.trim().lowercase()

    Box(
        modifier = modifier.fillMaxSize(),
        contentAlignment = Alignment.TopCenter
    ) {
        Column(
            modifier = Modifier
                .widthIn(max = 720.dp)
                .fillMaxSize()
        ) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(start = 16.dp, end = 8.dp, top = 12.dp),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text(
                    text = "Hardware & App Inspector",
                    style = MaterialTheme.typography.titleLarge
                )
                IconButton(
                    onClick = onRefresh,
                    modifier = Modifier.testTag("refresh_inspector_button")
                ) {
                    Icon(
                        imageVector = Icons.Filled.Refresh,
                        contentDescription = stringResource(R.string.cd_refresh_hardware),
                        tint = MaterialTheme.colorScheme.primary
                    )
                }
            }

            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .horizontalScroll(rememberScrollState())
                    .padding(horizontal = 16.dp, vertical = 8.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                InspectCategory.entries.forEach { category ->
                    val count = when (category) {
                        InspectCategory.ENCODERS -> state.encoders.size
                        InspectCategory.DISPLAYS -> state.displays.size
                        InspectCategory.CAMERAS -> state.cameras.size
                        InspectCategory.APPS -> state.installedApps.size
                    }
                    FilterChip(
                        selected = state.inspectCategory == category,
                        onClick = { onSelectCategory(category) },
                        label = { Text("${category.label} ($count)") },
                        modifier = Modifier.testTag("inspect_tab_${category.name.lowercase()}")
                    )
                }
            }

            OutlinedTextField(
                value = state.inspectSearch,
                onValueChange = onSearchChange,
                leadingIcon = {
                    Icon(imageVector = Icons.Filled.Search, contentDescription = null)
                },
                placeholder = { Text("Filter ${state.inspectCategory.label.lowercase()}...") },
                singleLine = true,
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = 16.dp, vertical = 4.dp)
                    .testTag("inspect_search_input")
            )

            if (state.isScanning) {
                Box(
                    modifier = Modifier.fillMaxSize(),
                    contentAlignment = Alignment.Center
                ) {
                    CircularProgressIndicator()
                }
            } else {
                LazyColumn(
                    modifier = Modifier.fillMaxSize(),
                    contentPadding = PaddingValues(16.dp),
                    verticalArrangement = Arrangement.spacedBy(12.dp)
                ) {
                    when (state.inspectCategory) {
                        InspectCategory.ENCODERS -> {
                            val filtered = state.encoders.filter {
                                query.isEmpty() ||
                                    it.encoderName.lowercase().contains(query) ||
                                    it.codecName.lowercase().contains(query) ||
                                    it.accelerationType.lowercase().contains(query)
                            }
                            if (filtered.isEmpty()) {
                                item { EmptyInspectorHint("No encoders match \"$query\"") }
                            } else {
                                items(filtered, key = { "${it.codecName}:${it.encoderName}" }) { enc ->
                                    EncoderCard(
                                        encoder = enc,
                                        isPinned = state.config.videoEncoder == enc.encoderName,
                                        onUse = { onSelectEncoder(enc) }
                                    )
                                }
                            }
                        }

                        InspectCategory.DISPLAYS -> {
                            val filtered = state.displays.filter {
                                query.isEmpty() ||
                                    it.name.lowercase().contains(query) ||
                                    it.displayId.toString().contains(query)
                            }
                            if (filtered.isEmpty()) {
                                item { EmptyInspectorHint("No displays detected") }
                            } else {
                                items(filtered, key = { it.displayId }) { disp ->
                                    DisplayCard(
                                        display = disp,
                                        isSelected = !state.config.newDisplayEnabled &&
                                            state.config.displayId == disp.displayId,
                                        onUse = { onSelectDisplay(disp.displayId) }
                                    )
                                }
                            }
                        }

                        InspectCategory.CAMERAS -> {
                            val filtered = state.cameras.filter {
                                query.isEmpty() ||
                                    it.id.lowercase().contains(query) ||
                                    it.facing.lowercase().contains(query)
                            }
                            if (filtered.isEmpty()) {
                                item { EmptyInspectorHint("No backward-compatible cameras reported") }
                            } else {
                                items(filtered, key = { it.id }) { cam ->
                                    CameraCard(
                                        camera = cam,
                                        isSelected = state.config.cameraId == cam.id,
                                        onUse = { onSelectCamera(cam.id) }
                                    )
                                }
                            }
                        }

                        InspectCategory.APPS -> {
                            val filtered = state.installedApps.filter {
                                query.isEmpty() ||
                                    it.label.lowercase().contains(query) ||
                                    it.packageName.lowercase().contains(query)
                            }
                            if (filtered.isEmpty()) {
                                item { EmptyInspectorHint("No launchable apps match \"$query\"") }
                            } else {
                                items(filtered, key = { it.packageName }) { app ->
                                    AppCard(
                                        app = app,
                                        isPinned = state.config.startAppPackage == app.packageName,
                                        onPin = { onSelectStartApp(app.packageName) },
                                        onLaunch = { onLaunchApp(app.packageName) }
                                    )
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun EncoderCard(
    encoder: CodecEncoderInfo,
    isPinned: Boolean,
    onUse: () -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        border = BorderStroke(
            1.dp,
            if (isPinned) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.outlineVariant
        ),
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(14.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Icon(
                imageVector = Icons.Filled.Memory,
                contentDescription = null,
                tint = if (encoder.accelerationType == "hw") {
                    MaterialTheme.colorScheme.primary
                } else {
                    MaterialTheme.colorScheme.secondary
                }
            )
            Column(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(4.dp)
            ) {
                Text(
                    text = encoder.encoderName,
                    style = MaterialTheme.typography.bodyLarge.copy(fontFamily = JetBrainsMonoFontFamily)
                )
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    TagBadge("--${if (encoder.isVideo) "video" else "audio"}-codec=${encoder.codecName}")
                    TagBadge(encoder.accelerationType.uppercase())
                    if (encoder.isVendor) TagBadge("VENDOR")
                }
            }
            OutlinedButton(
                onClick = onUse,
                modifier = Modifier.testTag("use_encoder_${encoder.encoderName}")
            ) {
                if (isPinned) {
                    Icon(
                        imageVector = Icons.Filled.CheckCircle,
                        contentDescription = null,
                        modifier = Modifier.padding(end = 4.dp)
                    )
                }
                Text(if (isPinned) "Active" else "Use")
            }
        }
    }
}

@Composable
private fun DisplayCard(
    display: DisplaySummary,
    isSelected: Boolean,
    onUse: () -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        border = BorderStroke(
            1.dp,
            if (isSelected) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.outlineVariant
        ),
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(14.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Icon(
                imageVector = Icons.Filled.DesktopWindows,
                contentDescription = null,
                tint = MaterialTheme.colorScheme.primary
            )
            Column(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(4.dp)
            ) {
                Text(
                    text = "--display-id=${display.displayId} • ${display.name}",
                    style = MaterialTheme.typography.titleMedium
                )
                Text(
                    text = "${display.width}x${display.height} • ${display.densityDpi}dpi • ${display.refreshRate.roundToInt()}Hz • ${display.stateLabel}",
                    style = MaterialTheme.typography.bodyMedium.copy(fontFamily = JetBrainsMonoFontFamily),
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            }
            OutlinedButton(
                onClick = onUse,
                modifier = Modifier.testTag("use_display_${display.displayId}")
            ) {
                Text(if (isSelected) "Active" else "Target")
            }
        }
    }
}

@Composable
private fun CameraCard(
    camera: CameraSummary,
    isSelected: Boolean,
    onUse: () -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        border = BorderStroke(
            1.dp,
            if (isSelected) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.outlineVariant
        ),
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(14.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                Icon(
                    imageVector = Icons.Filled.CameraAlt,
                    contentDescription = null,
                    tint = MaterialTheme.colorScheme.secondary
                )
                Column(modifier = Modifier.weight(1f)) {
                    Text(
                        text = "--camera-id=${camera.id} (${camera.facing})",
                        style = MaterialTheme.typography.titleMedium
                    )
                    Text(
                        text = "Sensor ${camera.sensorSize} • fps=${camera.fpsRanges}" +
                            (camera.zoomRange?.let { " • zoom=$it" } ?: ""),
                        style = MaterialTheme.typography.bodyMedium,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
                OutlinedButton(
                    onClick = onUse,
                    modifier = Modifier.testTag("use_camera_${camera.id}")
                ) {
                    Text(if (isSelected) "Selected" else "Mirror")
                }
            }
            if (camera.videoSizes.isNotEmpty()) {
                Text(
                    text = "Codec sizes: ${camera.videoSizes.joinToString(", ")}",
                    style = MaterialTheme.typography.bodyMedium.copy(fontFamily = JetBrainsMonoFontFamily),
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            }
        }
    }
}

@Composable
private fun AppCard(
    app: InstalledAppSummary,
    isPinned: Boolean,
    onPin: () -> Unit,
    onLaunch: () -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        border = BorderStroke(
            1.dp,
            if (isPinned) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.outlineVariant
        ),
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(14.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Column(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(2.dp)
            ) {
                Text(text = app.label, style = MaterialTheme.typography.titleMedium)
                Text(
                    text = app.packageName,
                    style = MaterialTheme.typography.bodyMedium.copy(fontFamily = JetBrainsMonoFontFamily),
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            }
            OutlinedButton(
                onClick = onPin,
                modifier = Modifier.testTag("pin_app_${app.packageName}")
            ) {
                Text(if (isPinned) "Pinned" else "--start-app")
            }
            IconButton(
                onClick = onLaunch,
                modifier = Modifier.testTag("launch_app_${app.packageName}")
            ) {
                Icon(
                    imageVector = Icons.AutoMirrored.Filled.OpenInNew,
                    contentDescription = stringResource(R.string.cd_launch_app),
                    tint = MaterialTheme.colorScheme.primary
                )
            }
        }
    }
}

@Composable
private fun TagBadge(text: String) {
    Surface(
        shape = RoundedCornerShape(6.dp),
        color = MaterialTheme.colorScheme.surfaceContainerHigh
    ) {
        Text(
            text = text,
            style = MaterialTheme.typography.labelMedium.copy(fontFamily = JetBrainsMonoFontFamily),
            color = MaterialTheme.colorScheme.onSurface,
            modifier = Modifier.padding(horizontal = 6.dp, vertical = 2.dp)
        )
    }
}

@Composable
private fun EmptyInspectorHint(message: String) {
    Surface(
        shape = MaterialTheme.shapes.medium,
        color = MaterialTheme.colorScheme.surfaceContainer
    ) {
        Text(
            text = message,
            style = MaterialTheme.typography.bodyLarge,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            modifier = Modifier
                .fillMaxWidth()
                .padding(24.dp)
        )
    }
}
