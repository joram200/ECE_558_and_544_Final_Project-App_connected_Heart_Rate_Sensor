package edu.pdx.joram2.cardiotraining.ui.viewmodel

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.viewModelScope
import edu.pdx.joram2.cardiotraining.CardioTrainingApp
import edu.pdx.joram2.cardiotraining.data.SettingsRepository
import edu.pdx.joram2.cardiotraining.data.SettingsUiState
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.launch

class SettingsViewModel(application: Application) : AndroidViewModel(application) {

    private val settings = (application as CardioTrainingApp).settingsRepository

    // combine() supports up to 5 flow parameters; nest two combines to handle 6 flows.
    private val baseState = combine(
        settings.monitorEnabled,
        settings.brokerHost,
        settings.brokerPort,
        settings.dateOfBirth
    ) { enabled, host, port, dob ->
        SettingsUiState(monitorEnabled = enabled, brokerHost = host, brokerPort = port, dateOfBirth = dob)
    }

    private val debugState = combine(
        settings.debugConsoleEnabled,
        settings.debugSaveLog
    ) { consoleEnabled, saveLog ->
        consoleEnabled to saveLog
    }

    val uiState: StateFlow<SettingsUiState> = combine(baseState, debugState) { base, (consoleEnabled, saveLog) ->
        base.copy(debugConsoleEnabled = consoleEnabled, debugSaveLog = saveLog)
    }.stateIn(
        scope        = viewModelScope,
        started      = SharingStarted.WhileSubscribed(5_000),
        initialValue = SettingsUiState()
    )

    fun onMonitorEnabledChanged(enabled: Boolean) {
        viewModelScope.launch { settings.setMonitorEnabled(enabled) }
    }

    fun onBrokerHostChanged(host: String) {
        viewModelScope.launch { settings.setBrokerHost(host) }
    }

    fun onBrokerPortChanged(port: Int) {
        viewModelScope.launch { settings.setBrokerPort(port) }
    }

    fun onDateOfBirthChanged(dob: String) {
        viewModelScope.launch { settings.setDateOfBirth(dob) }
    }

    fun onDebugConsoleEnabledChanged(enabled: Boolean) {
        viewModelScope.launch { settings.setDebugConsoleEnabled(enabled) }
    }

    fun onDebugSaveLogChanged(save: Boolean) {
        viewModelScope.launch { settings.setDebugSaveLog(save) }
    }

    companion object {
        fun factory(app: CardioTrainingApp): ViewModelProvider.Factory =
            object : ViewModelProvider.AndroidViewModelFactory(app) {}
    }
}
