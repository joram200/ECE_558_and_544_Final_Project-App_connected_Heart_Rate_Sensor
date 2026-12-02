package edu.pdx.joram2.cardiotraining.data.db

import androidx.room.Entity
import androidx.room.ForeignKey
import androidx.room.Index
import androidx.room.PrimaryKey

@Entity(
    tableName   = "speed_samples",
    foreignKeys = [
        ForeignKey(
            entity        = SessionEntity::class,
            parentColumns = ["id"],
            childColumns  = ["sessionId"],
            onDelete      = ForeignKey.CASCADE
        )
    ],
    indices     = [Index("sessionId")]
)
data class SpeedSampleEntity(
    @PrimaryKey(autoGenerate = true) val id: Int = 0,
    val sessionId      : Int,
    val offsetMs       : Long,   // ms since session start
    val speedMph       : Double, // instantaneous speed
    val distanceMiles  : Double, // cumulative distance at this tick
    val altitudeDeltaM : Double = 0.0  // metres above/below session-start elevation (barometer)
)
