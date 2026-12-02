package edu.pdx.joram2.cardiotraining

import android.app.Application
import edu.pdx.joram2.cardiotraining.data.BarometerRepository
import edu.pdx.joram2.cardiotraining.data.HrSampleRepository
import edu.pdx.joram2.cardiotraining.data.MqttRepository
import edu.pdx.joram2.cardiotraining.data.SessionRepository
import edu.pdx.joram2.cardiotraining.data.SettingsRepository
import edu.pdx.joram2.cardiotraining.data.SpeedSampleRepository
import edu.pdx.joram2.cardiotraining.data.db.AppDatabase

class CardioTrainingApp : Application() {
    val database              by lazy { AppDatabase.getDatabase(this) }
    val repository            by lazy { SessionRepository(database.sessionDao()) }
    val hrSampleRepository    by lazy { HrSampleRepository(database.hrSampleDao()) }
    val speedSampleRepository by lazy { SpeedSampleRepository(database.speedSampleDao()) }
    val settingsRepository    by lazy { SettingsRepository(this) }
    val mqttRepository        by lazy { MqttRepository(settingsRepository) }
    val barometerRepository   by lazy { BarometerRepository(this) }
}
