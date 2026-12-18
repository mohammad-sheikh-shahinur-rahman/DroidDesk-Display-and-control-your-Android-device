package com.Itamadersomajinc.droiddesk.app.ui.screens

import androidx.compose.foundation.BorderStroke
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
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.Send
import androidx.compose.material.icons.filled.ContentPaste
import androidx.compose.material.icons.filled.Keyboard
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material.icons.filled.Search
import androidx.compose.material.icons.filled.Terminal
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.unit.dp
import com.Itamadersomajinc.droiddesk.app.model.ControlProtocolSpec
import com.Itamadersomajinc.droiddesk.app.model.DroidDeskReferenceData
import com.Itamadersomajinc.droiddesk.app.model.ShortcutSpec
import com.Itamadersomajinc.droiddesk.app.ui.DroidDeskUiState
import com.Itamadersomajinc.droiddesk.app.ui.theme.JetBrainsMonoFontFamily

@Composable
fun ControlScreen(
    state: DroidDeskUiState,
    onShortcutSearchChange: (String) -> Unit,
    onClipboardBufferChange: (String) -> Unit,
    onReadClipboard: () -> Unit,
    onPushClipboard: () -> Unit,
    modifier: Modifier = Modifier
) {
    var showProtocolTab by remember { mutableStateOf(false) }
    val query = state.shortcutSearch.trim().lowercase()

    Box(
        modifier = modifier.fillMaxSize(),
        contentAlignment = Alignment.TopCenter
    ) {
        LazyColumn(
            modifier = Modifier
                .widthIn(max = 720.dp)
                .fillMaxSize(),
            contentPadding = PaddingValues(16.dp),
            verticalArrangement = Arrangement.spacedBy(16.dp)
        ) {
            item {
                ClipboardBridgeCard(
                    buffer = state.clipboardBuffer,
                    onBufferChange = onClipboardBufferChange,
                    onRead = onReadClipboard,
                    onPush = onPushClipboard
                )
            }

            item {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    FilterChip(
                        selected = !showProtocolTab,
                        onClick = { showProtocolTab = false },
                        leadingIcon = {
                            Icon(imageVector = Icons.Filled.Keyboard, contentDescription = null)
                        },
                        label = { Text("DroidDesk Shortcuts (${DroidDeskReferenceData.shortcuts.size})") },
                        modifier = Modifier.testTag("control_tab_shortcuts")
                    )
                    FilterChip(
                        selected = showProtocolTab,
                        onClick = { showProtocolTab = true },
                        leadingIcon = {
                            Icon(imageVector = Icons.Filled.Terminal, contentDescription = null)
                        },
                        label = { Text("Protocol (${DroidDeskReferenceData.controlMessages.size})") },
                        modifier = Modifier.testTag("control_tab_protocol")
                    )
                }
            }

            item {
                OutlinedTextField(
                    value = state.shortcutSearch,
                    onValueChange = onShortcutSearchChange,
                    leadingIcon = {
                        Icon(imageVector = Icons.Filled.Search, contentDescription = null)
                    },
                    placeholder = {
                        Text(if (showProtocolTab) "Search ControlMessage types..." else "Search DroidDesk shortcuts...")
                    },
                    singleLine = true,
                    modifier = Modifier
                        .fillMaxWidth()
                        .testTag("control_search_input")
                )
            }

            if (!showProtocolTab) {
                val filtered = DroidDeskReferenceData.shortcuts.filter {
                    query.isEmpty() ||
                        it.action.lowercase().contains(query) ||
                        it.shortcut.lowercase().contains(query) ||
                        it.category.lowercase().contains(query)
                }
                items(filtered, key = { it.action }) { item ->
                    ShortcutRowCard(item)
                }
            } else {
                val filtered = DroidDeskReferenceData.controlMessages.filter {
                    query.isEmpty() ||
                        it.constantName.lowercase().contains(query) ||
                        it.summary.lowercase().contains(query) ||
                        it.typeId.toString() == query
                }
                items(filtered, key = { it.typeId }) { spec ->
                    ProtocolRowCard(spec)
                }
            }
        }
    }
}

@Composable
private fun ClipboardBridgeCard(
    buffer: String,
    onBufferChange: (String) -> Unit,
    onRead: () -> Unit,
    onPush: () -> Unit
) {
    Card(
        shape = MaterialTheme.shapes.medium,
        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline),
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
                    imageVector = Icons.Filled.ContentPaste,
                    contentDescription = null,
                    tint = MaterialTheme.colorScheme.primary
                )
                Text("Live Clipboard Sync Bridge", style = MaterialTheme.typography.titleMedium)
            }

            OutlinedTextField(
                value = buffer,
                onValueChange = onBufferChange,
                label = { Text("Android Clipboard Buffer") },
                minLines = 2,
                maxLines = 4,
                modifier = Modifier
                    .fillMaxWidth()
                    .testTag("clipboard_buffer_input")
            )

            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                OutlinedButton(
                    onClick = onRead,
                    modifier = Modifier
                        .weight(1f)
                        .height(48.dp)
                        .testTag("read_clipboard_button")
                ) {
                    Icon(imageVector = Icons.Filled.Refresh, contentDescription = null)
                    Spacer(Modifier.width(6.dp))
                    Text("Read System")
                }
                Button(
                    onClick = onPush,
                    modifier = Modifier
                        .weight(1f)
                        .height(48.dp)
                        .testTag("write_clipboard_button")
                ) {
                    Icon(imageVector = Icons.AutoMirrored.Filled.Send, contentDescription = null)
                    Spacer(Modifier.width(6.dp))
                    Text("Set Clipboard")
                }
            }
        }
    }
}

@Composable
private fun ShortcutRowCard(spec: ShortcutSpec) {
    Card(
        shape = MaterialTheme.shapes.small,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(14.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Column(
                modifier = Modifier
                    .weight(1f)
                    .padding(end = 12.dp),
                verticalArrangement = Arrangement.spacedBy(2.dp)
            ) {
                Text(text = spec.action, style = MaterialTheme.typography.bodyLarge)
                Text(
                    text = spec.category,
                    style = MaterialTheme.typography.labelMedium,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            }
            Surface(
                shape = RoundedCornerShape(8.dp),
                color = MaterialTheme.colorScheme.surfaceContainerHigh,
                border = BorderStroke(1.dp, MaterialTheme.colorScheme.outline)
            ) {
                Text(
                    text = spec.shortcut,
                    style = MaterialTheme.typography.labelLarge.copy(fontFamily = JetBrainsMonoFontFamily),
                    color = MaterialTheme.colorScheme.primary,
                    modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp)
                )
            }
        }
    }
}

@Composable
private fun ProtocolRowCard(spec: ControlProtocolSpec) {
    Card(
        shape = MaterialTheme.shapes.small,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surfaceContainer)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(14.dp),
            verticalArrangement = Arrangement.spacedBy(4.dp)
        ) {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Surface(
                    shape = RoundedCornerShape(6.dp),
                    color = MaterialTheme.colorScheme.primaryContainer
                ) {
                    Text(
                        text = "#${spec.typeId}",
                        style = MaterialTheme.typography.labelMedium.copy(fontFamily = JetBrainsMonoFontFamily),
                        color = MaterialTheme.colorScheme.onPrimaryContainer,
                        modifier = Modifier.padding(horizontal = 6.dp, vertical = 2.dp)
                    )
                }
                Text(
                    text = spec.constantName,
                    style = MaterialTheme.typography.titleMedium.copy(fontFamily = JetBrainsMonoFontFamily),
                    color = MaterialTheme.colorScheme.secondary
                )
            }
            Text(
                text = spec.summary,
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )
        }
    }
}
