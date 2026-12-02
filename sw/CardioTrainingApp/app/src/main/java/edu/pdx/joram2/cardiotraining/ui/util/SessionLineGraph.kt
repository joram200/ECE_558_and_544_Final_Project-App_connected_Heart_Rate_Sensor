package edu.pdx.joram2.cardiotraining.ui.util

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.unit.dp

/**
 * Draws a segmented line chart for session time-series (or distance-series) data.
 *
 * Both axes use [Float] so the same composable covers:
 * - HR / Speed charts  (x = offsetMs.toFloat(), y = value)
 * - Terrain profile    (x = distanceMiles.toFloat(), y = altitudeDeltaM.toFloat())
 *
 * @param title          Label shown above the graph.
 * @param samples        (x, y) pairs sorted by x.
 * @param colorFor       Returns the segment colour given the data-space (x, y) of the
 *                       segment's start point.  Callers that only need y can ignore x
 *                       with `{ _, y -> … }`.  Callers that need x (e.g. HII interval
 *                       colouring keyed on offsetMs) can use both.
 * @param yUnit          Unit string shown on the y-axis labels (e.g. "bpm", "mph", "m").
 * @param yZeroLine      If true, a faint zero line is drawn across the graph (useful for
 *                       terrain profiles where y = 0 is level ground).
 * @param legend         Optional list of (label, colour) entries shown below the graph.
 * @param modifier       Applied to the outer Column.
 */
@Composable
fun SessionLineGraph(
    title      : String,
    samples    : List<Pair<Float, Float>>,
    colorFor   : (x: Float, y: Float) -> Color,
    yUnit      : String = "",
    yZeroLine  : Boolean = false,
    legend     : List<Pair<String, Color>> = emptyList(),
    modifier   : Modifier = Modifier
) {
    if (samples.size < 2) return

    val xMin  = samples.first().first
    val xMax  = samples.last().first.coerceAtLeast(xMin + 1f)
    val yMin  = samples.minOf { it.second }
    val yMax  = samples.maxOf { it.second }.coerceAtLeast(yMin + 1f)
    val yRange = yMax - yMin

    Column(modifier = modifier) {
        Text(
            text  = title,
            style = MaterialTheme.typography.titleSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )
        Text(
            text  = "${"%.1f".format(yMax)} $yUnit",
            style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )

        Canvas(
            modifier = Modifier
                .fillMaxWidth()
                .height(120.dp)
        ) {
            if (yZeroLine && yMin < 0f && yMax > 0f) {
                // faint zero reference line
                val y0 = size.height - ((0f - yMin) / yRange * size.height)
                drawLine(
                    color       = Color.Gray.copy(alpha = 0.35f),
                    start       = Offset(0f, y0),
                    end         = Offset(size.width, y0),
                    strokeWidth = 1.dp.toPx()
                )
            }
            drawGraph(samples, xMin, xMax, yMin, yRange, colorFor)
        }

        Text(
            text  = "${"%.1f".format(yMin)} $yUnit",
            style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )

        if (legend.isNotEmpty()) {
            Row(
                modifier          = Modifier.padding(top = 4.dp),
                verticalAlignment = Alignment.CenterVertically
            ) {
                legend.forEachIndexed { index, (label, colour) ->
                    if (index > 0) Spacer(Modifier.width(12.dp))
                    Canvas(modifier = Modifier.size(10.dp)) {
                        drawCircle(color = colour, radius = size.minDimension / 2f)
                    }
                    Spacer(Modifier.width(4.dp))
                    Text(
                        text  = label,
                        style = MaterialTheme.typography.labelSmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }
        }
    }
}

private fun DrawScope.drawGraph(
    samples    : List<Pair<Float, Float>>,
    xMin       : Float,
    xMax       : Float,
    yMin       : Float,
    yRange     : Float,
    colorFor   : (x: Float, y: Float) -> Color
) {
    val w           = size.width
    val h           = size.height
    val strokeWidth = 2.5.dp.toPx()
    val xRange      = xMax - xMin

    for (i in 0 until samples.size - 1) {
        val (x1, y1) = samples[i]
        val (x2, y2) = samples[i + 1]

        val cx1 = (x1 - xMin) / xRange * w
        val cy1 = h - ((y1 - yMin) / yRange * h)
        val cx2 = (x2 - xMin) / xRange * w
        val cy2 = h - ((y2 - yMin) / yRange * h)

        drawLine(
            color       = colorFor(x1, y1),
            start       = Offset(cx1, cy1.coerceIn(0f, h)),
            end         = Offset(cx2, cy2.coerceIn(0f, h)),
            strokeWidth = strokeWidth,
            cap         = StrokeCap.Round
        )
    }
}
