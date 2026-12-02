package edu.pdx.joram2.cardiotraining.data.db

import androidx.room.Entity
import androidx.room.PrimaryKey

@Entity(tableName = "sessions")
data class SessionEntity(
    @PrimaryKey(autoGenerate = true) val id: Int = 0,
    val trainingType: String,       // "LISS" | "HII"
    val subType: String,            // "Running" | "Racking" | "VO2Max" | "Anaerobic"
    val durationSetMs: Long,
    val durationMeasuredMs: Long,
    val distanceMiles: Double,
    val paceMinMph: Double,
    val paceMaxMph: Double,
    val timeOnPaceMs: Long,
    val timeTooFastMs: Long,
    val timeTooSlowMs: Long,
    val numIntervals: Int = 0,
    // Racking-only: carried load in lbs; 0.0 for all other session types
    val rackingWeightLbs: Double = 0.0,
    // Barometer-derived elevation totals (metres); 0.0 when no barometer or non-LISS session
    val elevationGainM: Double = 0.0,
    val elevationLossM: Double = 0.0,
    // HR monitor target zone (bpm); 0 when no monitor was connected during the session
    val hrTargetMin: Int = 0,
    val hrTargetMax: Int = 0,
    val timestamp: Long = System.currentTimeMillis()
)
