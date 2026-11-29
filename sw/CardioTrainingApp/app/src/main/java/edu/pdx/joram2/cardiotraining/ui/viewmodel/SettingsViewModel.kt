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

    val uiState: StateFlow<SettingsUiState> = combine(
        settings.monitorEnabled,
        settings.brokerHost,
        settings.brokerPort
    ) { enabled, host, port ->
        SettingsUiState(
            monitorEnabled = enabled,
            brokerHost     = host,
            brokerPort     = port
        )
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

    companion object {
        fun factory(app: CardioTrainingApp): ViewModelProvider.Factory =
            object : ViewModelProvider.AndroidViewModelFactory(app) {}
    }
}
