package edu.pdx.joram2.cardiotraining.data

import com.hivemq.client.mqtt.MqttClient
import com.hivemq.client.mqtt.datatypes.MqttQos
import com.hivemq.client.mqtt.mqtt5.Mqtt5AsyncClient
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
    val liveBpm     : MutableStateFlow<Int>     = MutableStateFlow(0)

    /** True while an MQTT session is active and the connection handshake succeeded. */
    val isConnected : MutableStateFlow<Boolean> = MutableStateFlow(false)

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

    /** Disconnects from the broker and resets [liveBpm] and [isConnected]. */
    fun disconnect() {
        client?.disconnect()
        client          = null
        isConnected.value = false
        liveBpm.value     = 0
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
                parseBpm(String(bytes, Charsets.UTF_8))
                    ?.let { bpm -> liveBpm.value = bpm }
            }
            .send()
    }

    /**
     * Accepts two payload formats from the ESP32/FPGA:
     *   - Plain integer:   "72"
     *   - JSON object:     {"bpm": 72}
     */
    private fun parseBpm(text: String): Int? {
        text.trim().toIntOrNull()?.let { return it }
        return try {
            JSONObject(text).getInt("bpm")
        } catch (_: Exception) {
            null
        }
    }

    // ── Topics ────────────────────────────────────────────────────────────────

    companion object {
        const val TOPIC_BIOMETRICS = "cardio/biometrics"
        const val TOPIC_SESSION    = "cardio/session"
    }
}
