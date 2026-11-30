package edu.pdx.joram2.cardiotraining.data.domain

abstract class HighIntensityInterval(
    override val durationSet : Long,
    val numIntervals         : Int,
    override val hrTargetMin : Int,
    override val hrTargetMax : Int
) : TrainingSession {

    override var durationMeasured: Long = 0L
    override val durationMeet: Boolean get() = durationMeasured >= durationSet
    override var timeOnPace : Long = 0L
    override var timeTooFast: Long = 0L
    override var timeTooSlow: Long = 0L

    override var paceStatus: PaceStatus = PaceStatus.ON_PACE

    var currentInterval: Int = 0

    // HR-based pace update — called during work phases when the biometric
    // monitor is connected. No speed-based overload: HIIT pace is HR-driven.
    override fun updatePaceStatus(bpm: Int) {
        paceStatus = when {
            bpm < hrTargetMin -> PaceStatus.TOO_SLOW
            bpm > hrTargetMax -> PaceStatus.TOO_FAST
            else              -> PaceStatus.ON_PACE
        }
    }
}
