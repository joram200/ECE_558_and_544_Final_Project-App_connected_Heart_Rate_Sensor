package edu.pdx.joram2.cardiotraining.data

data class SettingsUiState(
    val monitorEnabled      : Boolean = false,
    val brokerHost          : String  = SettingsRepository.DEFAULT_BROKER_HOST,
    val brokerPort          : Int     = SettingsRepository.DEFAULT_BROKER_PORT,
    val dateOfBirth         : String  = SettingsRepository.DEFAULT_DATE_OF_BIRTH,
    val debugConsoleEnabled : Boolean = false,
    val debugSaveLog        : Boolean = false
)
