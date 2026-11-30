package edu.pdx.joram2.cardiotraining.data.domain

open class LowIntensitySteadyState(
    override val durationSet  : Long,
    val paceMin               : Double,
    val paceMax               : Double,
    override val hrTargetMin  : Int,
    override val hrTargetMax  : Int
) : TrainingSession {

    override var durationMeasured: Long = 0L
    override val durationMeet: Boolean get() = durationMeasured >= durationSet
    override var timeOnPace : Long = 0L
    override var timeTooFast: Long = 0L
    override var timeTooSlow: Long = 0L

    override var paceStatus: PaceStatus = PaceStatus.ON_PACE

    var distanceMeasured: Double = 0.0  // miles
    var speed           : Double = 0.0  // mph — stored for Active screen display

    // GPS-based pace update — used when the biometric monitor is not connected.
    fun updatePaceStatus(speedMph: Double) {
        speed = speedMph
        paceStatus = when {
            speedMph < paceMin -> PaceStatus.TOO_SLOW
            speedMph > paceMax -> PaceStatus.TOO_FAST
            else               -> PaceStatus.ON_PACE
        }
    }

    // HR-based pace update — used when the biometric monitor is connected.
    override fun updatePaceStatus(bpm: Int) {
        paceStatus = when {
            bpm < hrTargetMin -> PaceStatus.TOO_SLOW
            bpm > hrTargetMax -> PaceStatus.TOO_FAST
            else              -> PaceStatus.ON_PACE
        }
    }
}
