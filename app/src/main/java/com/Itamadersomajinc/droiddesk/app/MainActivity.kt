package com.Itamadersomajinc.droiddesk.app

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.CastConnected
import androidx.compose.material.icons.filled.DeveloperBoard
import androidx.compose.material.icons.filled.Tune
import androidx.compose.material.icons.outlined.CastConnected
import androidx.compose.material.icons.outlined.DeveloperBoard
import androidx.compose.material.icons.outlined.Tune
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.NavigationRail
import androidx.compose.material3.NavigationRailItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
import androidx.compose.material3.TopAppBarDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import androidx.lifecycle.viewmodel.compose.viewModel
import com.Itamadersomajinc.droiddesk.app.ui.DroidDeskViewModel
import com.Itamadersomajinc.droiddesk.app.ui.screens.ConnectScreen
import com.Itamadersomajinc.droiddesk.app.ui.screens.ControlScreen
import com.Itamadersomajinc.droiddesk.app.ui.screens.InspectScreen
import com.Itamadersomajinc.droiddesk.app.ui.theme.DroidDeskTheme

private enum class DroidDeskDestination(
    val labelRes: Int,
    val selectedIcon: ImageVector,
    val unselectedIcon: ImageVector,
    val testTag: String
) {
    CONNECT(R.string.tab_mirror, Icons.Filled.CastConnected, Icons.Outlined.CastConnected, "nav_connect"),
    INSPECT(R.string.tab_inspect, Icons.Filled.DeveloperBoard, Icons.Outlined.DeveloperBoard, "nav_inspect"),
    CONTROL(R.string.tab_tools, Icons.Filled.Tune, Icons.Outlined.Tune, "nav_control")
}

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            DroidDeskTheme {
                DroidDeskApp()
            }
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun DroidDeskApp(viewModel: DroidDeskViewModel = viewModel()) {
    val state by viewModel.uiState.collectAsStateWithLifecycle()
    var currentTab by rememberSaveable { mutableStateOf(DroidDeskDestination.CONNECT) }
    val snackbarHostState = remember { SnackbarHostState() }

    LaunchedEffect(state.statusBanner) {
        val message = state.statusBanner
        if (message != null) {
            snackbarHostState.showSnackbar(message)
            viewModel.clearStatusBanner()
        }
    }

    BoxWithConstraints(modifier = Modifier.fillMaxSize()) {
        val useRail = maxWidth >= 840.dp

        Scaffold(
            snackbarHost = { SnackbarHost(hostState = snackbarHostState) },
            topBar = {
                TopAppBar(
                    title = {
                        androidx.compose.foundation.layout.Column {
                            Text(
                                text = stringResource(R.string.app_name),
                                style = MaterialTheme.typography.titleLarge
                            )
                            Text(
                                text = stringResource(R.string.app_subtitle),
                                style = MaterialTheme.typography.labelMedium,
                                color = MaterialTheme.colorScheme.primary
                            )
                        }
                    },
                    colors = TopAppBarDefaults.topAppBarColors(
                        containerColor = MaterialTheme.colorScheme.surface,
                        titleContentColor = MaterialTheme.colorScheme.onSurface
                    )
                )
            },
            bottomBar = {
                if (!useRail) {
                    NavigationBar {
                        DroidDeskDestination.entries.forEach { dest ->
                            val selected = currentTab == dest
                            NavigationBarItem(
                                selected = selected,
                                onClick = { currentTab = dest },
                                icon = {
                                    Icon(
                                        imageVector = if (selected) dest.selectedIcon else dest.unselectedIcon,
                                        contentDescription = stringResource(dest.labelRes)
                                    )
                                },
                                label = { Text(stringResource(dest.labelRes)) },
                                modifier = Modifier.testTag(dest.testTag)
                            )
                        }
                    }
                }
            }
        ) { innerPadding ->
            Row(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(innerPadding)
            ) {
                if (useRail) {
                    NavigationRail {
                        DroidDeskDestination.entries.forEach { dest ->
                            val selected = currentTab == dest
                            NavigationRailItem(
                                selected = selected,
                                onClick = { currentTab = dest },
                                icon = {
                                    Icon(
                                        imageVector = if (selected) dest.selectedIcon else dest.unselectedIcon,
                                        contentDescription = stringResource(dest.labelRes)
                                    )
                                },
                                label = { Text(stringResource(dest.labelRes)) },
                                modifier = Modifier.testTag(dest.testTag)
                            )
                        }
                    }
                }

                when (currentTab) {
                    DroidDeskDestination.CONNECT -> ConnectScreen(
                        state = state,
                        onSelectPreset = viewModel::applyPreset,
                        onSelectConnectionMode = viewModel::selectConnectionMode,
                        onUpdateConfig = viewModel::updateConfig,
                        onToggleCommandFormat = viewModel::toggleCommandFormat,
                        onCopyCommand = viewModel::copyActiveCommand
                    )

                    DroidDeskDestination.INSPECT -> InspectScreen(
                        state = state,
                        onSelectCategory = viewModel::selectInspectCategory,
                        onSearchChange = viewModel::updateInspectSearch,
                        onRefresh = viewModel::refreshDiagnostics,
                        onSelectEncoder = viewModel::selectEncoderForStream,
                        onSelectDisplay = viewModel::selectDisplayForStream,
                        onSelectCamera = viewModel::selectCameraForStream,
                        onSelectStartApp = viewModel::selectStartApp,
                        onLaunchApp = viewModel::launchInstalledApp
                    )

                    DroidDeskDestination.CONTROL -> ControlScreen(
                        state = state,
                        onShortcutSearchChange = viewModel::updateShortcutSearch,
                        onClipboardBufferChange = viewModel::updateClipboardBuffer,
                        onReadClipboard = viewModel::refreshClipboard,
                        onPushClipboard = viewModel::pushClipboardToSystem
                    )
                }
            }
        }
    }
}
