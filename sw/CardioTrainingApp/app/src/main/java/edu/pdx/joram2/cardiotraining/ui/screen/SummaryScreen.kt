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
import androidx.compose.ui.unit.dp
import edu.pdx.joram2.cardiotraining.data.LissType
import edu.pdx.joram2.cardiotraining.data.SessionUiState
import edu.pdx.joram2.cardiotraining.data.TrainingType
import edu.pdx.joram2.cardiotraining.data.UnitSystem
import edu.pdx.joram2.cardiotraining.ui.util.buildSessionSubtitleFromState
import edu.pdx.joram2.cardiotraining.ui.util.buildSessionTitleFromState
import edu.pdx.joram2.cardiotraining.ui.util.formatDistance
import edu.pdx.joram2.cardiotraining.ui.util.formatElapsed
import edu.pdx.joram2.cardiotraining.ui.util.formatSpeed
import edu.pdx.joram2.cardiotraining.ui.util.formatWeight

@Composable
fun SummaryScreen(
    state        : SessionUiState,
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
                    text  = "${buildSessionTitleFromState(state)} Completed!",
                    style = MaterialTheme.typography.headlineMedium
                )
            }
            Text(
                text  = buildSessionSubtitleFromState(state),
                style = MaterialTheme.typography.titleMedium
            )

            HorizontalDivider()

            // ── Duration stats ────────────────────────────────────
            Text(
                text  = formatElapsed(state.elapsedTimeMs),
                style = MaterialTheme.typography.displaySmall
            )
            Text("Set — ${formatElapsed(state.durationSetMs)}")

            // ── LISS summary ──────────────────────────────────────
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
                    val avgMph = state.distanceMiles / (state.elapsedTimeMs / 3_600_000.0)
                    val midMph = (state.paceMinMph + state.paceMaxMph) / 2.0
                    val diffMph = avgMph - midMph
                    Text("Avg Pace  — ${formatSpeed(avgMph, state.unitSystem)}")
                    val diffDisplay = if (state.unitSystem == UnitSystem.IMPERIAL)
                        diffMph else diffMph * 0.44704
                    val diffUnit = if (state.unitSystem == UnitSystem.IMPERIAL) "mph" else "m/s"
                    Text("vs Target — ${if (diffDisplay >= 0) "+" else ""}${"%.2f".format(diffDisplay)} $diffUnit")
                }

                // ── Elevation section (barometer-equipped LISS) ───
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

            // ── HII summary ───────────────────────────────────────
            if (state.trainingType == TrainingType.HII) {
                HorizontalDivider()
                Text("Intervals completed: ${state.currentInterval} / ${state.totalIntervals}")
                if (state.totalIntervals > 0 && state.durationSetMs > 0L) {
                    val perIntervalMs = state.durationSetMs / (state.totalIntervals * 2)
                    Text("Per interval — ${formatElapsed(perIntervalMs)}")
                }
                Text("Active time — ${formatElapsed(state.timeOnPaceMs)}")
            }

            // ── HR summary (when monitor was connected) ───────────
            if (state.currentBpm > 0 || (state.hrTargetMin > 0 && state.isMonitorConnected)) {
                HorizontalDivider()
                Text(
                    text  = "Heart Rate",
                    style = MaterialTheme.typography.titleSmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                if (state.hrTargetMin > 0 && state.hrTargetMax > 0) {
                    Text("Target zone: ${state.hrTargetMin}–${state.hrTargetMax} bpm")
                }
                Text("On Pace  — ${formatElapsed(state.timeOnPaceMs)}")
                Text("Too Fast — ${formatElapsed(state.timeTooFastMs)}")
                Text("Too Slow — ${formatElapsed(state.timeTooSlowMs)}")
            }

            // ── Rule-based training suggestions ───────────────────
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

        // ── New Session button (pinned at bottom) ─────────────
        Button(
            onClick  = onNewSession,
            modifier = Modifier.fillMaxWidth()
        ) { Text("New Session") }
    }
}

/** Returns a list of plain-text suggestions tailored to this session's outcome. */
private fun buildSuggestions(state: SessionUiState): List<String> {
    val suggestions = mutableListOf<String>()
    val activeMs = state.timeOnPaceMs + state.timeTooFastMs + state.timeTooSlowMs

    if (state.trainingType == TrainingType.LISS && activeMs > 0L) {
        val tooSlowFraction  = state.timeTooSlowMs.toDouble()  / activeMs
        val tooFastFraction  = state.timeTooFastMs.toDouble()  / activeMs
        val onPaceFraction   = state.timeOnPaceMs.toDouble()   / activeMs

        val hasElevation     = state.elevationGainM > 5.0 || state.elevationLossM > 5.0
        val moreDownhill     = state.elevationLossM > state.elevationGainM + 10.0
        val moreUphill       = state.elevationGainM > state.elevationLossM + 10.0

        when {
            onPaceFraction >= 0.7 ->
                suggestions += "Excellent session! You stayed well within your target zone."

            tooSlowFraction > 0.5 -> {
                // Predominantly too slow
                if (state.lissType == LissType.RACKING) {
                    if (!hasElevation || moreDownhill) {
                        suggestions += "Consider increasing your load or choosing routes with more uphill sections."
                    } else if (moreUphill) {
                        suggestions += "Great effort on the climbs! Consider a slight weight increase on flat routes."
                    } else {
                        suggestions += "Consider increasing your load or pace to stay in target zone."
                    }
                } else {
                    // Running
                    if (!hasElevation || moreDownhill) {
                        suggestions += "Consider raising your target pace range or increasing session intensity."
                    } else if (moreUphill) {
                        suggestions += "Uphill sections slowed your pace — your effort was likely higher than speed shows. Consider flatter routes for speed work."
                    } else {
                        suggestions += "Consider raising your target pace range slightly."
                    }
                }
            }

            tooFastFraction > 0.5 -> {
                // Predominantly too fast
                if (state.lissType == LissType.RACKING) {
                    suggestions += "Consider reducing your load or slowing your pace to stay in the target zone."
                } else {
                    suggestions += "Consider lowering your target pace range or reducing session intensity."
                }
            }

            else -> {
                // Mixed — no dominant bucket
                suggestions += "Your session was varied. Try to maintain a steadier pace next time."
            }
        }

        // Elevation-specific bonus advice
        if (moreUphill && state.lissType == LissType.RACKING) {
            suggestions += "Carrying load uphill increases cardiovascular demand significantly — well done!"
        }
        if (moreDownhill) {
            suggestions += "Downhill sections reduce cardiovascular load. Plan more level or uphill routes for a greater challenge."
        }
    }

    if (state.trainingType == TrainingType.HII) {
        val completed = state.currentInterval >= state.totalIntervals
        if (completed) {
            suggestions += "All intervals completed — great discipline!"
        } else {
            suggestions += "You stopped before completing all intervals. Consider reducing interval duration next time."
        }
    }

    return suggestions
}
