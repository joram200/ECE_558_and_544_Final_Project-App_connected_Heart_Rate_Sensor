package edu.pdx.joram2.cardiotraining.data.domain

// Aerobic cardio / endurance zone: 70 – 80 % of max HR (220 − age).
class Racking(
    durationSet     : Long,
    maxHr           : Int,
    paceMin         : Double = 3.5,
    paceMax         : Double = 4.5,
    val weightLbs   : Double = 45.0   // carried load; stored in lbs
) : LowIntensitySteadyState(
    durationSet  = durationSet,
    paceMin      = paceMin,
    paceMax      = paceMax,
    hrTargetMin  = (maxHr * 0.70).toInt(),
    hrTargetMax  = (maxHr * 0.80).toInt()
)
