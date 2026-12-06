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
import java.net.Inet4Address
import java.net.InetAddress
import java.nio.ByteBuffer

/**
 * Application-scoped MQTT client.
 *
 * Connects to the HiveMQ v5 broker whose address is stored in [SettingsRepository].
 * - Subscribes to [TOPIC_BIOMETRICS] and parses incoming BPM readings into [liveBpm].
 * - Exposes [publishToSession] for outgoing payloads on [TOPIC_SESSION].
 *
 * Architecture notes (Milestone 10):
 *   - Pace status is computed entirely by the app; the monitor publishes BPM only.
 *   - The [TOPIC_SESSION] protocol is a single boolean field:
 *       {"run": true}   — published at session start so the monitor begins sampling.
 *       {"run": false}  — published at session end so the monitor stops sampling.
 *     All training-zone parameters were removed from the topic payload because pace
 *     status determination no longer resides on the monitor.
 *
 * Lifecycle:
 *   onStartSession() → connectIfEnabled()   (no-op when monitorEnabled = false)
 *   onStopSession()  → disconnect()         (publishes {"run":false} before teardown)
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
     * @param sessionPayload If provided, published to [TOPIC_SESSION] immediately
     *   after the connection handshake succeeds, ensuring the monitor receives the
     *   run signal even though the connect is asynchronous.  Pass `{"run":true}`.
     */
    fun connectIfEnabled(sessionPayload: String? = null) {
        if (!monitorEnabled) return
        if (isConnected.value) {
            sessionPayload?.let { publishToSession(it) }
            return
        }
        connect(brokerHost, brokerPort, sessionPayload)
    }

    /**
     * Publishes `{"run":false}` to [TOPIC_SESSION] so the monitor stops sampling,
     * then tears down the broker connection and resets [liveBpm] and [isConnected].
     */
    fun disconnect() {
        // Notify the monitor that the session has ended before closing the connection.
        if (isConnected.value) publishToSession("""{"run":false}""")
        client?.disconnect()
        client            = null
        isConnected.value = false
        liveBpm.value     = 0
    }

    /**
     * Optional callback fired for each MQTT pub/receive event.
     * Set by [CardioTrainingApp] after both repositories are created to wire the
     * debug console without introducing a constructor dependency cycle.
     */
    var onConsoleLog: ((ConsoleLogEntry) -> Unit)? = null

    /**
     * Publishes [payload] to [TOPIC_SESSION].
     * Expected values: `{"run":true}` at session start, `{"run":false}` at session end.
     * Silent no-op when not connected.
     */
    fun publishToSession(payload: String) {
        val c = client ?: return
        if (!isConnected.value) return
        c.publishWith()
            .topic(TOPIC_SESSION)
            .payload(payload.toByteArray(Charsets.UTF_8))
            .qos(MqttQos.AT_LEAST_ONCE)
            .send()
        onConsoleLog?.invoke(
            ConsoleLogEntry(
                timestamp = System.currentTimeMillis(),
                message   = "PUB $TOPIC_SESSION  $payload",
                type      = ConsoleLogEntry.Type.MQTT_PUB
            )
        )
    }

    // ── Internal ──────────────────────────────────────────────────────────────

    private fun connect(host: String, port: Int, sessionPayload: String? = null) {
        // Resolve hostname to an IPv4 address before building the client.
        // The HiveMQ Netty layer picks the first DNS result, which is often IPv6; many
        // networks (e.g. university Wi-Fi) don't route IPv6 to the public broker, causing
        // a 10-second ConnectTimeoutException.  Resolving here on the IO dispatcher and
        // passing the IPv4 InetAddress directly bypasses the in-client DNS lookup entirely.
        scope.launch {
            val resolvedAddress: InetAddress? = try {
                InetAddress.getAllByName(host).filterIsInstance<Inet4Address>().firstOrNull()
            } catch (_: Exception) { null }

            val displayAddr = resolvedAddress?.hostAddress ?: host

            val builder = MqttClient.builder()
                .useMqttVersion5()
                .serverPort(port)
            val c = (if (resolvedAddress != null) builder.serverHost(resolvedAddress)
                     else builder.serverHost(host))
                .buildAsync()
            client = c

            onConsoleLog?.invoke(ConsoleLogEntry(System.currentTimeMillis(),
                "Connecting to $host ($displayAddr):$port…", ConsoleLogEntry.Type.INFO))

            c.connectWith()
                .cleanStart(true)
                .send()
                .whenComplete { _, err ->
                    if (err != null) {
                        onConsoleLog?.invoke(ConsoleLogEntry(System.currentTimeMillis(),
                            "Connection failed: ${err.message}", ConsoleLogEntry.Type.ERROR))
                        return@whenComplete
                    }
                    isConnected.value = true
                    onConsoleLog?.invoke(ConsoleLogEntry(System.currentTimeMillis(),
                        "Connected to $host:$port", ConsoleLogEntry.Type.INFO))
                    subscribeToTopics(c)
                    sessionPayload?.let { publishToSession(it) }
                }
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
     * Parses the biometrics payload published by the monitor and updates [liveBpm].
     *
     * The monitor is responsible only for heart-rate sampling; pace status is computed
     * entirely by the app (see TrainingSession.updatePaceStatus).
     *
     * Accepted formats:
     *   - Plain integer:   "72"         → liveBpm = 72
     *   - JSON:            {"bpm": 72}  → liveBpm = 72
     *
     * Any unrecognised format is silently ignored.
     */
    private fun parsePayload(text: String) {
        // Log the raw receive event regardless of format
        onConsoleLog?.invoke(
            ConsoleLogEntry(
                timestamp = System.currentTimeMillis(),
                message   = "RCV $TOPIC_BIOMETRICS  ${text.take(80)}${if (text.length > 80) "…" else ""}",
                type      = ConsoleLogEntry.Type.MQTT_RCV
            )
        )
        // Plain integer
        text.trim().toIntOrNull()?.let { bpm ->
            liveBpm.value = bpm
            return
        }
        // JSON object
        try {
            liveBpm.value = JSONObject(text).getInt("bpm")
        } catch (_: Exception) {
            // malformed payload — ignore
        }
    }

    // ── Topics ────────────────────────────────────────────────────────────────

    companion object {
        const val TOPIC_BIOMETRICS = "psu/ece/544_558/cardio/biometrics"
        const val TOPIC_SESSION    = "psu/ece/544_558/cardio/session"
    }
}
