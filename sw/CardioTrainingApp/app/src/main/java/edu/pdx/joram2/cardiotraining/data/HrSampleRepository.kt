package edu.pdx.joram2.cardiotraining.data

import edu.pdx.joram2.cardiotraining.data.db.HrSampleDao
import edu.pdx.joram2.cardiotraining.data.db.HrSampleEntity
import kotlinx.coroutines.flow.Flow

class HrSampleRepository(private val dao: HrSampleDao) {

    suspend fun insertSample(sample: HrSampleEntity) = dao.insert(sample)

    fun getSamplesForSession(sessionId: Int): Flow<List<HrSampleEntity>> =
        dao.getSamplesForSession(sessionId)
}
