package edu.pdx.joram2.cardiotraining.data

import edu.pdx.joram2.cardiotraining.data.db.SpeedSampleDao
import edu.pdx.joram2.cardiotraining.data.db.SpeedSampleEntity
import kotlinx.coroutines.flow.Flow

class SpeedSampleRepository(private val dao: SpeedSampleDao) {
    suspend fun insertSample(sample: SpeedSampleEntity) = dao.insert(sample)
    fun getSamplesForSession(sessionId: Int): Flow<List<SpeedSampleEntity>> =
        dao.getSamplesForSession(sessionId)
}
