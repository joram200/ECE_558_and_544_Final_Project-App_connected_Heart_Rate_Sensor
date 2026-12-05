package edu.pdx.joram2.cardiotraining.ui.util

import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.runtime.Composable
import androidx.compose.ui.res.painterResource
import edu.pdx.joram2.cardiotraining.R

/**
 * Icon button that navigates to the Debug Console.
 * Only rendered when [onClick] is non-null (i.e., debug console feature is enabled).
 */
@Composable
fun DebugConsoleIconButton(onClick: (() -> Unit)?) {
    if (onClick == null) return
    IconButton(onClick = onClick) {
        Icon(
            painter            = painterResource(R.drawable.ic_debug_console),
            contentDescription = "Debug Console"
        )
    }
}
