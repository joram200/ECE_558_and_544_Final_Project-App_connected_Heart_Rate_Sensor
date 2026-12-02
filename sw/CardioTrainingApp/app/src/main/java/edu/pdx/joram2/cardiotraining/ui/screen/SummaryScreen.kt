package edu.pdx.joram2.cardiotraining.ui.screen

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material3.Button
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import edu.pdx.joram2.cardiotraining.data.LissType
import edu.pdx.joram2.cardiotraining.data.SessionUiState
import edu.pdx.joram2.cardiotraining.data.TrainingType
import edu.pdx.joram2.cardiotraining.data.UnitSystem
import edu.pdx.joram2.cardiotraining.data.db.HrSampleEntity
import edu.pdx.joram2.cardiotraining.data.db.SpeedSampleEntity
import edu.pdx.joram2.cardiotraining.ui.util.SessionLineGraph
import edu.pdx.joram2.cardiotraining.ui.util.buildSessionSubtitleFromState
import edu.pdx.joram2.cardiotraining.ui.util.buildSessionTitleFromState
import edu.pdx.joram2.cardiotraining.ui.util.formatDistance
import edu.pdx.joram2.cardiotraining.ui.util.formatElapsed
import edu.pdx.joram2.cardiotraining.ui.util.formatSpeed
import edu.pdx.joram2.cardiotraining.ui.util.formatWeight

// ── Zone colours (shared with ActiveScreen) ───────────────────────────────────
private val ColorTooSlow = Color(0xFF1565C0)   // blue
private val ColorOnPace  = Color(0xFF2E7D32)   // green
private val ColorTooFast = Color(0xFFC62828)   // red
private val ColorUphill  = Color(0xFFE65100)   // deep orange
private val ColorLevel   = Color(0xFF757575)   // grey
private val ColorDown    = Color(0xFF6A1B9A)   // deep purple

@Composable
fun SummaryScreen(
    state        : SessionUiState,
    hrSamples    : List<HrSampleEntity>,
    speedSamples : List<SpeedSampleEntity>,
    onNewSession : () -> Unit,
    onBack       : () -> Unit
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp),
        verticalArrangement = Arrangement.SpaceBetween
    ) {
        Column(
            modifier            = Modifier
                .weight(1f)
                .verticalScroll(rememberScrollState()),
            verticalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            // ── Header ────────────────────────────────────────────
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
                    text  = "${buildSessionTitleFromState(state)} Completed!",
                    style = MaterialTheme.typography.headlineMedium
                )
            }
            Text(
                text  = buildSessionSubtitleFromState(state),
                style = MaterialTheme.typography.titleMedium
            )

            HorizontalDivider()

            // ── Duration ──────────────────────────────────────────
            Text(
                text  = formatElapsed(state.elapsedTimeMs),
                style = MaterialTheme.typography.displaySmall
            )
            Text("Set — ${formatElapsed(state.durationSetMs)}")

            // ── LISS stats ────────────────────────────────────────
            if (state.trainingType == TrainingType.LISS) {
                HorizontalDivider()
                Text("On Pace   — ${formatElapsed(state.timeOnPaceMs)}")
                Text("Too Fast  — ${formatElapsed(state.timeTooFastMs)}")
                Text("Too Slow  — ${formatElapsed(state.timeTooSlowMs)}")
                HorizontalDivider()
                Text("Distance: ${formatDistance(state.distanceMiles, state.unitSystem)}")
                if (state.lissType == LissType.RACKING) {
                    Text("Weight:   ${formatWeight(state.rackingWeightLbs, state.unitSystem)}")
                }
                if (state.distanceMiles > 0.0 && state.elapsedTimeMs > 0L) {
                    val avgMph     = state.distanceMiles / (state.elapsedTimeMs / 3_600_000.0)
                    val midMph     = (state.paceMinMph + state.paceMaxMph) / 2.0
                    val diffMph    = avgMph - midMph
                    val diffDisplay = if (state.unitSystem == UnitSystem.IMPERIAL) diffMph else diffMph * 0.44704
                    val diffUnit    = if (state.unitSystem == UnitSystem.IMPERIAL) "mph" else "m/s"
                    Text("Avg Pace  — ${formatSpeed(avgMph, state.unitSystem)}")
                    Text("vs Target — ${if (diffDisplay >= 0) "+" else ""}${"%.2f".format(diffDisplay)} $diffUnit")
                }

                // ── Elevation totals (barometer) ──────────────────
                if (state.elevationGainM > 0.0 || state.elevationLossM > 0.0) {
                    HorizontalDivider()
                    Text(
                        text  = "Elevation",
                        style = MaterialTheme.typography.titleSmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                    Text("↑ Gained: ${"%.1f".format(state.elevationGainM)} m")
                    Text("↓ Lost:   ${"%.1f".format(state.elevationLossM)} m")
                }
            }

            // ── HII stats ─────────────────────────────────────────
            if (state.trainingType == TrainingType.HII) {
                HorizontalDivider()
                Text("Intervals completed: ${state.currentInterval} / ${state.totalIntervals}")
                if (state.totalIntervals > 0 && state.durationSetMs > 0L) {
                    val perIntervalMs = state.durationSetMs / (state.totalIntervals * 2)
                    Text("Per interval — ${formatElapsed(perIntervalMs)}")
                }
                Text("Active time — ${formatElapsed(state.timeOnPaceMs)}")
            }

            // ── HR stats (when monitor was connected) ─────────────
            if (state.hrTargetMin > 0) {
                HorizontalDivider()
                Text(
                    text  = "Heart Rate",
                    style = MaterialTheme.typography.titleSmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                Text("Target zone: ${state.hrTargetMin}–${state.hrTargetMax} bpm")
                if (state.trainingType == TrainingType.LISS) {
                    Text("On Pace  — ${formatElapsed(state.timeOnPaceMs)}")
                    Text("Too Fast — ${formatElapsed(state.timeTooFastMs)}")
                    Text("Too Slow — ${formatElapsed(state.timeTooSlowMs)}")
                }
            }

            // ── Graphs ────────────────────────────────────────────
            if (hrSamples.size >= 2) {
                HorizontalDivider()
                val hasTarget = state.hrTargetMin > 0 && state.hrTargetMax > 0
                SessionLineGraph(
                    title     = "Heart Rate",
                    samples   = hrSamples.map { it.offsetMs.toFloat() to it.bpm.toFloat() },
                    colorForY = { bpm ->
                        when {
                            !hasTarget           -> ColorOnPace
                            bpm < state.hrTargetMin -> ColorTooSlow
                            bpm > state.hrTargetMax -> ColorTooFast
                            else                 -> ColorOnPace
                        }
                    },
                    yUnit     = "bpm",
                    legend    = if (hasTarget) listOf(
                        "Too slow" to ColorTooSlow,
                        "On target" to ColorOnPace,
                        "Too fast" to ColorTooFast
                    ) else emptyList(),
                    modifier  = Modifier.fillMaxWidth()
                )
            }

            if (state.trainingType == TrainingType.LISS && speedSamples.size >= 2) {
                HorizontalDivider()
                val paceMin = state.paceMinMph.toFloat()
                val paceMax = state.paceMaxMph.toFloat()
                val speedUnit = if (state.unitSystem == UnitSystem.IMPERIAL) "mph" else "m/s"
                val toDisplay: (Float) -> Float = if (state.unitSystem == UnitSystem.IMPERIAL)
                    { v -> v } else { v -> (v * 0.44704f) }

                SessionLineGraph(
                    title     = "Speed",
                    samples   = speedSamples.map { s ->
                        s.offsetMs.toFloat() to toDisplay(s.speedMph.toFloat())
                    },
                    colorForY = { v ->
                        val mph = if (state.unitSystem == UnitSystem.IMPERIAL) v else (v / 0.44704f)
                        when {
                            mph < paceMin -> ColorTooSlow
                            mph > paceMax -> ColorTooFast
                            else          -> ColorOnPace
                        }
                    },
                    yUnit     = speedUnit,
                    legend    = listOf(
                        "Too slow" to ColorTooSlow,
                        "On pace"  to ColorOnPace,
                        "Too fast" to ColorTooFast
                    ),
                    modifier  = Modifier.fillMaxWidth()
                )

                // Terrain profile — only when barometer was active and there is
                // meaningful altitude variation in the recorded samples
                val hasAltitude = speedSamples.any { it.altitudeDeltaM != 0.0 }
                if (hasAltitude) {
                    HorizontalDivider()
                    val terrainSamples = speedSamples
                        .filter { it.distanceMiles > 0.0 }
                        .map { s -> s.distanceMiles.toFloat() to s.altitudeDeltaM.toFloat() }
                    val distUnit = if (state.unitSystem == UnitSystem.IMPERIAL) "mi" else "km"

                    SessionLineGraph(
                        title     = "Elevation Profile (distance vs altitude Δ)",
                        samples   = if (state.unitSystem == UnitSystem.IMPERIAL) terrainSamples
                                    else terrainSamples.map { (d, a) -> (d * 1.60934f) to a },
                        colorForY = { altM ->
                            when {
                                altM >  1f -> ColorUphill
                                altM < -1f -> ColorDown
                                else       -> ColorLevel
                            }
                        },
                        yUnit     = "m",
                        yZeroLine = true,
                        legend    = listOf(
                            "Uphill"   to ColorUphill,
                            "Level"    to ColorLevel,
                            "Downhill" to ColorDown
                        ),
                        modifier  = Modifier.fillMaxWidth()
                    )
                    Text(
                        text  = "x-axis: distance ($distUnit)   y-axis: altitude from start (m)",
                        style = MaterialTheme.typography.labelSmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }

            // ── Rule-based suggestions ────────────────────────────
            val suggestions = buildSuggestions(state)
            if (suggestions.isNotEmpty()) {
                HorizontalDivider()
                Text(
                    text  = "Suggestions for next session",
                    style = MaterialTheme.typography.titleSmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                suggestions.forEach { hint ->
                    Text("• $hint", style = MaterialTheme.typography.bodyMedium)
                }
            }

            Spacer(Modifier.height(8.dp))
        }

        Button(
            onClick  = onNewSession,
            modifier = Modifier.fillMaxWidth()
        ) { Text("New Session") }
    }
}

private fun buildSuggestions(state: SessionUiState): List<String> {
    val suggestions = mutableListOf<String>()
    val activeMs = state.timeOnPaceMs + state.timeTooFastMs + state.timeTooSlowMs

    if (state.trainingType == TrainingType.LISS && activeMs > 0L) {
        val tooSlowFraction = state.timeTooSlowMs.toDouble() / activeMs
        val tooFastFraction = state.timeTooFastMs.toDouble() / activeMs
        val onPaceFraction  = state.timeOnPaceMs.toDouble()  / activeMs

        val hasElevation = state.elevationGainM > 5.0 || state.elevationLossM > 5.0
        val moreDownhill = state.elevationLossM > state.elevationGainM + 10.0
        val moreUphill   = state.elevationGainM > state.elevationLossM + 10.0

        when {
            onPaceFraction >= 0.7 ->
                suggestions += "Excellent session! You stayed well within your target zone."

            tooSlowFraction > 0.5 -> {
                if (state.lissType == LissType.RACKING) {
                    if (!hasElevation || moreDownhill)
                        suggestions += "Consider increasing your load or choosing routes with more uphill sections."
                    else if (moreUphill)
                        suggestions += "Great effort on the climbs! Consider a slight weight increase on flat routes."
                    else
                        suggestions += "Consider increasing your load or pace to stay in target zone."
                } else {
                    if (!hasElevation || moreDownhill)
                        suggestions += "Consider raising your target pace range or increasing session intensity."
                    else if (moreUphill)
                        suggestions += "Uphill sections slowed your pace — your effort was likely higher than speed shows. Consider flatter routes for speed work."
                    else
                        suggestions += "Consider raising your target pace range slightly."
                }
            }

            tooFastFraction > 0.5 -> {
                if (state.lissType == LissType.RACKING)
                    suggestions += "Consider reducing your load or slowing your pace to stay in the target zone."
                else
                    suggestions += "Consider lowering your target pace range or reducing session intensity."
            }

            else ->
                suggestions += "Your session was varied. Try to maintain a steadier pace next time."
        }

        if (moreUphill && state.lissType == LissType.RACKING)
            suggestions += "Carrying load uphill increases cardiovascular demand significantly — well done!"
        if (moreDownhill)
            suggestions += "Downhill sections reduce cardiovascular load. Plan more level or uphill routes for a greater challenge."
    }

    if (state.trainingType == TrainingType.HII) {
        val completed      = state.currentInterval >= state.totalIntervals
        val monitoredCount = state.hiiOnPaceCount + state.hiiTooSlowCount + state.hiiTooFastCount

        if (!completed) {
            suggestions += "Session ended before all intervals completed. Consider adjusting overall exercise intensity."
        } else if (monitoredCount == 0) {
            suggestions += "All intervals completed — great discipline!"
        } else {
            if (state.hiiTooSlowCount >= 1 && state.hiiTooFastCount >= 1) {
                suggestions += "HR peaked early then regressed across intervals — session intensity may be too high. " +
                               "Consider reducing overall exercise intensity."
            } else {
                if (state.hiiTooSlowCount >= 2)
                    suggestions += "HR did not progress in ${state.hiiTooSlowCount} intervals — session intensity may be too low. " +
                                   "Consider increasing overall exercise intensity."
                if (state.hiiTooFastCount >= 1)
                    suggestions += "Target HR zone was reached before the final interval — reduce starting intensity " +
                                   "to allow progressive overload across all intervals."
                if (state.hiiTooSlowCount == 1 && state.hiiTooFastCount == 0)
                    suggestions += "Minor HR regression in one interval — likely late-session fatigue. Maintain current intensity."
                if (state.hiiTooSlowCount == 0 && state.hiiTooFastCount == 0)
                    suggestions += "Excellent progressive overload — HR built consistently across all intervals!"
            }
        }
    }

    return suggestions
}
