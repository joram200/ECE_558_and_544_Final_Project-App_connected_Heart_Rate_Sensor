package edu.pdx.joram2.cardiotraining.data

import android.content.Context
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import kotlinx.coroutines.flow.MutableStateFlow
import kotlin.math.ln

/**
 * Wraps the Android platform barometric pressure sensor (SensorManager.TYPE_PRESSURE).
 *
 * Used during LISS sessions to estimate elevation gain and loss via the barometric formula.
 * No-op on devices that lack a pressure sensor — [isActive] stays false.
 *
 * Usage:
 *   onStartSession() → start()
 *   onStopSession()  → stop()
 */
class BarometerRepository(context: Context) {

    /** Raw pressure from the device barometer in hPa; 0f when not active or no data yet. */
    val livePressureHpa: MutableStateFlow<Float> = MutableStateFlow(0f)

    /** True while the pressure sensor listener is registered. */
    val isActive: MutableStateFlow<Boolean> = MutableStateFlow(false)

    private val sensorManager =
        context.getSystemService(Context.SENSOR_SERVICE) as SensorManager

    private val pressureSensor: Sensor? =
        sensorManager.getDefaultSensor(Sensor.TYPE_PRESSURE)

    private val listener = object : SensorEventListener {
        override fun onSensorChanged(event: SensorEvent) {
            livePressureHpa.value = event.values[0]   // Android reports TYPE_PRESSURE in hPa
        }
        override fun onAccuracyChanged(sensor: Sensor, accuracy: Int) {}
    }

    /** Registers the pressure sensor listener. No-op if the device has no barometer. */
    fun start() {
        val sensor = pressureSensor ?: return
        sensorManager.registerListener(listener, sensor, SensorManager.SENSOR_DELAY_NORMAL)
        isActive.value = true
    }

    /** Unregisters the listener and resets the live reading. */
    fun stop() {
        sensorManager.unregisterListener(listener)
        isActive.value        = false
        livePressureHpa.value = 0f
    }

    companion object {
        /**
         * Altitude difference (metres) between two pressure readings using the
         * barometric formula:  h ≈ 8434 × ln(P₀ / P)
         *
         * Returns positive when P < P₀ (ascending) and negative when P > P₀ (descending).
         *
         * @param basePressureHpa  Reference pressure at session start (hPa).
         * @param currentPressureHpa  Current sensor reading (hPa).
         */
        fun altitudeDeltaM(basePressureHpa: Float, currentPressureHpa: Float): Double {
            if (basePressureHpa <= 0f || currentPressureHpa <= 0f) return 0.0
            return 8434.0 * ln(basePressureHpa.toDouble() / currentPressureHpa.toDouble())
        }
    }
}
