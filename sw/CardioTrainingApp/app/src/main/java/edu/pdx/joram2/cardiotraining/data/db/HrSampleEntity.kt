package edu.pdx.joram2.cardiotraining.data.db

import androidx.room.Entity
import androidx.room.ForeignKey
import androidx.room.Index
import androidx.room.PrimaryKey

@Entity(
    tableName    = "hr_samples",
    foreignKeys  = [
        ForeignKey(
            entity        = SessionEntity::class,
            parentColumns = ["id"],
            childColumns  = ["sessionId"],
            onDelete      = ForeignKey.CASCADE
        )
    ],
    indices      = [Index("sessionId")]
)
data class HrSampleEntity(
    @PrimaryKey(autoGenerate = true) val id: Int = 0,
    val sessionId : Int,   // FK → sessions.id
    val offsetMs  : Long,  // ms elapsed since session start when sample arrived
    val bpm       : Int
)
