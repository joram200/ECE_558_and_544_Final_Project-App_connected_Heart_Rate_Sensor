package edu.pdx.joram2.cardiotraining.ui.screen

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import edu.pdx.joram2.cardiotraining.data.SettingsUiState
import java.time.LocalDate

@Composable
fun SettingsScreen(
    state                  : SettingsUiState,
    onMonitorEnabledChanged: (Boolean) -> Unit,
    onBrokerHostChanged    : (String)  -> Unit,
    onBrokerPortChanged    : (Int)     -> Unit,
    onDateOfBirthChanged   : (String)  -> Unit,
    onBack                 : ()        -> Unit
) {
    // Local text state — committed to DataStore on focus loss only.
    // Keyed on the persisted value so they reset if settings change externally.
    var hostText by remember(state.brokerHost)   { mutableStateOf(state.brokerHost) }
    var portText by remember(state.brokerPort)   { mutableStateOf(state.brokerPort.toString()) }
    var dobText  by remember(state.dateOfBirth)  { mutableStateOf(state.dateOfBirth) }

    Column(
        modifier            = Modifier
            .fillMaxSize()
            .padding(16.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(12.dp)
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
                text  = "Settings",
                style = MaterialTheme.typography.headlineMedium
            )
        }

        HorizontalDivider()

        // ── Profile ───────────────────────────────────────────
        // Date of birth is used to compute max heart rate (220 − age),
        // which determines the HR target zones for all session types.
        Text("Profile", style = MaterialTheme.typography.labelLarge)
        OutlinedTextField(
            value         = dobText,
            onValueChange = { dobText = it },
            label         = { Text("Date of Birth (YYYY-MM-DD)") },
            singleLine    = true,
            modifier      = Modifier
                .fillMaxWidth()
                .onFocusChanged { focus ->
                    if (!focus.isFocused) {
                        val valid = try { LocalDate.parse(dobText); true }
                                    catch (_: Exception) { false }
                        if (valid) onDateOfBirthChanged(dobText.trim())
                        else       dobText = state.dateOfBirth
                    }
                }
        )

        HorizontalDivider()

        // ── Biometric Monitor toggle ──────────────────────────
        Text("Biometric Monitor", style = MaterialTheme.typography.labelLarge)
        Row(
            modifier              = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment     = Alignment.CenterVertically
        ) {
            Text(
                text  = if (state.monitorEnabled) "Enabled" else "Disabled",
                style = MaterialTheme.typography.bodyMedium
            )
            Switch(
                checked         = state.monitorEnabled,
                onCheckedChange = onMonitorEnabledChanged
            )
        }

        HorizontalDivider()

        // ── MQTT Broker configuration ─────────────────────────
        Text("MQTT Broker", style = MaterialTheme.typography.labelLarge)

        OutlinedTextField(
            value         = hostText,
            onValueChange = { hostText = it },
            label         = { Text("Broker IP / Hostname") },
            singleLine    = true,
            modifier      = Modifier
                .fillMaxWidth()
                .onFocusChanged { focus ->
                    if (!focus.isFocused) {
                        val trimmed = hostText.trim()
                        if (trimmed.isNotEmpty()) onBrokerHostChanged(trimmed)
                        else hostText = state.brokerHost
                    }
                }
        )

        OutlinedTextField(
            value           = portText,
            onValueChange   = { portText = it },
            label           = { Text("Port") },
            singleLine      = true,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
            modifier        = Modifier
                .fillMaxWidth()
                .onFocusChanged { focus ->
                    if (!focus.isFocused) {
                        val parsed = portText.toIntOrNull()
                        if (parsed != null && parsed in 1..65535) onBrokerPortChanged(parsed)
                        else portText = state.brokerPort.toString()
                    }
                }
        )

        Spacer(Modifier.weight(1f))
    }
}
