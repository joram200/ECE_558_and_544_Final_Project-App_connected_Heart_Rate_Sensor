package edu.pdx.joram2.cardiotraining.ui.viewmodel

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import edu.pdx.joram2.cardiotraining.CardioTrainingApp
import edu.pdx.joram2.cardiotraining.data.ConsoleLogEntry
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.stateIn

class DebugConsoleViewModel(application: Application) : AndroidViewModel(application) {

    private val app = application as CardioTrainingApp

    /** All log entries (logcat W/E + MQTT pub/receive + INFO events), newest last. */
    val entries: StateFlow<List<ConsoleLogEntry>> = app.debugConsoleRepository.entries
        .stateIn(viewModelScope, SharingStarted.WhileSubscribed(5_000), emptyList())

    /** Raw text of `debug_log_last.txt` from the previous app session; empty when none. */
    val savedLogText: StateFlow<String> = app.debugConsoleRepository.savedLogText
        .stateIn(viewModelScope, SharingStarted.WhileSubscribed(5_000), "")

    /** True while the MQTT monitor connection is active. */
    val isMonitorConnected: StateFlow<Boolean> = app.mqttRepository.isConnected
        .stateIn(viewModelScope, SharingStarted.WhileSubscribed(5_000), false)
}
