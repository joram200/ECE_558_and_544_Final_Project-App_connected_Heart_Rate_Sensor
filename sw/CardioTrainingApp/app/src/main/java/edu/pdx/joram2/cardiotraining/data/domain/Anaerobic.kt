package edu.pdx.joram2.cardiotraining.data.domain

// Anaerobic work intervals: 95 – 100 % of max HR (220 − age).
// Rest intervals do not use HR-based paceStatus.
class Anaerobic(durationSet: Long, maxHr: Int) : HighIntensityInterval(
    durationSet  = durationSet,
    numIntervals = 6,
    hrTargetMin  = (maxHr * 0.95).toInt(),
    hrTargetMax  = maxHr
)
