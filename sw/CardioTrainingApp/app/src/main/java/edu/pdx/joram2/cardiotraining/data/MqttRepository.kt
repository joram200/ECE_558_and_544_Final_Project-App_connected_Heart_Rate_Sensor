package edu.pdx.joram2.cardiotraining.data

import com.hivemq.client.mqtt.MqttClient
import com.hivemq.client.mqtt.datatypes.MqttQos
import com.hivemq.client.mqtt.mqtt5.Mqtt5AsyncClient
import edu.pdx.joram2.cardiotraining.data.domain.PaceStatus
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.launch
import org.json.JSONObject
import java.nio.ByteBuffer

/**
 * Application-scoped MQTT client.
 *
 * Connects to the HiveMQ v5 broker whose address is stored in [SettingsRepository].
 * - Subscribes to [TOPIC_BIOMETRICS] and parses incoming BPM readings into [liveBpm].
 * - Exposes [publishSessionConfig] for outgoing session payloads on [TOPIC_SESSION].
 *
 * Lifecycle:
 *   onStartSession() → connectIfEnabled()   (no-op when monitorEnabled = false)
 *   onStopSession()  → disconnect()
 */
class MqttRepository(settingsRepository: SettingsRepository) {

    // ── Published state ───────────────────────────────────────────────────────

    /** Latest BPM received from the biometric monitor; 0 when no session / not connected. */
    val liveBpm     : MutableStateFlow<Int>          = MutableStateFlow(0)

    /**
     * Pace status reported by the FPGA in the most recent biometrics payload, or null if
     * the payload contained only a BPM value (plain integer or JSON without "paceStatus").
     *
     * When non-null this value takes precedence over the app-computed pace status
     * (FPGA-override).  The FPGA derives this from the hrTargetMin/hrTargetMax values
     * sent in the session-config payload at session start.
     *
     * Expected JSON field: "paceStatus" with values "ON_PACE" | "TOO_FAST" | "TOO_SLOW".
     */
    val livePaceStatus : MutableStateFlow<PaceStatus?> = MutableStateFlow(null)

    /** True while an MQTT session is active and the connection handshake succeeded. */
    val isConnected : MutableStateFlow<Boolean>      = MutableStateFlow(false)

    // ── Settings shadow ───────────────────────────────────────────────────────

    // Shadowed here so connectIfEnabled() can be called synchronously from the ViewModel.
    // Values are populated eagerly via the init coroutines below.
    private var monitorEnabled = false
    private var brokerHost     = SettingsRepository.DEFAULT_BROKER_HOST
    private var brokerPort     = SettingsRepository.DEFAULT_BROKER_PORT

    private val scope  = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private var client : Mqtt5AsyncClient? = null

    init {
        scope.launch { settingsRepository.monitorEnabled.collect { monitorEnabled = it } }
        scope.launch { settingsRepository.brokerHost.collect     { brokerHost     = it } }
        scope.launch { settingsRepository.brokerPort.collect     { brokerPort     = it } }
    }

    // ── Public API ────────────────────────────────────────────────────────────

    /**
     * Connects to the broker and subscribes to [TOPIC_BIOMETRICS].
     * No-op if [monitorEnabled] is false in Settings.
     *
     * @param sessionConfigJson If provided, published to [TOPIC_SESSION] immediately
     *   after the connection handshake succeeds, ensuring the FPGA receives the
     *   session config even though the connect is asynchronous.
     */
    fun connectIfEnabled(sessionConfigJson: String? = null) {
        if (!monitorEnabled) return
        if (isConnected.value) {
            sessionConfigJson?.let { publishSessionConfig(it) }
            return
        }
        connect(brokerHost, brokerPort, sessionConfigJson)
    }

    /** Disconnects from the broker and resets [liveBpm], [livePaceStatus], and [isConnected]. */
    fun disconnect() {
        client?.disconnect()
        client               = null
        isConnected.value    = false
        liveBpm.value        = 0
        livePaceStatus.value = null
    }

    /**
     * Publishes [payload] to [TOPIC_SESSION].
     * Silent no-op when not connected.
     */
    fun publishSessionConfig(payload: String) {
        val c = client ?: return
        if (!isConnected.value) return
        c.publishWith()
            .topic(TOPIC_SESSION)
            .payload(payload.toByteArray(Charsets.UTF_8))
            .qos(MqttQos.AT_LEAST_ONCE)
            .send()
    }

    // ── Internal ──────────────────────────────────────────────────────────────

    private fun connect(host: String, port: Int, sessionConfigJson: String? = null) {
        val c = MqttClient.builder()
            .useMqttVersion5()
            .serverHost(host)
            .serverPort(port)
            .buildAsync()
        client = c

        c.connectWith()
            .cleanStart(true)
            .send()
            .whenComplete { _, err ->
                if (err != null) return@whenComplete   // connection failed; will retry on next session
                isConnected.value = true
                subscribeToTopics(c)
                sessionConfigJson?.let { publishSessionConfig(it) }
            }
    }

    private fun subscribeToTopics(c: Mqtt5AsyncClient) {
        c.subscribeWith()
            .topicFilter(TOPIC_BIOMETRICS)
            .qos(MqttQos.AT_MOST_ONCE)
            .callback { publish ->
                val buf: ByteBuffer = publish.payload.orElse(null) ?: return@callback
                val bytes = ByteArray(buf.remaining()).also { buf.get(it) }
                parsePayload(String(bytes, Charsets.UTF_8))
            }
            .send()
    }

    /**
     * Parses the biometrics payload published by the ESP32/FPGA and updates
     * [liveBpm] and [livePaceStatus].
     *
     * Accepted formats:
     *   - Plain integer:              "72"
     *     → liveBpm = 72, livePaceStatus = null (FPGA-override inactive)
     *   - JSON without paceStatus:    {"bpm": 72}
     *     → liveBpm = 72, livePaceStatus = null
     *   - JSON with paceStatus:       {"bpm": 72, "paceStatus": "TOO_FAST"}
     *     → liveBpm = 72, livePaceStatus = PaceStatus.TOO_FAST (FPGA-override active)
     *
     * Valid "paceStatus" values: "ON_PACE", "TOO_FAST", "TOO_SLOW".
     * Any unrecognised value is treated as null (app falls back to its own computation).
     */
    private fun parsePayload(text: String) {
        // Plain integer — no paceStatus
        text.trim().toIntOrNull()?.let { bpm ->
            liveBpm.value        = bpm
            livePaceStatus.value = null
            return
        }
        // JSON object
        try {
            val json = JSONObject(text)
            liveBpm.value        = json.getInt("bpm")
            livePaceStatus.value = when (json.optString("paceStatus", "")) {
                "ON_PACE"  -> PaceStatus.ON_PACE
                "TOO_FAST" -> PaceStatus.TOO_FAST
                "TOO_SLOW" -> PaceStatus.TOO_SLOW
                else       -> null
            }
        } catch (_: Exception) {
            // malformed payload — ignore
        }
    }

    // ── Topics ────────────────────────────────────────────────────────────────

    companion object {
        const val TOPIC_BIOMETRICS = "cardio/biometrics"
        const val TOPIC_SESSION    = "cardio/session"
    }
}
