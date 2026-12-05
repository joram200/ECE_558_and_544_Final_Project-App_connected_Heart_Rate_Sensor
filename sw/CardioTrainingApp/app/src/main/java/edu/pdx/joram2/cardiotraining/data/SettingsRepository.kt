package edu.pdx.joram2.cardiotraining.data

import android.content.Context
import androidx.datastore.core.DataStore
import androidx.datastore.preferences.core.Preferences
import androidx.datastore.preferences.core.booleanPreferencesKey
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.intPreferencesKey
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.map

private val Context.dataStore: DataStore<Preferences> by preferencesDataStore(name = "settings")

class SettingsRepository(private val context: Context) {

    companion object {
        val KEY_MONITOR_ENABLED        = booleanPreferencesKey("monitor_enabled")
        val KEY_BROKER_HOST            = stringPreferencesKey("broker_host")
        val KEY_BROKER_PORT            = intPreferencesKey("broker_port")
        val KEY_DATE_OF_BIRTH          = stringPreferencesKey("date_of_birth")
        val KEY_DEBUG_CONSOLE_ENABLED  = booleanPreferencesKey("debug_console_enabled")
        val KEY_DEBUG_SAVE_LOG         = booleanPreferencesKey("debug_save_log")

        const val DEFAULT_BROKER_HOST   = "broker.hivemq.com"
        const val DEFAULT_BROKER_PORT   = 1883
        const val DEFAULT_DATE_OF_BIRTH = "1995-01-01"   // ISO-8601 (YYYY-MM-DD)
    }

    val monitorEnabled: Flow<Boolean> = context.dataStore.data
        .map { it[KEY_MONITOR_ENABLED] ?: false }

    val brokerHost: Flow<String> = context.dataStore.data
        .map { it[KEY_BROKER_HOST] ?: DEFAULT_BROKER_HOST }

    val brokerPort: Flow<Int> = context.dataStore.data
        .map { it[KEY_BROKER_PORT] ?: DEFAULT_BROKER_PORT }

    val dateOfBirth: Flow<String> = context.dataStore.data
        .map { it[KEY_DATE_OF_BIRTH] ?: DEFAULT_DATE_OF_BIRTH }

    val debugConsoleEnabled: Flow<Boolean> = context.dataStore.data
        .map { it[KEY_DEBUG_CONSOLE_ENABLED] ?: false }

    val debugSaveLog: Flow<Boolean> = context.dataStore.data
        .map { it[KEY_DEBUG_SAVE_LOG] ?: false }

    suspend fun setMonitorEnabled(enabled: Boolean) {
        context.dataStore.edit { it[KEY_MONITOR_ENABLED] = enabled }
    }

    suspend fun setBrokerHost(host: String) {
        context.dataStore.edit { it[KEY_BROKER_HOST] = host.trim() }
    }

    suspend fun setBrokerPort(port: Int) {
        context.dataStore.edit { it[KEY_BROKER_PORT] = port }
    }

    suspend fun setDateOfBirth(dob: String) {
        context.dataStore.edit { it[KEY_DATE_OF_BIRTH] = dob }
    }

    suspend fun setDebugConsoleEnabled(enabled: Boolean) {
        context.dataStore.edit { it[KEY_DEBUG_CONSOLE_ENABLED] = enabled }
    }

    suspend fun setDebugSaveLog(save: Boolean) {
        context.dataStore.edit { it[KEY_DEBUG_SAVE_LOG] = save }
    }
}
