package edu.pdx.joram2.cardiotraining.ui.viewmodel

import android.app.Application
import android.content.Intent
import android.location.Location
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.viewModelScope
import edu.pdx.joram2.cardiotraining.CardioTrainingApp
import edu.pdx.joram2.cardiotraining.data.BarometerRepository
import edu.pdx.joram2.cardiotraining.data.AlertEvent
import edu.pdx.joram2.cardiotraining.data.AppScreen
import edu.pdx.joram2.cardiotraining.data.HrSampleRepository
import edu.pdx.joram2.cardiotraining.data.HiiType
import edu.pdx.joram2.cardiotraining.data.db.HrSampleEntity
import edu.pdx.joram2.cardiotraining.data.LissType
import edu.pdx.joram2.cardiotraining.data.SessionUiState
import edu.pdx.joram2.cardiotraining.data.SetupUiState
import edu.pdx.joram2.cardiotraining.data.TrackingRepository
import edu.pdx.joram2.cardiotraining.data.TrainingType
import edu.pdx.joram2.cardiotraining.data.UnitSystem
import edu.pdx.joram2.cardiotraining.data.db.SessionEntity
import edu.pdx.joram2.cardiotraining.data.domain.Anaerobic
import edu.pdx.joram2.cardiotraining.data.domain.HighIntensityInterval
import edu.pdx.joram2.cardiotraining.data.domain.LowIntensitySteadyState
import edu.pdx.joram2.cardiotraining.data.domain.PaceStatus
import edu.pdx.joram2.cardiotraining.data.domain.Racking
import edu.pdx.joram2.cardiotraining.data.domain.Running
import edu.pdx.joram2.cardiotraining.data.domain.TrainingSession
import edu.pdx.joram2.cardiotraining.data.domain.VO2Max
import edu.pdx.joram2.cardiotraining.service.NotificationHelper
import edu.pdx.joram2.cardiotraining.service.TrackingService
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.map
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import java.time.LocalDate
import java.time.Period
import org.json.JSONObject

class SessionViewModel(application: Application) : AndroidViewModel(application) {

    private val ctx                 = application.applicationContext
    private val repository          = (application as CardioTrainingApp).repository
    private val hrSampleRepository  = (application as CardioTrainingApp).hrSampleRepository
    private val settingsRepository  = (application as CardioTrainingApp).settingsRepository
    private val mqttRepository      = (application as CardioTrainingApp).mqttRepository
    private val barometerRepository = (application as CardioTrainingApp).barometerRepository

    // Session ID returned by Room after insert — used to key HR sample rows.
    private var lastSessionId: Int = 0

    // HR samples buffered in memory during a session; batch-inserted after the
    // session row is committed so we have the correct sessionId foreign key.
    private val pendingHrSamples = mutableListOf<Pair<Long, Int>>()  // (offsetMs, bpm)

    // ── Max heart rate (220 − age), derived from persisted date of birth ─────

    private val maxHr: StateFlow<Int> = settingsRepository.dateOfBirth
        .map { dob -> computeMaxHr(dob) }
        .stateIn(
            scope        = viewModelScope,
            started      = SharingStarted.Eagerly,
            initialValue = 190           // fallback: age ~30
        )

    // ── Public state ─────────────────────────────────────────────────────────

    private val _uiState = MutableStateFlow(SessionUiState())
    val uiState: StateFlow<SessionUiState> = _uiState.asStateFlow()

    private val _alertEvents = MutableSharedFlow<AlertEvent>()
    val alertEvents: SharedFlow<AlertEvent> = _alertEvents.asSharedFlow()

    private val _setupState = MutableStateFlow(SetupUiState())
    val setupState: StateFlow<SetupUiState> = _setupState.asStateFlow()

    // ── Archive state ─────────────────────────────────────────────────────────

    private val _archiveFilter = MutableStateFlow<TrainingType?>(null)
    val archiveFilter: StateFlow<TrainingType?> = _archiveFilter.asStateFlow()

    val filteredSessions: StateFlow<List<SessionEntity>> =
        combine(repository.getAllSessions(), _archiveFilter) { sessions, filter ->
            if (filter == null) sessions
            else sessions.filter { it.trainingType == filter.name }
        }.stateIn(
            scope        = viewModelScope,
            started      = SharingStarted.WhileSubscribed(5_000),
            initialValue = emptyList()
        )

    // ── Private tracking state ────────────────────────────────────────────────

    private var activeSession: TrainingSession? = null
    private var lastLocation: Location? = null
    private var prevPaceStatus: PaceStatus = PaceStatus.ON_PACE
    private var durationAlertFired = false
    private var autoStopCounter = 0
    private var prevPhaseIndex = -1

    // Barometer state — reset on each session start
    private var basePressureHpa: Float = 0f
    private var lastAltitudeM: Double  = 0.0

    // ── Init ─────────────────────────────────────────────────────────────────

    init {
        viewModelScope.launch { collectTrackingData() }
        viewModelScope.launch { collectAndFireAlerts() }
    }

    // ── Setup event handlers ──────────────────────────────────────────────────

    fun onTrainingTypeChanged(type: TrainingType) {
        _setupState.update { it.copy(trainingType = type) }
        if (type == TrainingType.LISS) {
            onLissTypeChanged(_setupState.value.lissType)
        }
    }

    fun onLissTypeChanged(type: LissType) {
        val (min, max) = if (type == LissType.RACKING) 3.5 to 4.5 else 5.0 to 6.0
        _setupState.update { it.copy(lissType = type, paceMinMph = min, paceMaxMph = max) }
    }

    fun onHiiTypeChanged(type: HiiType) {
        _setupState.update { it.copy(hiiType = type) }
    }

    fun onDurationChanged(minutes: Int) {
        _setupState.update { it.copy(durationMinutes = minutes) }
    }

    fun onPaceMinChanged(mph: Double) {
        _setupState.update { it.copy(paceMinMph = mph) }
    }

    fun onPaceMaxChanged(mph: Double) {
        _setupState.update { it.copy(paceMaxMph = mph) }
    }

    fun onRackingWeightChanged(lbs: Double) {
        _setupState.update { it.copy(rackingWeightLbs = lbs) }
    }

    fun onArchiveFilterChanged(type: TrainingType?) {
        _archiveFilter.value = type
    }

    fun onUnitSystemChanged(system: UnitSystem) {
        _setupState.update { it.copy(unitSystem = system) }
        _uiState.update { it.copy(unitSystem = system) }
    }

    // ── Session lifecycle ─────────────────────────────────────────────────────

    fun onStartSession() {
        val setup = _setupState.value
        val mhr   = maxHr.value
        val perIntervalMs = setup.durationMinutes * 60_000L

        // For HII, durationSet = total session time = perInterval × numIntervals × 2 (work + rest)
        // For LISS, durationSet = the duration the user typed directly
        activeSession = when {
            setup.trainingType == TrainingType.LISS && setup.lissType == LissType.RACKING ->
                Racking(
                    durationSet = perIntervalMs,
                    maxHr       = mhr,
                    paceMin     = setup.paceMinMph,
                    paceMax     = setup.paceMaxMph,
                    weightLbs   = setup.rackingWeightLbs
                )
            setup.trainingType == TrainingType.LISS ->
                Running(
                    durationSet = perIntervalMs,
                    maxHr       = mhr,
                    paceMin     = setup.paceMinMph,
                    paceMax     = setup.paceMaxMph
                )
            setup.hiiType == HiiType.VO2MAX ->
                VO2Max(durationSet = perIntervalMs * 4 * 2, maxHr = mhr)   // 4 work + 4 rest
            else ->
                Anaerobic(durationSet = perIntervalMs * 6 * 2, maxHr = mhr) // 6 work + 6 rest
        }

        val durationMs = activeSession!!.durationSet

        lastLocation = null
        prevPaceStatus = PaceStatus.ON_PACE
        durationAlertFired = false
        autoStopCounter = 0
        prevPhaseIndex = -1
        pendingHrSamples.clear()
        basePressureHpa = 0f
        lastAltitudeM   = 0.0

        _uiState.update {
            it.copy(
                screen        = AppScreen.ACTIVE,
                trainingType  = setup.trainingType,
                lissType      = setup.lissType,
                hiiType       = setup.hiiType,
                unitSystem    = setup.unitSystem,
                durationSetMs = durationMs,
                paceMinMph    = setup.paceMinMph,
                paceMaxMph    = setup.paceMaxMph,
                totalIntervals = when (val s = activeSession) {
                    is VO2Max    -> s.numIntervals
                    is Anaerobic -> s.numIntervals
                    else         -> 0
                },
                isSessionActive   = true,
                elapsedTimeMs     = 0L,
                distanceMiles     = 0.0,
                timeOnPaceMs      = 0L,
                timeTooFastMs     = 0L,
                timeTooSlowMs     = 0L,
                rackingWeightLbs  = if (setup.lissType == LissType.RACKING) setup.rackingWeightLbs else 0.0,
                hrTargetMin       = activeSession!!.hrTargetMin,
                hrTargetMax       = activeSession!!.hrTargetMax,
                isBarometerActive = false,   // set to true once first pressure reading arrives
                elevationGainM    = 0.0,
                elevationLossM    = 0.0
            )
        }

        startTrackingService()
        // Only start barometer for LISS; HII is stationary intervals
        if (setup.trainingType == TrainingType.LISS) barometerRepository.start()
        mqttRepository.connectIfEnabled(buildSessionConfigJson(activeSession!!, setup))
    }

    fun onStopSession() {
        stopTrackingService()
        mqttRepository.disconnect()
        barometerRepository.stop()

        val session = activeSession
        val entity = if (session != null) {
            val ui = _uiState.value
            SessionEntity(
                trainingType       = ui.trainingType.name,
                subType            = session::class.simpleName ?: "Unknown",
                durationSetMs      = session.durationSet,
                durationMeasuredMs = session.durationMeasured,
                distanceMiles      = if (session is LowIntensitySteadyState) session.distanceMeasured else 0.0,
                paceMinMph         = ui.paceMinMph,
                paceMaxMph         = ui.paceMaxMph,
                timeOnPaceMs       = session.timeOnPace,
                timeTooFastMs      = session.timeTooFast,
                timeTooSlowMs      = session.timeTooSlow,
                numIntervals       = when (session) {
                    is VO2Max    -> session.numIntervals
                    is Anaerobic -> session.numIntervals
                    else         -> 0
                },
                rackingWeightLbs   = if (session is Racking) session.weightLbs else 0.0,
                elevationGainM     = _uiState.value.elevationGainM,
                elevationLossM     = _uiState.value.elevationLossM
            )
        } else null

        _uiState.update {
            it.copy(
                screen            = AppScreen.SUMMARY,
                isSessionActive   = false,
                isMonitorConnected = false,
                currentBpm        = 0,
                isBarometerActive = false
            )
        }
        basePressureHpa = 0f
        lastAltitudeM   = 0.0

        if (entity != null) {
            val samples = pendingHrSamples.toList()
            pendingHrSamples.clear()
            viewModelScope.launch {
                lastSessionId = repository.insertSession(entity).toInt()
                samples.forEach { (offsetMs, bpm) ->
                    hrSampleRepository.insertSample(
                        HrSampleEntity(sessionId = lastSessionId, offsetMs = offsetMs, bpm = bpm)
                    )
                }
            }
        }

        activeSession = null
        lastLocation  = null
        TrackingRepository.reset()
    }

    fun onNewSession() {
        _uiState.update { it.copy(screen = AppScreen.SETUP) }
    }

    // ── Data collection ───────────────────────────────────────────────────────

    private suspend fun collectTrackingData() {
        // Timer coroutine
        viewModelScope.launch {
            TrackingRepository.elapsedMs.collect { ms ->
                val session = activeSession ?: return@collect
                session.durationMeasured = ms
                if (!durationAlertFired && ms >= session.durationSet) {
                    durationAlertFired = true
                    _alertEvents.emit(AlertEvent.OverDuration)
                }
                // Derive current interval and rest/work phase for HII sessions
                var currentInterval = 0
                var isResting = false
                if (session is HighIntensityInterval && session.numIntervals > 0) {
                    // numIntervals work phases + numIntervals rest phases = numIntervals * 2 total
                    val totalPhases   = session.numIntervals * 2
                    val phaseDuration = session.durationSet / totalPhases
                    val phaseIndex    = (ms / phaseDuration).toInt().coerceAtMost(totalPhases - 1)

                    isResting       = phaseIndex % 2 == 1
                    currentInterval = phaseIndex / 2 + 1
                    session.currentInterval = currentInterval

                    if (phaseIndex != prevPhaseIndex && prevPhaseIndex != -1) {
                        if (isResting) _alertEvents.emit(AlertEvent.IntervalComplete)
                        else           _alertEvents.emit(AlertEvent.RestComplete)
                    }
                    prevPhaseIndex = phaseIndex
                }
                _uiState.update { it.copy(
                    elapsedTimeMs   = ms,
                    currentInterval = currentInterval,
                    isResting       = isResting
                ) }
            }
        }

        // MQTT connection-state coroutine — keeps isMonitorConnected in sync
        viewModelScope.launch {
            mqttRepository.isConnected.collect { connected ->
                _uiState.update { it.copy(isMonitorConnected = connected) }
                if (!connected) _uiState.update { it.copy(currentBpm = 0) }
            }
        }

        // MQTT BPM coroutine — HR-based pace status, alerts, and sample buffering
        viewModelScope.launch {
            mqttRepository.liveBpm.collect { bpm ->
                if (!mqttRepository.isConnected.value || bpm <= 0) return@collect
                val session = activeSession ?: return@collect

                session.updatePaceStatus(bpm)
                val newStatus = session.paceStatus
                if (newStatus != prevPaceStatus) {
                    prevPaceStatus = newStatus
                    when (newStatus) {
                        PaceStatus.TOO_SLOW -> _alertEvents.emit(AlertEvent.TooSlow)
                        PaceStatus.TOO_FAST -> _alertEvents.emit(AlertEvent.TooFast)
                        PaceStatus.ON_PACE  -> { }
                    }
                }

                _uiState.update { it.copy(currentBpm = bpm, paceStatus = session.paceStatus) }

                // Buffer sample — batch-inserted into hr_samples on session stop
                pendingHrSamples.add(Pair(TrackingRepository.elapsedMs.value, bpm))
            }
        }

        // Barometer coroutine — LISS sessions only; tracks elevation gain and loss
        viewModelScope.launch {
            barometerRepository.livePressureHpa.collect { pressureHpa ->
                if (pressureHpa <= 0f) return@collect
                val session = activeSession ?: return@collect
                if (session !is LowIntensitySteadyState) return@collect

                // Capture baseline on first valid reading
                if (basePressureHpa == 0f) {
                    basePressureHpa = pressureHpa
                    lastAltitudeM   = 0.0
                    _uiState.update { it.copy(isBarometerActive = true) }
                    return@collect
                }

                val currentAltM = BarometerRepository.altitudeDeltaM(basePressureHpa, pressureHpa)
                val delta = currentAltM - lastAltitudeM

                // 0.5 m threshold filters sensor noise between readings
                if (delta >= 0.5) {
                    _uiState.update { it.copy(elevationGainM = it.elevationGainM + delta) }
                    lastAltitudeM = currentAltM
                } else if (delta <= -0.5) {
                    _uiState.update { it.copy(elevationLossM = it.elevationLossM + (-delta)) }
                    lastAltitudeM = currentAltM
                }
            }
        }

        // Location coroutine
        TrackingRepository.liveLocation.collect { location ->
            location ?: return@collect
            val session = activeSession ?: return@collect

            // Use GPS speed when available; derive from position delta when falling back
            // to WiFi/network positioning (which does not populate location.speed).
            // elapsedRealtimeNanos is a monotonic boot clock — more reliable than
            // location.time (which can be the same value across repeated cached fixes).
            val speedMph: Float = when {
                location.hasSpeed() && location.speed > 0f ->
                    location.speed * 2.23694f
                lastLocation != null -> {
                    val distM = lastLocation!!.distanceTo(location)
                    val dtSec = (location.elapsedRealtimeNanos - lastLocation!!.elapsedRealtimeNanos) / 1_000_000_000f
                    if (dtSec > 0f) (distM / dtSec) * 2.23694f else 0f
                }
                else -> 0f
            }

            if (session is LowIntensitySteadyState) {
                // Always update speed for display
                session.speed = speedMph.toDouble()

                if (speedMph >= 0.5f) {
                    // Distance accumulation
                    lastLocation?.let { prev ->
                        val deltaMiles = prev.distanceTo(location) * 0.000621371
                        session.distanceMeasured += deltaMiles
                    }

                    // GPS-based pace status — only when MQTT monitor is not connected.
                    // When connected, HR-based pace status is set by the MQTT coroutine above.
                    if (!mqttRepository.isConnected.value) {
                        session.updatePaceStatus(speedMph.toDouble())
                        val newStatus = session.paceStatus
                        if (newStatus != prevPaceStatus) {
                            prevPaceStatus = newStatus
                            when (newStatus) {
                                PaceStatus.TOO_SLOW -> _alertEvents.emit(AlertEvent.TooSlow)
                                PaceStatus.TOO_FAST -> _alertEvents.emit(AlertEvent.TooFast)
                                PaceStatus.ON_PACE  -> { }
                            }
                        }
                    }

                    // Time buckets — always accumulate while moving;
                    // paceStatus source is GPS (no monitor) or HR (monitor connected)
                    when (session.paceStatus) {
                        PaceStatus.ON_PACE  -> session.timeOnPace  += 500L
                        PaceStatus.TOO_FAST -> session.timeTooFast += 500L
                        PaceStatus.TOO_SLOW -> session.timeTooSlow += 500L
                    }
                }
                // Below 0.5 mph: speed display updates but paceStatus and
                // prevPaceStatus are frozen — no alert, no time accumulation
            } else {
                // HII: accumulate time each GPS tick.
                // paceStatus is HR-driven by the MQTT coroutine when monitor is connected;
                // defaults to ON_PACE when no monitor is attached.
                when (session.paceStatus) {
                    PaceStatus.ON_PACE  -> session.timeOnPace  += 500L
                    PaceStatus.TOO_FAST -> session.timeTooFast += 500L
                    PaceStatus.TOO_SLOW -> session.timeTooSlow += 500L
                }
            }

            // Auto-stop: 60 ticks × 500ms = 30 s below 0.5 mph — LISS only;
            // HII sessions include intentional stationary rest periods.
            if (session is LowIntensitySteadyState) {
                if (speedMph < 0.5f) {
                    autoStopCounter++
                    if (autoStopCounter >= 60) {
                        onStopSession()
                        return@collect
                    }
                } else {
                    autoStopCounter = 0
                }
            }

            lastLocation = location

            _uiState.update { state ->
                state.copy(
                    currentSpeedMph = speedMph.toDouble(),
                    paceStatus      = session.paceStatus,
                    distanceMiles   = if (session is LowIntensitySteadyState) session.distanceMeasured
                                      else 0.0,
                    timeOnPaceMs    = session.timeOnPace,
                    timeTooFastMs   = session.timeTooFast,
                    timeTooSlowMs   = session.timeTooSlow
                )
            }
        }
    }

    private suspend fun collectAndFireAlerts() {
        alertEvents.collect { event ->
            NotificationHelper.fireAlert(ctx, event)
        }
    }

    // ── Service helpers ───────────────────────────────────────────────────────

    private fun startTrackingService() {
        ctx.startForegroundService(
            Intent(ctx, TrackingService::class.java).apply { action = TrackingService.ACTION_START }
        )
    }

    private fun stopTrackingService() {
        ctx.startService(
            Intent(ctx, TrackingService::class.java).apply { action = TrackingService.ACTION_STOP }
        )
    }

    // ── Helpers ───────────────────────────────────────────────────────────────

    // Builds the JSON payload published to cardio/session at session start.
    // The FPGA uses this to know the HR target range and session type.
    private fun buildSessionConfigJson(session: TrainingSession, setup: SetupUiState): String =
        JSONObject().apply {
            put("type",        setup.trainingType.name)
            put("subType",     if (setup.trainingType == TrainingType.LISS)
                                   setup.lissType.name else setup.hiiType.name)
            put("durationMs",  session.durationSet)
            put("hrTargetMin", session.hrTargetMin)
            put("hrTargetMax", session.hrTargetMax)
            if (session is HighIntensityInterval) put("numIntervals", session.numIntervals)
        }.toString()

    // Computes max heart rate using the formula: maxHR = 220 − age.
    // Falls back to 190 (≈ age 30) if the DOB string cannot be parsed.
    private fun computeMaxHr(dob: String): Int = try {
        val age = Period.between(LocalDate.parse(dob), LocalDate.now()).years
        (220 - age).coerceIn(100, 220)
    } catch (_: Exception) {
        190
    }

    // ── Factory ───────────────────────────────────────────────────────────────

    companion object {
        fun factory(app: CardioTrainingApp): ViewModelProvider.Factory =
            object : ViewModelProvider.AndroidViewModelFactory(app) {}
    }
}
