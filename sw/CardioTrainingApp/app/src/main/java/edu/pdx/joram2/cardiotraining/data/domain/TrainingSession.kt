package edu.pdx.joram2.cardiotraining.data.domain

interface TrainingSession {
    val durationSet: Long       // milliseconds
    var durationMeasured: Long  // milliseconds
    val durationMeet: Boolean   // true when durationMeasured >= durationSet
    var timeOnPace: Long        // cumulative ms spent on pace
    var timeTooFast: Long       // cumulative ms spent too fast
    var timeTooSlow: Long       // cumulative ms spent too slow

    // Current pace evaluation result, updated by updatePaceStatus overloads.
    var paceStatus: PaceStatus

    // Target heart rate zone for this session (bpm).
    // Set by session type and exercise; sent as explicit targets to the FPGA.
    val hrTargetMin: Int
    val hrTargetMax: Int

    // HR-based pace update — called when the biometric monitor is connected.
    // For LISS, the speed-based overload on LowIntensitySteadyState is used
    // when the monitor is not connected.
    // For HIIT, this method is only called during work phases.
    fun updatePaceStatus(bpm: Int)
}
