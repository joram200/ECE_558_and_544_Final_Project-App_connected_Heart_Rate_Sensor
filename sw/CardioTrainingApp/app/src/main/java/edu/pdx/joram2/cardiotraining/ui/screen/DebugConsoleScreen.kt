package edu.pdx.joram2.cardiotraining.ui.screen

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material3.Card
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import edu.pdx.joram2.cardiotraining.data.ConsoleLogEntry
import edu.pdx.joram2.cardiotraining.data.MqttRepository
import java.time.Instant
import java.time.ZoneId
import java.time.format.DateTimeFormatter

private val TIME_FMT: DateTimeFormatter = DateTimeFormatter
    .ofPattern("HH:mm:ss")
    .withZone(ZoneId.systemDefault())

private fun formatTime(ms: Long): String = TIME_FMT.format(Instant.ofEpochMilli(ms))

@Composable
fun DebugConsoleScreen(
    entries            : List<ConsoleLogEntry>,
    savedLogText       : String,
    isMonitorConnected : Boolean,
    onBack             : () -> Unit
) {
    val lastPub = entries.lastOrNull { it.type == ConsoleLogEntry.Type.MQTT_PUB }
    val lastRcv = entries.lastOrNull { it.type == ConsoleLogEntry.Type.MQTT_RCV }

    val listState = rememberLazyListState()
    LaunchedEffect(entries.size) {
        if (entries.isNotEmpty()) listState.animateScrollToItem(entries.size - 1)
    }

    Column(modifier = Modifier.fillMaxSize()) {

        // ── Top bar ───────────────────────────────────────────────────
        Row(
            modifier          = Modifier
                .fillMaxWidth()
                .padding(horizontal = 4.dp, vertical = 8.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            IconButton(onClick = onBack) {
                Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = "Back")
            }
            Text(
                text     = "Debug Console",
                style    = MaterialTheme.typography.headlineMedium,
                modifier = Modifier.weight(1f)
            )
            val connColor = if (isMonitorConnected) Color(0xFF4CAF50) else Color(0xFF9E9E9E)
            Text(
                text  = if (isMonitorConnected) "● Connected" else "● Disconnected",
                style = MaterialTheme.typography.labelSmall,
                color = connColor
            )
            Spacer(Modifier.width(8.dp))
        }

        HorizontalDivider()

        // ── MQTT Topics table ─────────────────────────────────────────
        Card(modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 8.dp, vertical = 6.dp)
        ) {
            Column(
                modifier            = Modifier.padding(10.dp),
                verticalArrangement = Arrangement.spacedBy(4.dp)
            ) {
                Text("MQTT Topics", style = MaterialTheme.typography.labelLarge)
                Spacer(Modifier.height(2.dp))
                MqttTopicRow(
                    direction = "↑ PUB",
                    topic     = MqttRepository.TOPIC_SESSION,
                    lastEntry = lastPub,
                    dirColor  = Color(0xFF64B5F6)
                )
                HorizontalDivider()
                MqttTopicRow(
                    direction = "↓ RCV",
                    topic     = MqttRepository.TOPIC_BIOMETRICS,
                    lastEntry = lastRcv,
                    dirColor  = Color(0xFF81C784)
                )
            }
        }

        // ── Live Log ──────────────────────────────────────────────────
        Text(
            text     = "Live Log",
            style    = MaterialTheme.typography.labelLarge,
            modifier = Modifier.padding(horizontal = 12.dp, vertical = 4.dp)
        )
        LazyColumn(
            state    = listState,
            modifier = Modifier
                .weight(1f)
                .fillMaxWidth()
                .background(Color(0xFF1E1E1E))
                .padding(horizontal = 8.dp, vertical = 4.dp)
        ) {
            items(entries) { entry ->
                Text(
                    text     = "[${formatTime(entry.timestamp)}] ${entry.type.name.padEnd(8)} ${entry.message}",
                    color    = entryColor(entry.type),
                    style    = MaterialTheme.typography.bodySmall.copy(
                        fontFamily = FontFamily.Monospace,
                        fontSize   = 11.sp
                    ),
                    modifier = Modifier.padding(vertical = 1.dp)
                )
            }
        }

        // ── Last Session Log ──────────────────────────────────────────
        if (savedLogText.isNotEmpty()) {
            HorizontalDivider()
            Text(
                text     = "Last Session Log",
                style    = MaterialTheme.typography.labelLarge,
                modifier = Modifier.padding(horizontal = 12.dp, vertical = 4.dp)
            )
            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .height(150.dp)
                    .background(Color(0xFF121212))
            ) {
                Column(
                    modifier = Modifier
                        .fillMaxSize()
                        .verticalScroll(rememberScrollState())
                        .padding(8.dp)
                ) {
                    Text(
                        text  = savedLogText,
                        color = Color(0xFFBBBBBB),
                        style = MaterialTheme.typography.bodySmall.copy(
                            fontFamily = FontFamily.Monospace,
                            fontSize   = 10.sp
                        )
                    )
                }
            }
        }
    }
}

@Composable
private fun MqttTopicRow(
    direction : String,
    topic     : String,
    lastEntry : ConsoleLogEntry?,
    dirColor  : Color
) {
    Row(
        modifier          = Modifier
            .fillMaxWidth()
            .padding(vertical = 2.dp),
        verticalAlignment = Alignment.Top
    ) {
        Text(
            text     = direction,
            color    = dirColor,
            style    = MaterialTheme.typography.labelSmall,
            modifier = Modifier.width(44.dp)
        )
        Spacer(Modifier.width(4.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                text  = topic,
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )
            if (lastEntry != null) {
                // Strip the "PUB cardio/session  " or "RCV cardio/biometrics  " prefix
                val payload = lastEntry.message.substringAfter("  ").take(60)
                Text(
                    text  = payload,
                    style = MaterialTheme.typography.bodySmall.copy(
                        fontFamily = FontFamily.Monospace,
                        fontSize   = 10.sp
                    ),
                    color = MaterialTheme.colorScheme.onSurface
                )
            } else {
                Text(
                    text  = "—",
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.outline
                )
            }
        }
        if (lastEntry != null) {
            Text(
                text  = formatTime(lastEntry.timestamp),
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.outline
            )
        }
    }
}

private fun entryColor(type: ConsoleLogEntry.Type): Color = when (type) {
    ConsoleLogEntry.Type.ERROR    -> Color(0xFFEF9A9A)
    ConsoleLogEntry.Type.WARNING  -> Color(0xFFFFF176)
    ConsoleLogEntry.Type.MQTT_PUB -> Color(0xFF80DEEA)
    ConsoleLogEntry.Type.MQTT_RCV -> Color(0xFFA5D6A7)
    ConsoleLogEntry.Type.INFO     -> Color(0xFFBBBBBB)
}
