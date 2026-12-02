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

    /**
     * Most recent BPM received during the current work phase.
     * Captured by [updatePaceStatus] on each tick; read by [recordIntervalEnd]
     * to perform the final evaluation.
     */
    var endOfIntervalBpm: Int = 0
        private set

    /**
     * [endOfIntervalBpm] from the previous completed interval.
     * 0 until at least one interval has been recorded via [recordIntervalEnd].
     */
    var prevIntervalEndBpm: Int = 0
        private set

    /**
     * Per-interval [PaceStatus] evaluations, appended by [recordIntervalEnd].
     */
    val intervalPaceEvents: MutableList<PaceStatus> = mutableListOf()

    // Set to true by recordIntervalEnd before calling updatePaceStatus so the
    // evaluation can skip the TOO_FAST ceiling check on the final interval.
    private var evaluatingLastInterval: Boolean = false

    /**
     * Evaluates [paceStatus] for the given [bpm] using the progression rules:
     *
     * 1. If [bpm] ≥ [hrTargetMin] AND the current evaluation is NOT the final
     *    interval → [PaceStatus.TOO_FAST] (target zone entered too early).
     * 2. Else if a previous interval was recorded AND [bpm] ≤ [prevIntervalEndBpm]
     *    → [PaceStatus.TOO_SLOW] (HR failed to progress — same or lower than previous).
     * 3. Otherwise → [PaceStatus.ON_PACE].
     *
     * Called per BPM tick during work phases and by [recordIntervalEnd] for the
     * definitive interval-boundary evaluation.
     */
    override fun updatePaceStatus(bpm: Int) {
        paceStatus = when {
            !evaluatingLastInterval && bpm >= hrTargetMin ->
                PaceStatus.TOO_FAST
            prevIntervalEndBpm > 0 && bpm <= prevIntervalEndBpm ->
                PaceStatus.TOO_SLOW
            else ->
                PaceStatus.ON_PACE
        }
    }

    /**
     * Finalises the evaluation for the interval that just ended.
     *
     * Sets [endOfIntervalBpm] to [bpm], then calls [updatePaceStatus] for the
     * definitive evaluation, records the result in [intervalPaceEvents], and
     * advances [prevIntervalEndBpm] for the next comparison.
     *
     * No-op if [bpm] is 0 (no HR data received during the work phase).
     *
     * @param bpm            Last BPM reading captured before the rest phase began.
     * @param isLastInterval True when [currentInterval] equals [numIntervals].
     */
    fun recordIntervalEnd(bpm: Int, isLastInterval: Boolean) {
        if (bpm == 0) return
        endOfIntervalBpm       = bpm
        evaluatingLastInterval = isLastInterval
        updatePaceStatus(bpm)                      // final evaluation
        intervalPaceEvents    += paceStatus
        prevIntervalEndBpm     = endOfIntervalBpm
        evaluatingLastInterval = false
    }
}
