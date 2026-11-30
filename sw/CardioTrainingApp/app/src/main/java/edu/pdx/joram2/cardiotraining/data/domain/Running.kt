package edu.pdx.joram2.cardiotraining.data.domain

// Aerobic cardio / endurance zone: 70 – 80 % of max HR (220 − age).
class Running(
    durationSet: Long,
    maxHr      : Int,
    paceMin    : Double = 5.0,
    paceMax    : Double = 6.0
) : LowIntensitySteadyState(
    durationSet  = durationSet,
    paceMin      = paceMin,
    paceMax      = paceMax,
    hrTargetMin  = (maxHr * 0.70).toInt(),
    hrTargetMax  = (maxHr * 0.80).toInt()
)
