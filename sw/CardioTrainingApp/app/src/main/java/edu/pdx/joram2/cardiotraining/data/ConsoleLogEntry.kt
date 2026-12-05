package edu.pdx.joram2.cardiotraining.data

/**
 * A single entry in the debug console log.
 *
 * [timestamp] — wall-clock ms when the event occurred.
 * [message]   — human-readable description of the event.
 * [type]      — determines display colour and icon in the console UI.
 */
data class ConsoleLogEntry(
    val timestamp : Long,
    val message   : String,
    val type      : Type
) {
    enum class Type {
        ERROR,     // logcat E-level line
        WARNING,   // logcat W-level line
        MQTT_PUB,  // app published a payload to an MQTT topic
        MQTT_RCV,  // app received a payload on an MQTT topic
        INFO       // connection events, lifecycle notices
    }
}
