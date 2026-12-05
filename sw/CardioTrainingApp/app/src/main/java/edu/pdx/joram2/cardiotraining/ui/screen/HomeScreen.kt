package edu.pdx.joram2.cardiotraining.ui.screen

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material3.Button
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import edu.pdx.joram2.cardiotraining.ui.util.DebugConsoleIconButton

@Composable
fun HomeScreen(
    onSessionsClick     : () -> Unit,
    onArchiveClick      : () -> Unit,
    onSettingsClick     : () -> Unit,
    onDebugConsoleClick : (() -> Unit)? = null
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
    ) {
        // ── Title row with settings gear ──────────────────────
        Row(
            modifier              = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment     = Alignment.CenterVertically
        ) {
            Text(
                text  = "Cardio Training",
                style = MaterialTheme.typography.headlineMedium
            )
            DebugConsoleIconButton(onClick = onDebugConsoleClick)
            IconButton(onClick = onSettingsClick) {
                Icon(
                    imageVector        = Icons.Default.Settings,
                    contentDescription = "Settings"
                )
            }
        }

        Spacer(Modifier.weight(1f))

        // ── Navigation buttons ────────────────────────────────
        Button(
            onClick  = onSessionsClick,
            modifier = Modifier
                .fillMaxWidth()
                .height(72.dp)
        ) {
            Text("Sessions", style = MaterialTheme.typography.titleMedium)
        }

        Spacer(Modifier.height(16.dp))

        OutlinedButton(
            onClick  = onArchiveClick,
            modifier = Modifier
                .fillMaxWidth()
                .height(72.dp)
        ) {
            Text("Archive", style = MaterialTheme.typography.titleMedium)
        }

        Spacer(Modifier.weight(1f))
    }
}
