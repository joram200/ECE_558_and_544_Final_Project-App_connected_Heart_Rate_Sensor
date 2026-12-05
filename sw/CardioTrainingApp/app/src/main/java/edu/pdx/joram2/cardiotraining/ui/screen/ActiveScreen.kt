package edu.pdx.joram2.cardiotraining.ui.screen

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.ui.graphics.Color
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import edu.pdx.joram2.cardiotraining.ui.util.DebugConsoleIconButton
import edu.pdx.joram2.cardiotraining.data.SessionUiState
import edu.pdx.joram2.cardiotraining.data.TrainingType
import edu.pdx.joram2.cardiotraining.data.LissType
import edu.pdx.joram2.cardiotraining.data.domain.PaceStatus
import edu.pdx.joram2.cardiotraining.ui.util.buildSessionSubtitleFromState
import edu.pdx.joram2.cardiotraining.ui.util.buildSessionTitleFromState
import edu.pdx.joram2.cardiotraining.ui.util.formatDistance
import edu.pdx.joram2.cardiotraining.ui.util.formatElapsed
import edu.pdx.joram2.cardiotraining.ui.util.formatPaceStatus
import edu.pdx.joram2.cardiotraining.ui.util.formatSpeed
import edu.pdx.joram2.cardiotraining.ui.util.formatWeight
import edu.pdx.joram2.cardiotraining.ui.util.paceStatusColor

@Composable
fun ActiveScreen(
    state               : SessionUiState,
    onStop              : () -> Unit,
    onDebugConsoleClick : (() -> Unit)? = null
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
            // ── Session header ────────────────────────────────────
            Row(
                modifier              = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment     = Alignment.CenterVertically
            ) {
                Text(
                    text     = buildSessionTitleFromState(state),
                    style    = MaterialTheme.typography.headlineMedium,
                    modifier = Modifier.weight(1f)
                )
                DebugConsoleIconButton(onClick = onDebugConsoleClick)
            }
            Text(
                text  = buildSessionSubtitleFromState(state),
                style = MaterialTheme.typography.titleMedium
            )

            HorizontalDivider()

            // ── Large elapsed clock ───────────────────────────────
            Text(
                text  = formatElapsed(state.elapsedTimeMs),
                style = MaterialTheme.typography.displayMedium
            )
            Text("Set — ${formatElapsed(state.durationSetMs)}")

            HorizontalDivider()

            // ── LISS live metrics ─────────────────────────────────
            if (state.trainingType == TrainingType.LISS) {
                Text("Pace — ${formatSpeed(state.currentSpeedMph, state.unitSystem)}")
                Text(
                    text  = formatPaceStatus(state.paceStatus),
                    color = paceStatusColor(state.paceStatus),
                    style = MaterialTheme.typography.bodyLarge
                )
                Text("Distance ${formatDistance(state.distanceMiles, state.unitSystem)}")
                if (state.lissType == LissType.RACKING) {
                    Text("Weight — ${formatWeight(state.rackingWeightLbs, state.unitSystem)}")
                }

                // ── Elevation (barometer) ─────────────────────────
                if (state.isBarometerActive) {
                    HorizontalDivider()
                    Text(
                        text  = "Elevation",
                        style = MaterialTheme.typography.titleSmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                    Text("↑ ${"%.1f".format(state.elevationGainM)} m gained")
                    Text("↓ ${"%.1f".format(state.elevationLossM)} m lost")
                }
            }

            // ── HII live metrics ──────────────────────────────────
            if (state.trainingType == TrainingType.HII) {
                val phaseColor = if (state.isResting) Color(0xFF1565C0) else Color(0xFF2E7D32)
                Text(
                    text  = if (state.isResting) "Rest — Interval ${state.currentInterval} complete"
                            else                 "Work — Interval ${state.currentInterval} / ${state.totalIntervals}",
                    color = phaseColor,
                    style = MaterialTheme.typography.titleLarge
                )
                if (state.totalIntervals > 0 && state.durationSetMs > 0L) {
                    val phaseDurationMs  = state.durationSetMs / (state.totalIntervals * 2)
                    val phaseRemainingMs = phaseDurationMs - (state.elapsedTimeMs % phaseDurationMs)
                    val nextLabel = if (state.isResting) "Next interval" else "Rest"
                    Text("$nextLabel in ${formatElapsed(phaseRemainingMs)}")
                }
                // During rest: show interval-end HR and progression evaluation
                if (state.isResting && state.lastIntervalEndBpm > 0) {
                    val evalColor = when (state.paceStatus) {
                        PaceStatus.ON_PACE  -> Color(0xFF2E7D32)
                        PaceStatus.TOO_SLOW -> Color(0xFF1565C0)
                        PaceStatus.TOO_FAST -> Color(0xFFC62828)
                    }
                    Text(
                        text  = "End HR: ${state.lastIntervalEndBpm} bpm",
                        style = MaterialTheme.typography.titleMedium
                    )
                    Text(
                        text = when (state.paceStatus) {
                            PaceStatus.ON_PACE  -> "▲ Progressive — HR built on previous interval"
                            PaceStatus.TOO_SLOW -> "▼ Regressed — HR lower than previous interval"
                            PaceStatus.TOO_FAST -> "⚡ Target ceiling hit — reduce intensity"
                        },
                        color = evalColor,
                        style = MaterialTheme.typography.bodyLarge
                    )
                }
            }

            // ── Heart rate monitor ────────────────────────────────
            if (state.isMonitorConnected) {
                HorizontalDivider()
                Text(
                    text  = "Heart Rate",
                    style = MaterialTheme.typography.titleSmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                if (state.currentBpm > 0) {
                    val bpmColor = when {
                        state.hrTargetMin > 0 && state.currentBpm < state.hrTargetMin -> Color(0xFF1565C0) // too slow — blue
                        state.hrTargetMax > 0 && state.currentBpm > state.hrTargetMax -> Color(0xFFC62828) // too fast — red
                        else -> Color(0xFF2E7D32)                                                           // on target — green
                    }
                    Text(
                        text  = "${state.currentBpm} bpm",
                        style = MaterialTheme.typography.displaySmall,
                        color = bpmColor
                    )
                    if (state.hrTargetMin > 0 && state.hrTargetMax > 0) {
                        Text(
                            text  = "Target: ${state.hrTargetMin}–${state.hrTargetMax} bpm",
                            style = MaterialTheme.typography.bodyMedium,
                            color = MaterialTheme.colorScheme.onSurfaceVariant
                        )
                    }
                } else {
                    Text(
                        text  = "Monitor connected — awaiting data…",
                        style = MaterialTheme.typography.bodyLarge
                    )
                }
            }
        }

        // ── Stop button (pinned at bottom) ────────────────────
        Button(
            onClick  = onStop,
            modifier = Modifier
                .fillMaxWidth()
                .padding(top = 8.dp),
            colors   = ButtonDefaults.buttonColors(
                containerColor = MaterialTheme.colorScheme.error
            )
        ) { Text("Stop") }
    }
}
