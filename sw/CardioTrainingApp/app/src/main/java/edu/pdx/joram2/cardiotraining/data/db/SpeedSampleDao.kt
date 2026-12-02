package edu.pdx.joram2.cardiotraining.data.db

import androidx.room.Dao
import androidx.room.Insert
import androidx.room.Query
import kotlinx.coroutines.flow.Flow

@Dao
interface SpeedSampleDao {

    @Insert
    suspend fun insert(sample: SpeedSampleEntity)

    /** All speed/distance samples for a given session, in chronological order. */
    @Query("SELECT * FROM speed_samples WHERE sessionId = :sessionId ORDER BY offsetMs ASC")
    fun getSamplesForSession(sessionId: Int): Flow<List<SpeedSampleEntity>>
}
