package edu.pdx.joram2.cardiotraining.ui.screen

import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material3.Card
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import edu.pdx.joram2.cardiotraining.data.TrainingType
import edu.pdx.joram2.cardiotraining.data.db.HrSampleEntity
import edu.pdx.joram2.cardiotraining.data.db.SessionEntity
import edu.pdx.joram2.cardiotraining.data.db.SpeedSampleEntity
import edu.pdx.joram2.cardiotraining.ui.util.DebugConsoleIconButton
import edu.pdx.joram2.cardiotraining.ui.util.SessionLineGraph
import edu.pdx.joram2.cardiotraining.ui.util.formatElapsed
import edu.pdx.joram2.cardiotraining.ui.util.formatTimestamp

// ── Zone colours (shared with SummaryScreen / ActiveScreen) ──────────────────
private val ColorTooSlow = Color(0xFF1565C0)   // blue
private val ColorOnPace  = Color(0xFF2E7D32)   // green
private val ColorTooFast = Color(0xFFC62828)   // red
private val ColorUphill  = Color(0xFFE65100)   // deep orange
private val ColorLevel   = Color(0xFF757575)   // grey
private val ColorDown    = Color(0xFF6A1B9A)   // deep purple

@Composable
fun ArchiveScreen(
    sessions            : List<SessionEntity>,
    activeFilter        : TrainingType?,
    onFilterChange      : (TrainingType?) -> Unit,
    selectedSessionId   : Int,
    archiveHrSamples    : List<HrSampleEntity>,
    archiveSpeedSamples : List<SpeedSampleEntity>,
    onSessionSelected   : (Int) -> Unit,
    onDebugConsoleClick : (() -> Unit)? = null,
    onBack              : () -> Unit
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
    ) {
        // ── Header with back arrow ────────────────────────────
        Row(
            modifier          = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically
        ) {
            IconButton(onClick = onBack) {
                Icon(
                    imageVector        = Icons.AutoMirrored.Filled.ArrowBack,
                    contentDescription = "Back"
                )
            }
            Text(
                text     = "Archive",
                style    = MaterialTheme.typography.headlineMedium,
                modifier = Modifier.weight(1f)
            )
            DebugConsoleIconButton(onClick = onDebugConsoleClick)
        }

        // ── Filter dropdown ───────────────────────────────────
        Text("Training", style = MaterialTheme.typography.labelLarge)
        LabeledDropdown(
            options  = listOf(null) + TrainingType.entries,
            selected = activeFilter,
            onSelect = onFilterChange,
            label    = { it?.name ?: "All" }
        )

        Spacer(Modifier.height(8.dp))

        // ── Session cards ─────────────────────────────────────
        LazyColumn(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            items(sessions, key = { it.id }) { session ->
                val isExpanded = session.id == selectedSessionId
                ArchiveCard(
                    session      = session,
                    isExpanded   = isExpanded,
                    hrSamples    = if (isExpanded) archiveHrSamples    else emptyList(),
                    speedSamples = if (isExpanded) archiveSpeedSamples else emptyList(),
                    onToggle     = { onSessionSelected(session.id) }
                )
            }
            if (sessions.isEmpty()) {
                item {
                    Text(
                        text  = "No sessions recorded yet.",
                        style = MaterialTheme.typography.bodyMedium,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }
        }
    }
}

@Composable
fun ArchiveCard(
    session      : SessionEntity,
    isExpanded   : Boolean,
    hrSamples    : List<HrSampleEntity>,
    speedSamples : List<SpeedSampleEntity>,
    onToggle     : () -> Unit
) {
    val isLiss = session.trainingType == TrainingType.LISS.name

    Card(modifier = Modifier
        .fillMaxWidth()
        .clickable { onToggle() }
    ) {
        Column(
            modifier            = Modifier.padding(12.dp),
            verticalArrangement = Arrangement.spacedBy(4.dp)
        ) {
            // ── Header ────────────────────────────────────────
            Text(
                text       = "${session.trainingType} Training",
                style      = MaterialTheme.typography.titleMedium,
                fontWeight = FontWeight.Bold
            )
            Text(
                text  = session.subType,
                style = MaterialTheme.typography.bodyMedium
            )
            Text(
                text  = formatTimestamp(session.timestamp),
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )

            HorizontalDivider()

            // ── Duration ──────────────────────────────────────
            Text("Elapsed  — ${formatElapsed(session.durationMeasuredMs)}")
            Text("Set      — ${formatElapsed(session.durationSetMs)}")

            // ── LISS-only breakdown ───────────────────────────
            if (isLiss) {
                HorizontalDivider()
                Text("On Pace  — ${formatElapsed(session.timeOnPaceMs)}")
                Text("Too Fast — ${formatElapsed(session.timeTooFastMs)}")
                Text("Too Slow — ${formatElapsed(session.timeTooSlowMs)}")
                HorizontalDivider()
                Text("Distance: ${"%.3f mi".format(session.distanceMiles)}")
                val elapsedHours = session.durationMeasuredMs / 3_600_000.0
                if (session.distanceMiles > 0.0 && elapsedHours > 0.0) {
                    val avgMph  = session.distanceMiles / elapsedHours
                    val midMph  = (session.paceMinMph + session.paceMaxMph) / 2.0
                    val diffMph = avgMph - midMph
                    Text("Avg Pace: ${"%.1f mph".format(avgMph)}")
                    Text("vs Target: ${if (diffMph >= 0) "+" else ""}${"%.2f mph".format(diffMph)}")
                }
                Text("Pace range: %.1f – %.1f mph".format(session.paceMinMph, session.paceMaxMph))
                if (session.subType == "Racking") {
                    // Archive always displays in Imperial (lbs) — no live unit state available here
                    Text("Weight: ${"%.1f lbs".format(session.rackingWeightLbs)}")
                }

                // ── Elevation ─────────────────────────────────
                if (session.elevationGainM > 0.0 || session.elevationLossM > 0.0) {
                    HorizontalDivider()
                    Text(
                        text  = "Elevation",
                        style = MaterialTheme.typography.titleSmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                    Text("↑ Gained: ${"%.1f".format(session.elevationGainM)} m")
                    Text("↓ Lost:   ${"%.1f".format(session.elevationLossM)} m")
                }
            }

            // ── HII-only breakdown ────────────────────────────
            if (!isLiss) {
                HorizontalDivider()
                val intervalDurationMs =
                    if (session.numIntervals > 0) session.durationSetMs / (session.numIntervals * 2)
                    else 0L
                Text("Intervals: ${session.numIntervals}")
                Text("Per interval: ${formatElapsed(intervalDurationMs)}")
            }

            // ── HR target zone ────────────────────────────────
            if (session.hrTargetMin > 0) {
                HorizontalDivider()
                Text(
                    text  = "Heart Rate Target Zone",
                    style = MaterialTheme.typography.titleSmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                Text("Target zone: ${session.hrTargetMin}–${session.hrTargetMax} bpm")
            }

            // ── Expanded graphs (tap to toggle) ───────────────
            if (isExpanded) {
                // HR graph
                if (hrSamples.size >= 2) {
                    HorizontalDivider()
                    val hasTarget = session.hrTargetMin > 0 && session.hrTargetMax > 0
                    val hrColorFn: (Float, Float) -> Color = when {
                        !isLiss && hasTarget -> buildHiiHrColorFn(
                            hrSamples     = hrSamples,
                            numIntervals  = session.numIntervals,
                            durationSetMs = session.durationSetMs,
                            hrTargetMin   = session.hrTargetMin
                        )
                        else -> { _, bpm ->
                            when {
                                !hasTarget                -> ColorOnPace
                                bpm < session.hrTargetMin -> ColorTooSlow
                                bpm > session.hrTargetMax -> ColorTooFast
                                else                      -> ColorOnPace
                            }
                        }
                    }
                    SessionLineGraph(
                        title    = "Heart Rate",
                        samples  = hrSamples.map { it.offsetMs.toFloat() to it.bpm.toFloat() },
                        colorFor = hrColorFn,
                        yUnit    = "bpm",
                        legend   = if (hasTarget) {
                            if (!isLiss) listOf(
                                "Progressing"         to ColorOnPace,
                                "Stagnated/Regressed" to ColorTooSlow,
                                "Ceiling hit"         to ColorTooFast
                            ) else listOf(
                                "Too slow"  to ColorTooSlow,
                                "On target" to ColorOnPace,
                                "Too fast"  to ColorTooFast
                            )
                        } else emptyList(),
                        modifier = Modifier.fillMaxWidth()
                    )
                }

                // Speed graph (LISS only)
                if (isLiss && speedSamples.size >= 2) {
                    HorizontalDivider()
                    val paceMin = session.paceMinMph.toFloat()
                    val paceMax = session.paceMaxMph.toFloat()
                    SessionLineGraph(
                        title    = "Speed",
                        samples  = speedSamples.map { it.offsetMs.toFloat() to it.speedMph.toFloat() },
                        colorFor = { _, mph ->
                            when {
                                mph < paceMin -> ColorTooSlow
                                mph > paceMax -> ColorTooFast
                                else          -> ColorOnPace
                            }
                        },
                        yUnit    = "mph",
                        legend   = listOf(
                            "Too slow" to ColorTooSlow,
                            "On pace"  to ColorOnPace,
                            "Too fast" to ColorTooFast
                        ),
                        modifier = Modifier.fillMaxWidth()
                    )

                    // Terrain profile — only when meaningful altitude variation exists
                    val hasAltitude = speedSamples.any { it.altitudeDeltaM != 0.0 }
                    if (hasAltitude) {
                        HorizontalDivider()
                        val terrainSamples = speedSamples
                            .filter { it.distanceMiles > 0.0 }
                            .map { s -> s.distanceMiles.toFloat() to s.altitudeDeltaM.toFloat() }
                        SessionLineGraph(
                            title    = "Elevation Profile (distance vs altitude Δ)",
                            samples  = terrainSamples,
                            colorFor = { _, altM ->
                                when {
                                    altM >  1f -> ColorUphill
                                    altM < -1f -> ColorDown
                                    else       -> ColorLevel
                                }
                            },
                            yUnit    = "m",
                            yZeroLine = true,
                            legend   = listOf(
                                "Uphill"   to ColorUphill,
                                "Level"    to ColorLevel,
                                "Downhill" to ColorDown
                            ),
                            modifier = Modifier.fillMaxWidth()
                        )
                        Text(
                            text  = "x-axis: distance (mi)   y-axis: altitude from start (m)",
                            style = MaterialTheme.typography.labelSmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                    }
                }
            }
        }
    }
}

/**
 * Builds a (offsetMs: Float, bpm: Float) → Color function for HII HR archive graphs.
 * Mirrors the logic of [HighIntensityInterval.recordIntervalEnd] / [updatePaceStatus]:
 *   - TOO_FAST  : end-of-interval BPM ≥ hrTargetMin on a non-final interval (ceiling hit)
 *   - TOO_SLOW  : end-of-interval BPM ≤ previous interval end BPM (stagnated / regressed)
 *   - ON_PACE   : otherwise (progressive overload)
 * Rest-phase samples inherit the colour of the preceding work interval.
 */
private fun buildHiiHrColorFn(
    hrSamples     : List<HrSampleEntity>,
    numIntervals  : Int,
    durationSetMs : Long,
    hrTargetMin   : Int
): (Float, Float) -> Color {
    if (numIntervals <= 0 || hrSamples.isEmpty()) return { _, _ -> ColorOnPace }
    val phaseDurationMs = durationSetMs / (numIntervals * 2)
    if (phaseDurationMs <= 0) return { _, _ -> ColorOnPace }

    val endBpms = IntArray(numIntervals)
    for (i in 0 until numIntervals) {
        val workStart = i.toLong() * 2 * phaseDurationMs
        val workEnd   = (i.toLong() * 2 + 1) * phaseDurationMs
        endBpms[i] = hrSamples.lastOrNull { it.offsetMs in workStart until workEnd }?.bpm ?: 0
    }

    val colors = Array<Color>(numIntervals) { ColorOnPace }
    var prevBpm = 0
    for (i in 0 until numIntervals) {
        val bpm    = endBpms[i]
        val isLast = i == numIntervals - 1
        colors[i] = when {
            bpm == 0                      -> ColorOnPace
            !isLast && bpm >= hrTargetMin -> ColorTooFast
            prevBpm > 0 && bpm <= prevBpm -> ColorTooSlow
            else                          -> ColorOnPace
        }
        if (bpm > 0) prevBpm = bpm
    }

    val phaseDurationF = phaseDurationMs.toFloat()
    return { offsetMs, _ ->
        val phaseIdx    = (offsetMs / phaseDurationF).toInt().coerceIn(0, numIntervals * 2 - 1)
        val intervalIdx = (phaseIdx / 2).coerceIn(0, numIntervals - 1)
        colors[intervalIdx]
    }
}
