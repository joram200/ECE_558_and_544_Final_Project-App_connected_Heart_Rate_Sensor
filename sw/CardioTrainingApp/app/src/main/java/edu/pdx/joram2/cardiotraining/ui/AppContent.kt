package edu.pdx.joram2.cardiotraining.ui

import androidx.activity.compose.BackHandler
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import androidx.lifecycle.viewmodel.compose.viewModel
import androidx.navigation.NavHostController
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import edu.pdx.joram2.cardiotraining.CardioTrainingApp
import edu.pdx.joram2.cardiotraining.data.AppScreen
import edu.pdx.joram2.cardiotraining.data.db.HrSampleEntity
import edu.pdx.joram2.cardiotraining.data.db.SpeedSampleEntity
import edu.pdx.joram2.cardiotraining.ui.screen.ActiveScreen
import edu.pdx.joram2.cardiotraining.ui.screen.ArchiveScreen
import edu.pdx.joram2.cardiotraining.ui.screen.DebugConsoleScreen
import edu.pdx.joram2.cardiotraining.ui.screen.HomeScreen
import edu.pdx.joram2.cardiotraining.ui.screen.SettingsScreen
import edu.pdx.joram2.cardiotraining.ui.screen.SetupScreen
import edu.pdx.joram2.cardiotraining.ui.screen.StartupScreen
import edu.pdx.joram2.cardiotraining.ui.screen.SummaryScreen
import edu.pdx.joram2.cardiotraining.ui.viewmodel.DebugConsoleViewModel
import edu.pdx.joram2.cardiotraining.ui.viewmodel.SessionViewModel
import edu.pdx.joram2.cardiotraining.ui.viewmodel.SettingsViewModel

@Composable
fun AppContent(
    viewModel     : SessionViewModel,
    navController : NavHostController,
    modifier      : Modifier = Modifier
) {
    NavHost(
        navController    = navController,
        startDestination = "startup",
        modifier         = modifier
    ) {

        // ── Startup splash ────────────────────────────────────
        composable("startup") {
            StartupScreen(
                onReady = {
                    navController.navigate("home") {
                        popUpTo("startup") { inclusive = true }
                    }
                }
            )
        }

        // ── Home ──────────────────────────────────────────────
        composable("home") {
            val app = LocalContext.current.applicationContext as CardioTrainingApp
            val settingsViewModel: SettingsViewModel = viewModel(factory = SettingsViewModel.factory(app))
            val settingsState by settingsViewModel.uiState.collectAsStateWithLifecycle()

            HomeScreen(
                onSessionsClick     = { navController.navigate("session") },
                onArchiveClick      = { navController.navigate("archive") },
                onSettingsClick     = { navController.navigate("settings") },
                onDebugConsoleClick = if (settingsState.debugConsoleEnabled) {
                    { navController.navigate("debug_console") }
                } else null
            )
        }

        // ── Session flow (Setup → Active → Summary) ───────────
        composable("session") {
            val app = LocalContext.current.applicationContext as CardioTrainingApp
            val settingsViewModel: SettingsViewModel = viewModel(factory = SettingsViewModel.factory(app))
            val settingsState by settingsViewModel.uiState.collectAsStateWithLifecycle()
            val debugClick: (() -> Unit)? = if (settingsState.debugConsoleEnabled) {
                { navController.navigate("debug_console") }
            } else null

            val uiState       by viewModel.uiState.collectAsStateWithLifecycle()
            val setupState    by viewModel.setupState.collectAsStateWithLifecycle()
            val hrSamples     by viewModel.lastSessionHrSamples.collectAsStateWithLifecycle()
            val speedSamples  by viewModel.lastSessionSpeedSamples.collectAsStateWithLifecycle()

            // If we arrive here after a completed session's Summary, reset to Setup
            LaunchedEffect(Unit) {
                if (uiState.screen == AppScreen.SUMMARY && !uiState.isSessionActive) {
                    viewModel.onNewSession()
                }
            }

            // Stop an active session if the user backs out of the session route
            BackHandler(enabled = uiState.isSessionActive) {
                viewModel.onStopSession()
                navController.popBackStack()
            }

            when (uiState.screen) {
                AppScreen.SETUP   -> SetupScreen(
                    state                 = setupState,
                    onTrainingTypeChange  = viewModel::onTrainingTypeChanged,
                    onLissTypeChange      = viewModel::onLissTypeChanged,
                    onHiiTypeChange       = viewModel::onHiiTypeChanged,
                    onDurationChange      = viewModel::onDurationChanged,
                    onPaceMinChange       = viewModel::onPaceMinChanged,
                    onPaceMaxChange       = viewModel::onPaceMaxChanged,
                    onUnitSystemChange    = viewModel::onUnitSystemChanged,
                    onRackingWeightChange = viewModel::onRackingWeightChanged,
                    onStart               = viewModel::onStartSession,
                    onDebugConsoleClick   = debugClick,
                    onBack                = { navController.popBackStack() }
                )
                AppScreen.ACTIVE  -> ActiveScreen(
                    state               = uiState,
                    onStop              = viewModel::onStopSession,
                    onDebugConsoleClick = debugClick
                )
                AppScreen.SUMMARY -> SummaryScreen(
                    state               = uiState,
                    hrSamples           = hrSamples,
                    speedSamples        = speedSamples,
                    onNewSession        = viewModel::onNewSession,
                    onDebugConsoleClick = debugClick,
                    onBack              = { navController.popBackStack() }
                )
            }
        }

        // ── Archive ───────────────────────────────────────────
        composable("archive") {
            val app = LocalContext.current.applicationContext as CardioTrainingApp
            val settingsViewModel: SettingsViewModel = viewModel(factory = SettingsViewModel.factory(app))
            val settingsState by settingsViewModel.uiState.collectAsStateWithLifecycle()

            val sessions            by viewModel.filteredSessions.collectAsStateWithLifecycle()
            val filter              by viewModel.archiveFilter.collectAsStateWithLifecycle()
            val selectedSessionId   by viewModel.archiveSessionId.collectAsStateWithLifecycle()
            val archiveHrSamples    by viewModel.archiveHrSamples.collectAsStateWithLifecycle()
            val archiveSpeedSamples by viewModel.archiveSpeedSamples.collectAsStateWithLifecycle()

            ArchiveScreen(
                sessions            = sessions,
                activeFilter        = filter,
                onFilterChange      = viewModel::onArchiveFilterChanged,
                selectedSessionId   = selectedSessionId,
                archiveHrSamples    = archiveHrSamples,
                archiveSpeedSamples = archiveSpeedSamples,
                onSessionSelected   = viewModel::onArchiveSessionSelected,
                onDebugConsoleClick = if (settingsState.debugConsoleEnabled) {
                    { navController.navigate("debug_console") }
                } else null,
                onBack              = { navController.popBackStack() }
            )
        }

        // ── Settings ──────────────────────────────────────────
        composable("settings") {
            val app = LocalContext.current.applicationContext as CardioTrainingApp
            val settingsViewModel: SettingsViewModel = viewModel(factory = SettingsViewModel.factory(app))
            val settingsState by settingsViewModel.uiState.collectAsStateWithLifecycle()

            SettingsScreen(
                state                        = settingsState,
                onMonitorEnabledChanged      = settingsViewModel::onMonitorEnabledChanged,
                onBrokerHostChanged          = settingsViewModel::onBrokerHostChanged,
                onBrokerPortChanged          = settingsViewModel::onBrokerPortChanged,
                onDateOfBirthChanged         = settingsViewModel::onDateOfBirthChanged,
                onDebugConsoleEnabledChanged = settingsViewModel::onDebugConsoleEnabledChanged,
                onDebugSaveLogChanged        = settingsViewModel::onDebugSaveLogChanged,
                onViewDebugConsole           = { navController.navigate("debug_console") },
                onBack                       = { navController.popBackStack() }
            )
        }

        // ── Debug Console ─────────────────────────────────────
        composable("debug_console") {
            val app = LocalContext.current.applicationContext as CardioTrainingApp
            val debugViewModel: DebugConsoleViewModel = viewModel()

            val entries            by debugViewModel.entries.collectAsStateWithLifecycle()
            val savedLogText       by debugViewModel.savedLogText.collectAsStateWithLifecycle()
            val isMonitorConnected by debugViewModel.isMonitorConnected.collectAsStateWithLifecycle()

            DebugConsoleScreen(
                entries            = entries,
                savedLogText       = savedLogText,
                isMonitorConnected = isMonitorConnected,
                onBack             = { navController.popBackStack() }
            )
        }
    }
}
