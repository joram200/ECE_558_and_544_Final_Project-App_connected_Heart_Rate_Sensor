package edu.pdx.joram2.cardiotraining.data.domain

// VO2Max work intervals: 85 – 95 % of max HR (220 − age).
// Rest intervals do not use HR-based paceStatus.
class VO2Max(durationSet: Long, maxHr: Int) : HighIntensityInterval(
    durationSet  = durationSet,
    numIntervals = 4,
    hrTargetMin  = (maxHr * 0.85).toInt(),
    hrTargetMax  = (maxHr * 0.95).toInt()
)
