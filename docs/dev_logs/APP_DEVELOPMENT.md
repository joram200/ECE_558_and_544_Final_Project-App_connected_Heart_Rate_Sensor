# Cardio Training App — Development Log

ECE 558 / 544 Final Project  
Author: Jose R.

---

## Milestone 1 — Navigation Refactor

**Date:** 2026-11-29

### Overview

Replaced the `HorizontalPager` / `PrimaryTabRow` navigation in `AppContent.kt` with
a `NavHost`-based screen navigation structure matching the design decision sheet.
The app now has five distinct nav destinations and a proper entry flow.

### Navigation Structure

```
startup  →  home  →  session  (Setup → Active → Summary)
                  →  archive
                  →  settings
```

- **startup**: Splash screen. Auto-advances to `home` after 1.5 s.
  `popUpTo("startup") { inclusive = true }` removes it from the back stack so the
  back button from `home` exits the app rather than returning to the splash.

- **home**: Landing screen with a `Sessions` button, an `Archive` button, and a
  gear `IconButton` in the top-right that navigates to `settings`.

- **session**: Hosts the existing `Setup → Active → Summary` sub-flow. Screen
  transitions within this route are still controlled by the `AppScreen` enum in
  `SessionUiState` (unchanged). Two edge cases are handled here:
  - A `LaunchedEffect(Unit)` resets the view to `Setup` if the user re-enters
    after a completed session whose `AppScreen` is still `SUMMARY`.
  - A `BackHandler` stops any active session and pops back to `home` if the
    user presses the system back button during a live session.

- **archive**: Existing `ArchiveScreen` composable, now accepts an `onBack`
  lambda and renders a back-arrow `IconButton` row at the top.

- **settings**: Skeleton screen with header and placeholder text.
  Full implementation deferred to Milestone 2.

### Files Changed

| File | Change |
|------|--------|
| `ui/AppContent.kt` | Full rewrite — `HorizontalPager` → `NavHost` |
| `ui/screen/StartupScreen.kt` | **New** — splash with heart icon, auto-navigates |
| `ui/screen/HomeScreen.kt` | **New** — title + gear + Sessions/Archive buttons |
| `ui/screen/SettingsScreen.kt` | **New** — skeleton with back arrow |
| `ui/screen/ArchiveScreen.kt` | Added `onBack` param and back-arrow header row |

### Design Decisions Applied

- Decision #2 (monitor toggle in Settings screen): Settings screen skeleton
  created; gear icon placed on the `HomeScreen` top bar as specified.
- Navigation structure matches the hand-drawn diagram on the decision sheet:
  `Startup → Home → (Sessions | Archive | Settings)`.

---

## Milestone 2 — Settings Screen & Persistence

**Date:** 2026-11-29

### Overview

Implemented persistent user settings using Jetpack DataStore (Preferences).
The Settings screen now has a live monitor toggle and MQTT broker configuration
fields that survive app restarts. The `SettingsRepository` follows the same
application-scoped singleton pattern as `TrackingRepository`.

### Architecture

```
CardioTrainingApp
  └── settingsRepository: SettingsRepository   ← DataStore-backed singleton
        ├── monitorEnabled: Flow<Boolean>
        ├── brokerHost: Flow<String>
        └── brokerPort: Flow<Int>

SettingsViewModel (AndroidViewModel)
  └── uiState: StateFlow<SettingsUiState>      ← combined from 3 flows
        onMonitorEnabledChanged(Boolean)
        onBrokerHostChanged(String)
        onBrokerPortChanged(Int)

SettingsScreen (Composable)
  ├── Switch  — monitor enable/disable
  ├── OutlinedTextField — broker IP / hostname (committed on focus loss)
  └── OutlinedTextField — port 1–65535 (validated and committed on focus loss)
```

### Key Decisions

- **DataStore over SharedPreferences**: type-safe, coroutine-native, no
  synchronous I/O on the main thread.
- **Local text state in SettingsScreen**: host and port fields use
  `remember(state.brokerHost/Port)` local string vars so the user can edit
  freely without triggering a DataStore write per keystroke. The write fires
  on focus loss with validation (port clamped to 1–65535; empty host reverts
  to the last saved value).
- **SettingsViewModel scoped to nav destination**: created via `viewModel()`
  inside the `composable("settings")` lambda in `AppContent`, matching the
  lifecycle of the settings screen. The underlying `SettingsRepository` is
  app-scoped (via `CardioTrainingApp`) so data persists across screen visits.

### Files Changed

| File | Change |
|------|--------|
| `gradle/libs.versions.toml` | Added `datastorePreferences = "1.1.1"` |
| `app/build.gradle.kts` | Added `androidx.datastore.preferences` dependency |
| `CardioTrainingApp.kt` | Added `settingsRepository` lazy property |
| `data/SettingsRepository.kt` | **New** — DataStore keys + suspend write fns |
| `data/SettingsUiState.kt` | **New** — immutable settings snapshot |
| `ui/viewmodel/SettingsViewModel.kt` | **New** — combines 3 flows → StateFlow |
| `ui/screen/SettingsScreen.kt` | Replaced skeleton with Switch + text fields |
| `ui/AppContent.kt` | Instantiates `SettingsViewModel` in settings route |

### Design Decisions Applied

- Decision #2: Monitor toggle lives in the Settings screen (accessible via gear
  icon on Home). Toggle persists across restarts via DataStore.
- Decision #8: Broker IP and port are configurable in the same Settings screen.

### No Changes Required

- `MainActivity.kt`: The existing `Scaffold` correctly provides system-bar
  insets to `AppContent`; no structural changes needed.
- `SessionViewModel.kt`: All state and event handlers are unchanged. The
  `AppScreen` enum continues to govern the Setup/Active/Summary sub-flow.
- `SessionUiState.kt`, all domain models, database, and service classes:
  unchanged.

---

## Milestone 3 — Domain Model Refactoring + Racking Weight

**Date:** 2026-11-26

### Overview

Refactored the domain model hierarchy to support heart-rate-based training zones
computed from the user's maximum heart rate (`maxHR = 220 − age`). Date of birth
is now stored in Settings via DataStore. Added a weight parameter to the Racking
exercise type with full Imperial/Metric unit conversion support.

### Heart Rate Zone Science

| Zone | % of maxHR | Used by |
|------|-----------|---------|
| Aerobic / Endurance | 70–80 % | Running, Racking (LISS) |
| VO₂Max | 85–95 % | VO2Max (HII) |
| Anaerobic | 95–100 % | Anaerobic (HII) |

`maxHR` is derived at session start: `maxHR = 220 − age`, where age is calculated
in whole years from the user's stored ISO-8601 date of birth using
`java.time.Period.between(LocalDate.parse(dob), LocalDate.now())`.

### Architecture

```
SettingsRepository
  └── dateOfBirth: Flow<String>   ← ISO-8601, e.g. "1995-01-01"

SessionViewModel
  └── maxHr: StateFlow<Int>       ← derived eagerly from dateOfBirth
        SharingStarted.Eagerly ensures value is ready when onStartSession() fires
        Fallback: 190 bpm if DOB not set

TrainingSession (interface)
  ├── hrTargetMin: Int
  ├── hrTargetMax: Int
  └── updatePaceStatus(bpm: Int)   ← HR-based overload

LowIntensitySteadyState (open class)
  ├── updatePaceStatus(speedMph: Double)   ← GPS/speed-based
  └── updatePaceStatus(bpm: Int)           ← HR-based (interface impl)

HighIntensityInterval (abstract class)
  └── updatePaceStatus(bpm: Int)           ← HR-based only

Concrete classes (all receive maxHr at construction):
  Running   — 70–80 % maxHR, default pace 5.0–6.0 mph
  Racking   — 70–80 % maxHR, default pace 3.5–4.5 mph, weightLbs param
  VO2Max    — 85–95 % maxHR, 4 intervals
  Anaerobic — 95–100 % maxHR, 6 intervals
```

### Racking Weight Parameter

- Stored internally in Imperial (lbs) in both `SetupUiState` and `SessionEntity`.
- `SetupScreen` weight input is keyed on `remember(state.lissType, state.unitSystem)`
  so the displayed value reconverts automatically when the unit toggle changes.
- Display helpers in `FormatUtils.kt`:
  - `formatWeight(lbs, unitSystem)` — formatted display string
  - `formatWeightInput(lbs, unitSystem)` — numeric string for text field initialisation
  - `parseWeightInput(input, unitSystem)` — parses user input back to lbs
- Room DB migrated from version 2 → 3: `ALTER TABLE sessions ADD COLUMN rackingWeightLbs REAL NOT NULL DEFAULT 0.0`
- Archive screen always displays weight in lbs (no live unit state available there).

### Files Changed

| File | Change |
|------|--------|
| `data/domain/TrainingSession.kt` | Added `hrTargetMin`, `hrTargetMax`, `updatePaceStatus(bpm)` to interface |
| `data/domain/LowIntensitySteadyState.kt` | Added HR target constructor params; added `updatePaceStatus(bpm)` overload |
| `data/domain/HighIntensityInterval.kt` | Added HR target constructor params; added `updatePaceStatus(bpm)` |
| `data/domain/Running.kt` | Accepts `maxHr`; sets aerobic zone 70–80 % |
| `data/domain/Racking.kt` | Accepts `maxHr`; sets aerobic zone 70–80 %; added `weightLbs` param |
| `data/domain/VO2Max.kt` | Accepts `maxHr`; sets VO₂Max zone 85–95 % |
| `data/domain/Anaerobic.kt` | Accepts `maxHr`; sets anaerobic zone 95–100 % |
| `data/SettingsRepository.kt` | Added `KEY_DATE_OF_BIRTH`, `DEFAULT_DATE_OF_BIRTH`, `dateOfBirth` flow, `setDateOfBirth()` |
| `data/SettingsUiState.kt` | Added `dateOfBirth: String` field |
| `data/SetupUiState.kt` | Added `rackingWeightLbs: Double` field |
| `data/SessionUiState.kt` | Added `rackingWeightLbs: Double` field |
| `data/db/SessionEntity.kt` | Added `rackingWeightLbs: Double` column |
| `data/db/AppDatabase.kt` | Bumped to version 3; added `MIGRATION_2_3` |
| `ui/util/FormatUtils.kt` | Added `formatWeight`, `formatWeightInput`, `parseWeightInput` |
| `ui/viewmodel/SessionViewModel.kt` | Added `maxHr` StateFlow; `computeMaxHr()`; passes `maxHr` to all constructors; added `onRackingWeightChanged()` |
| `ui/viewmodel/SettingsViewModel.kt` | 4-flow combine; added `onDateOfBirthChanged()` |
| `ui/screen/SettingsScreen.kt` | Added DOB `OutlinedTextField`; Profile section; `verticalScroll` |
| `ui/screen/SetupScreen.kt` | Added weight input field for Racking; unit-aware reconversion |
| `ui/screen/ActiveScreen.kt` | Shows weight line when Racking session active |
| `ui/screen/SummaryScreen.kt` | Shows weight line in LISS/Racking summary |
| `ui/screen/ArchiveScreen.kt` | Shows weight (lbs) in Racking archive cards |
| `ui/AppContent.kt` | Passes `onRackingWeightChange` and `onDateOfBirthChanged` callbacks |

### Design Decisions Applied

- Decision #3 (HR zones): All training types now compute and enforce HR target
  ranges derived from the user's physiological maximum heart rate.
- Decision #2 (Settings): DOB field added to the existing Settings screen;
  no additional screen needed.

---

## Milestone 4 — HR Sample Database Schema

**Date:** 2026-11-29

### Overview

Extended the Room database to store time-series heart rate samples linked to
sessions. The `hr_samples` table provides the persistence layer needed in
Milestone 5/6 when live BPM readings arrive over MQTT. The `SessionDao.insert`
return type was updated to `Long` so the auto-generated session ID can be
captured and used as a foreign key when writing HR samples.

### Schema

```
sessions (existing)
  id INTEGER PRIMARY KEY AUTOINCREMENT
  ...

hr_samples (new, v4)
  id        INTEGER PRIMARY KEY AUTOINCREMENT
  sessionId INTEGER NOT NULL  →  sessions.id  (CASCADE DELETE)
  offsetMs  INTEGER NOT NULL  — ms since session start
  bpm       INTEGER NOT NULL
  INDEX: sessionId
```

Linking samples to sessions by `offsetMs` (relative offset) rather than
absolute epoch keeps the data self-consistent if the device clock is adjusted,
and allows straightforward chart rendering against elapsed session time.

### Architecture

```
AppDatabase (v4)
  ├── SessionEntity   (unchanged)
  ├── HrSampleEntity  (new)
  ├── sessionDao()    (unchanged)
  └── hrSampleDao()   (new)

HrSampleRepository
  ├── insertSample(HrSampleEntity)
  └── getSamplesForSession(sessionId): Flow<List<HrSampleEntity>>

CardioTrainingApp
  └── hrSampleRepository (new lazy property)

SessionViewModel
  ├── hrSampleRepository (injected from app)
  └── lastSessionId: Int  — set after session insert; used in M5/6
```

### Files Changed

| File | Change |
|------|--------|
| `data/db/HrSampleEntity.kt` | **New** — `hr_samples` entity with FK to `sessions` |
| `data/db/HrSampleDao.kt` | **New** — insert + query by session |
| `data/HrSampleRepository.kt` | **New** — thin repository wrapper |
| `data/db/AppDatabase.kt` | Added `HrSampleEntity`, bumped to v4, `MIGRATION_3_4`, `hrSampleDao()` |
| `data/db/SessionDao.kt` | `insert()` now returns `Long` (auto-generated row ID) |
| `data/SessionRepository.kt` | `insertSession()` now returns `Long` |
| `CardioTrainingApp.kt` | Added `hrSampleRepository` lazy property |
| `ui/viewmodel/SessionViewModel.kt` | Injected `hrSampleRepository`; added `lastSessionId`; captures returned row ID on stop |

### Design Decisions Applied

- Decision #4 (biometric data storage): HR samples are stored per-session with
  a foreign key so they are automatically deleted if a session is removed.
  `CASCADE DELETE` keeps the database self-consistent.
- Separating `HrSampleRepository` from `SessionRepository` follows the
  single-responsibility principle and keeps the MQTT milestone isolated.

### No Changes Required

- UI screens: no visible changes — HR data display is deferred to Milestone 7.
- `TrackingService`, `TrackingRepository`: unchanged; HR ingestion path will be
  added in Milestone 5 (MQTT infrastructure).

---

## Racking Weight — Default and Zero-Weight Fix

**Date:** 2026-11-29

### Changes

Two follow-up corrections to the Racking weight parameter introduced in
Milestone 3:

1. **Default changed from 45 lbs to 10 lbs** — 45 lbs was an unrealistic
   default for most users; 10 lbs is a more reasonable starting point.

2. **Zero weight is now accepted** — entering `0` (or `0.0 / 0.00`) in the
   weight field is valid and commits correctly. Previously the focus-loss handler
   treated any `parsedLbs <= 0.0` as an invalid / empty field and silently
   reverted to the last saved value. The fix checks whether the raw text is
   a parseable non-negative number; only non-numeric input triggers a revert.

   The display guards in `ActiveScreen`, `SummaryScreen`, and `ArchiveScreen`
   previously used `&& rackingWeightLbs > 0.0` as an extra condition alongside
   the `lissType == RACKING` / `subType == "Racking"` guard. With zero now a
   valid weight the extra condition was removed — the session type check alone
   is sufficient to control visibility.

### Debugging

Build, install, and launch on SM-A135U (Android 12) via ADB. No `FATAL
EXCEPTION` or `AndroidRuntime` errors in logcat. Normal lifecycle events
(insets, keyboard show/hide, profile installer) confirm the UI is rendering and
interactive. The missing `material-icons-core` dependency (back arrow, heart,
settings gear icons) was identified and fixed during this debug run.

### Files Changed

| File | Change |
|------|--------|
| `data/SetupUiState.kt` | `rackingWeightLbs` default `45.0` → `10.0` |
| `ui/screen/SetupScreen.kt` | Focus-loss gate changed from `parsedLbs > 0.0` to `rawValue != null && rawValue >= 0.0` |
| `ui/screen/ActiveScreen.kt` | Removed `&& rackingWeightLbs > 0.0` from weight display guard |
| `ui/screen/SummaryScreen.kt` | Removed `&& rackingWeightLbs > 0.0` from weight display guard |
| `ui/screen/ArchiveScreen.kt` | Removed `&& rackingWeightLbs > 0.0` from weight display guard |
| `gradle/libs.versions.toml` | Added `androidx-compose-material-icons-core` library entry |
| `app/build.gradle.kts` | Added `material-icons-core` dependency |

---

## Screen Header Consistency — Setup, Active, Summary

**Date:** 2026-11-29

### Changes

The Setup, Active, and Summary screens lacked the header style that the Archive
and Settings screens already use (`headlineMedium` title + optional back-arrow
`IconButton` row). Added consistent headers to all three:

| Screen | Back arrow | Title text |
|--------|-----------|------------|
| Setup | Yes | "New Session" |
| Active | No | `buildSessionTitleFromState()` |
| Summary | Yes | `buildSessionTitleFromState() + " Completed!"` |

The back arrow on Setup and Summary both call `navController.popBackStack()`,
which exits the `"session"` route and returns to Home. The Active screen
intentionally has no back arrow; the existing `BackHandler` in `AppContent`
already handles the system back button during a live session (stops the session
then pops the route).

### Debugging

Build, install (reinstall required — previous install was dropped by the
device), and launch on SM-A135U (Android 12) via ADB. No `FATAL EXCEPTION` or
`AndroidRuntime` errors in logcat.

**Issue observed**: First launch attempt after `installDebug` returned
`Error type 3: Activity class does not exist`. Root cause was the device
dropping the APK between the Gradle install step and the `adb shell am start`
invocation (timing issue, not a code error). Fixed by re-running `installDebug`
and waiting for the install to settle before launching.

### Files Changed

| File | Change |
|------|--------|
| `ui/screen/SetupScreen.kt` | Added `onBack` param; added header Row (back arrow + "New Session") |
| `ui/screen/ActiveScreen.kt` | Existing title style changed `titleLarge` → `headlineMedium` |
| `ui/screen/SummaryScreen.kt` | Added `onBack` param; replaced title `Text` with header Row (back arrow + title) |
| `ui/AppContent.kt` | Passed `onBack = { navController.popBackStack() }` to SetupScreen and SummaryScreen |

---

## Milestone 5 — MQTT Infrastructure

**Date:** 2026-11-30

### Overview

Added the MQTT client infrastructure layer using the HiveMQ v5 async library.
`MqttRepository` is an application-scoped singleton that manages the connection
lifecycle, subscribes to incoming biometric data, and exposes a publish method
for session config messages. The repository is wired into the session lifecycle
in `SessionViewModel` but BPM data is not yet consumed — that is Milestone 6.

### Architecture

```
CardioTrainingApp
  └── mqttRepository: MqttRepository   ← lazy singleton

MqttRepository(settingsRepository)
  ├── liveBpm     : MutableStateFlow<Int>      ← latest parsed BPM (0 = idle)
  ├── isConnected : MutableStateFlow<Boolean>
  ├── connectIfEnabled()   ← reads monitorEnabled / host / port from settings
  ├── disconnect()
  └── publishSessionConfig(payload: String)   ← topic: cardio/session

SessionViewModel
  ├── onStartSession() → mqttRepository.connectIfEnabled()
  └── onStopSession()  → mqttRepository.disconnect()
```

### MQTT Topics

| Topic | Direction | Description |
|-------|-----------|-------------|
| `cardio/biometrics` | Subscribe | BPM readings from ESP32 / FPGA monitor |
| `cardio/session` | Publish | Session config sent to FPGA at session start (M6) |

### Payload Parsing

`parseBpm()` accepts two formats from the ESP32 firmware:
- Plain integer string: `"72"`
- JSON object: `{"bpm": 72}`

The plain-integer check runs first (cheaper); JSON is the fallback.
Any unparseable payload is silently dropped.

### Connection Lifecycle

`connectIfEnabled()` is a synchronous call that reads settings from local
shadow variables populated eagerly by `init` coroutines. This avoids needing
a suspend context at the call site while still staying reactive to settings
changes between sessions.

`disconnect()` nulls the client reference and resets both `isConnected` and
`liveBpm` so stale readings cannot bleed into the next session.

### Files Changed

| File | Change |
|------|--------|
| `gradle/libs.versions.toml` | Added `hivemqMqttClient = "1.3.3"` and library entry |
| `app/build.gradle.kts` | Added `hivemq-mqtt-client` dependency; added Netty packaging exclusions |
| `data/MqttRepository.kt` | **New** — HiveMQ v5 async client wrapper |
| `CardioTrainingApp.kt` | Added `mqttRepository` lazy property |
| `ui/viewmodel/SessionViewModel.kt` | Injected `mqttRepository`; added connect/disconnect calls |

### Design Decisions Applied

- Decision #8 (MQTT broker config): broker host and port from `SettingsRepository`
  are shadowed in `MqttRepository.init` so the connection can be established
  synchronously when a session starts.
- HiveMQ v5 chosen over Eclipse Paho for MQTT 5 feature support (consistent
  with the ECE558-PJ2 LightingConsole reference implementation).

### No Changes Required

- UI screens: BPM display and monitor connection indicator deferred to Milestone 7.
- `SessionUiState`: `currentBpm` and `isMonitorConnected` fields deferred to M6/M7.
- `HrSampleRepository`: HR sample writes deferred to Milestone 6.

---

## Milestone 6 — Session Config Publish & Biometrics Integration

**Date:** 2026-11-30

### Overview

Wired the MQTT layer into the session data flow. When a session starts, a JSON
config is published to the FPGA. Live BPM readings from the monitor replace
GPS-based pace status while the monitor is connected, and each reading is
buffered in memory for batch-insert into `hr_samples` when the session ends.

### Session Config JSON

Published to `cardio/session` immediately after the MQTT connection handshake
completes:

```json
{
  "type":        "LISS",
  "subType":     "Racking",
  "durationMs":  1800000,
  "hrTargetMin": 133,
  "hrTargetMax": 152,
  "numIntervals": 4      // HII only
}
```

The publish is deferred inside the `whenComplete` callback in
`MqttRepository.connect()` so it fires after the handshake even though the
connection is asynchronous.

### BPM Data Flow

```
ESP32  →  MQTT broker  →  MqttRepository.liveBpm (StateFlow<Int>)
                             │
                             ▼
                       SessionViewModel (MQTT BPM coroutine)
                             ├── session.updatePaceStatus(bpm)
                             ├── _uiState.update { currentBpm, paceStatus }
                             ├── fire TooSlow / TooFast alerts
                             └── pendingHrSamples.add(offsetMs, bpm)
                                         │
                                         ▼  (on session stop)
                             hrSampleRepository.insertSample(...)
                             keyed by lastSessionId (from Room auto-increment)
```

### Pace Status Source Priority

| Condition | Pace status source |
|-----------|-------------------|
| Monitor not connected, LISS | GPS speed vs pace range |
| Monitor connected, LISS | HR vs target range (GPS sets speed/distance only) |
| Monitor not connected, HII | All time counted ON_PACE (no GPS pace for HII) |
| Monitor connected, HII | HR vs target range |

### HR Sample Buffering

Samples are held in `pendingHrSamples: MutableList<Pair<Long, Int>>` during the
session. On stop, the session row is inserted first (returning the auto-generated
`sessionId`), then all buffered samples are inserted with that ID. This avoids
the circular dependency of needing the session ID before the session ends.

### Debugging

Build, install (wireless ADB), and launch on SM-A135U — no crashes or
`FATAL EXCEPTION` in logcat.

### Files Changed

| File | Change |
|------|--------|
| `data/SessionUiState.kt` | Added `isMonitorConnected: Boolean` and `currentBpm: Int` |
| `data/MqttRepository.kt` | `connectIfEnabled()` accepts optional session config payload; `connect()` publishes it on handshake |
| `ui/viewmodel/SessionViewModel.kt` | Added MQTT coroutines; HR sample buffer; `buildSessionConfigJson()`; GPS pace-status gate; HR-aware HII time buckets; batch HR insert on stop |
| `ui/screen/ActiveScreen.kt` | Shows live BPM line when `isMonitorConnected` |

---

## Milestone 7 — Barometer Elevation Tracking + Active/Summary Screen Updates

**Date:** 2026-11-30

### Overview

Implemented Android platform barometric pressure sensor tracking for LISS sessions
(elevation gain/loss), improved the heart rate display on the Active screen, and
added a rule-based training suggestion engine on the Summary screen.

### Design Decisions

#### Android SensorManager Barometer (not MQTT)

Elevation is derived from the device's built-in barometric pressure sensor
(`Sensor.TYPE_PRESSURE`) via `SensorManager`, **not** from the MQTT stream.
The Android platform reports pressure in hPa. A new `BarometerRepository` singleton
wraps the listener and exposes `livePressureHpa: MutableStateFlow<Float>`.

The hypsometric formula `h ≈ 8434 × ln(P₀/P)` converts a pair of pressure readings
to an altitude delta in metres. `P₀` is the baseline pressure captured on the first
valid reading after session start; subsequent readings compute the absolute altitude
offset from that baseline, then compare to the previous reading to determine gain or
loss. A 0.5 m threshold per reading filters sensor noise.

Barometer tracking is LISS-only — HII sessions are predominantly stationary and
elevation tracking is not meaningful.

#### `BarometerRepository` lifecycle

```
onStartSession() (LISS only) → barometerRepository.start()
onStopSession()              → barometerRepository.stop()
```

`start()` registers the `SensorEventListener`; on devices without a pressure sensor
it is a no-op and `isActive` stays `false`. `stop()` unregisters and resets
`livePressureHpa` to 0.

#### Elevation in `SessionEntity` (DB schema v4 → v5)

Two new `REAL` columns added to the `sessions` table:
- `elevationGainM` — total metres climbed
- `elevationLossM` — total metres descended (stored as a positive value)

`MIGRATION_4_5` runs two `ALTER TABLE` statements. No data loss for existing rows
(columns default to `0.0`).

#### Removed `livePressurePa` from `MqttRepository`

An uncommitted field added in a previous session (`livePressurePa`) was removed.
Barometric pressure comes from the Android sensor platform, not MQTT.

#### Active Screen improvements

- Content is now wrapped in `verticalScroll` with the Stop button pinned below —
  prevents long sessions from clipping content on small screens.
- When barometer is active (LISS), an Elevation section shows real-time gain/loss
  in metres.
- Heart rate section redesigned: BPM displayed at `displaySmall` size in a
  zone-based colour (green = on target, blue = too slow, red = too fast) with the
  target range displayed below.

#### Summary Screen improvements

- Content is scrollable; New Session button is pinned.
- New Elevation section for LISS sessions that recorded barometer data.
- `buildSuggestions()` private function returns rule-based advice based on:
  - Training type (LISS / HII)
  - LISS sub-type (Running / Racking)
  - Dominant pace bucket (too slow, too fast, on pace)
  - Elevation profile (level, more uphill, more downhill)
  
  Example rules:
  - Too slow + Racking + level/downhill → suggest increasing load or uphill routes
  - Too slow + Running + uphill → note actual effort was higher than speed shows
  - Too fast → suggest reducing load or pace range
  - ≥ 70% on pace → positive reinforcement
  - HII: check whether all intervals were completed

### Debugging

Build completed successfully (`BUILD SUCCESSFUL`, 23 s). On-device install
attempted via wireless ADB (SM-A135U, 172.20.10.3). ADB reported the device as
connected but `adb install` timed out — the phone moved off the wireless debugging
network between build and install. No code errors were identified; the failure is
environmental (network connectivity). Will re-test when device is reconnected.

### Files Changed

| File | Change |
|------|--------|
| `data/BarometerRepository.kt` | **New** — SensorManager TYPE_PRESSURE wrapper |
| `data/MqttRepository.kt` | Removed premature `livePressurePa` field |
| `data/SessionUiState.kt` | Added `isBarometerActive`, `elevationGainM`, `elevationLossM` |
| `data/db/SessionEntity.kt` | Added `elevationGainM` and `elevationLossM` columns |
| `data/db/AppDatabase.kt` | Version 4 → 5; added `MIGRATION_4_5` |
| `CardioTrainingApp.kt` | Added `barometerRepository` lazy property |
| `ui/viewmodel/SessionViewModel.kt` | Added barometer coroutine; start/stop lifecycle; elevation accumulation in state and entity |
| `ui/screen/ActiveScreen.kt` | Scrollable layout; HR zone colour; elevation row for LISS |
| `ui/screen/SummaryScreen.kt` | Scrollable layout; elevation section; rule-based suggestions |

---

## Milestone 8 — Summary Screen Graphs + HIIT Pace Logic Restructure

**Date:** 2026-12-01

### Overview

Implemented Canvas-based line graphs on the Summary screen (HR, Speed, Terrain profile),
restructured the HIIT pace evaluation to use interval-progression rules, and completed
all associated data-layer work (speed/altitude samples persisted in Room).

### HIIT Pace Logic Restructure

The original `HighIntensityInterval.updatePaceStatus(bpm)` did a simple HR-range check.
The new design evaluates _progression_ across intervals rather than instantaneous range:

| Rule (priority order) | Result |
|---|---|
| `bpm ≥ hrTargetMin` on a non-final interval | `TOO_FAST` — target zone entered too early |
| `bpm ≤ prevIntervalEndBpm` (after interval 1) | `TOO_SLOW` — HR failed to progress (same or lower) |
| Otherwise | `ON_PACE` — HR built on the previous interval |

`updatePaceStatus(bpm)` now contains the full evaluation and is called per tick during
work phases (live display) and definitively by `recordIntervalEnd(bpm, isLastInterval)`
at the work→rest transition. `endOfIntervalBpm` is set in `recordIntervalEnd` only —
not during live ticks.

The ViewModel's timer coroutine calls `recordIntervalEnd` using `_uiState.value.currentBpm`
(the last received BPM) when the phase transitions to rest. Per-interval evaluation
results are counted in `hiiOnPaceCount / hiiTooSlowCount / hiiTooFastCount` on
`SessionUiState` and shown as suggestion text on the Summary screen.

HIIT GPS time accumulation was simplified: all ticks accumulate `timeOnPace` as
"total active time" regardless of phase. Per-interval evaluation is tracked separately.

### Speed + Terrain Sample Persistence

A new `SpeedSampleEntity` table (DB v5 → v6, `MIGRATION_5_6`) stores per-GPS-tick
samples for LISS sessions:
- `offsetMs` — elapsed time since session start
- `speedMph` — instantaneous speed
- `distanceMiles` — cumulative distance at this tick
- `altitudeDeltaM` — altitude relative to session start (from `lastAltitudeM`)

Samples are buffered in `pendingSpeedSamples: MutableList<SpeedSampleEntity>` (using
`sessionId = 0` as placeholder) and batch-inserted after the session row is committed
(same pattern as HR samples). `SpeedSampleEntity` is used as the buffer type directly
so the fourth field `altitudeDeltaM` is included without a custom data class.

### Canvas Line Graphs (`SessionLineGraph`)

A new `ui/util/SessionLineGraph.kt` composable draws segmented polylines on a Compose
`Canvas`. Each segment is coloured by a `colorForY: (Float) -> Color` lambda:

**HR graph** (shown when `hrSamples.size ≥ 2`):
- x = `offsetMs.toFloat()`, y = `bpm.toFloat()`
- Blue / Green / Red for below / in / above target zone
- Single green when no HR target is configured

**Speed graph** (LISS only, `speedSamples.size ≥ 2`):
- x = `offsetMs.toFloat()`, y = `speedMph.toFloat()` (converted for metric)
- Blue / Green / Red vs pace min/max

**Terrain profile** (LISS + barometer active, `altitudeDeltaM ≠ 0` present):
- x = `distanceMiles.toFloat()` (cumulative distance), y = `altitudeDeltaM.toFloat()`
- y = 0 is level, y > 0 is above start elevation (uphill), y < 0 is below (downhill)
- Deep orange / Grey / Deep purple for uphill / level / downhill (threshold ± 1 m)
- `yZeroLine = true` draws a faint reference line at y = 0

The graph composable uses `Float` for both axes so HR/Speed charts pass `offsetMs.toFloat()`
while the terrain chart passes `distanceMiles.toFloat()` without a type change.

### Active Screen — HIIT Rest Phase Display

During rest, when monitor data was received:
- "End HR: N bpm" at `titleMedium` size
- Evaluation text in zone colour: "▲ Progressive", "▼ Regressed", or "⚡ Target ceiling hit"

### Build

`BUILD SUCCESSFUL`, zero warnings after redundant `is HighIntensityInterval` check
inside already-smart-cast block was removed.

### Files Changed

| File | Change |
|------|--------|
| `data/domain/HighIntensityInterval.kt` | Progression-rule `updatePaceStatus`; `recordIntervalEnd(bpm, isLastInterval)`; `evaluatingLastInterval` flag; `≤` for TOO_SLOW; `hrTargetMin` for TOO_FAST check |
| `data/db/SpeedSampleEntity.kt` | **New** — offsetMs, speedMph, distanceMiles, altitudeDeltaM |
| `data/db/SpeedSampleDao.kt` | **New** — insert + getSamplesForSession |
| `data/SpeedSampleRepository.kt` | **New** |
| `data/db/AppDatabase.kt` | Version 5 → 6; `MIGRATION_5_6`; `speedSampleDao()` |
| `data/SessionUiState.kt` | Added `lastIntervalEndBpm`, `hiiOnPaceCount/TooSlowCount/TooFastCount` |
| `CardioTrainingApp.kt` | Added `speedSampleRepository` |
| `ui/viewmodel/SessionViewModel.kt` | Speed sample buffering + batch insert; `_lastSessionId` StateFlow; `lastSessionHrSamples` / `lastSessionSpeedSamples`; HIIT BPM coroutine gated on work phase; `recordIntervalEnd` at timer transition |
| `ui/AppContent.kt` | Collects `hrSamples` + `speedSamples` and passes to `SummaryScreen` |
| `ui/util/SessionLineGraph.kt` | **New** — Canvas segmented line chart with `Float` x-axis |
| `ui/screen/ActiveScreen.kt` | HIIT rest phase: end HR + evaluation text |
| `ui/screen/SummaryScreen.kt` | HR graph, Speed graph, Terrain profile; updated HIIT suggestion rules |

---

## Milestone 9 — Archive Screen Updates + FPGA-Override Restoration

**Date:** 2026-12-02

### Overview

Three areas of work completed in this milestone: (1) the Archive screen now shows
expandable session cards with the same graphs as the Summary screen; (2) the HIIT
HR graph was updated across both screens to show three distinct interval-progression
states; (3) the FPGA paceStatus override path was identified as missing and
restored.

### Archive Screen — Expandable Cards with Graphs

#### DB schema v6 → v7

Two columns added to the `sessions` table to store the HR monitor target zone that
was active during the session:
- `hrTargetMin INTEGER NOT NULL DEFAULT 0`
- `hrTargetMax INTEGER NOT NULL DEFAULT 0`

`MIGRATION_6_7` runs two `ALTER TABLE` statements. These are populated from
`_uiState.value.hrTargetMin/hrTargetMax` in `onStopSession()`.  Sessions without a
connected monitor retain the default `0 / 0`, which suppresses HR-zone UI in the
archive.

#### ViewModel — archive selection toggle

A new `_archiveSessionId: MutableStateFlow<Int>` tracks the currently expanded card
ID (0 = none). Two reactive `StateFlow`s — `archiveHrSamples` and
`archiveSpeedSamples` — use `flatMapLatest` on this ID, mirroring the same pattern
used for `lastSessionHrSamples` / `lastSessionSpeedSamples`. `onArchiveSessionSelected(id)`
toggles the value: selecting an already-open card sets the ID to 0, collapsing it.

#### ArchiveCard — expandable layout

`ArchiveCard` now accepts `isExpanded`, `hrSamples`, `speedSamples`, and `onToggle`
parameters. The entire card is wrapped in `clickable` to toggle expansion.

Expanded content added:

| Section | Condition |
|---------|-----------|
| Elevation (↑ Gained / ↓ Lost) | `elevationGainM > 0 \|\| elevationLossM > 0` |
| HR target zone display | `hrTargetMin > 0` |
| HR graph | `hrSamples.size ≥ 2` |
| Speed graph | LISS and `speedSamples.size ≥ 2` |
| Terrain profile | LISS and any `altitudeDeltaM ≠ 0` |

The archive always displays speed in Imperial (mph) since no live unit state is
available outside a session.

### HIIT HR Graph — Three-State Interval Coloring

#### `SessionLineGraph` API change

`colorForY: (Float) -> Color` renamed to `colorFor: (x: Float, y: Float) -> Color`.
The added `x` parameter (data-space value, e.g. `offsetMs`) allows callers to key
color on position rather than just y-value. All existing call sites that only need
y use `{ _, y -> … }` with no functional change.

#### `buildHiiHrColorFn`

A private helper (duplicated in `SummaryScreen` and `ArchiveScreen`) reconstructs
per-interval `PaceStatus` from the HR sample trace and returns a
`(offsetMs: Float, bpm: Float) -> Color` lambda:

1. `phaseDurationMs = durationSetMs / (numIntervals × 2)`
2. For each work interval `i`, find the last HR sample in that phase → `endBpm[i]`
3. Apply the same rules as `HighIntensityInterval.recordIntervalEnd` /
   `updatePaceStatus`:
   - `endBpm ≥ hrTargetMin` on a non-final interval → `TOO_FAST` (red)
   - `endBpm ≤ prevIntervalEndBpm` (after interval 1) → `TOO_SLOW` (blue)
   - otherwise → `ON_PACE` (green)
4. The returned lambda maps `offsetMs → phaseIndex → intervalIndex → Color`.
   Rest-phase samples inherit the colour of the preceding work interval.

HIIT HR graph legend: **Progressing** (green) / **Stagnated / Regressed** (blue) /
**Ceiling hit** (red).

LISS HR graph coloring is unchanged — range-based (blue / green / red vs
`hrTargetMin..hrTargetMax`).

### FPGA-Override Restoration

#### Problem identified

The Proposal specifies that the Monitor publishes **both BPM and paceStatus**
(`"Too fast, too slow, on pace"`) over `cardio/biometrics`.  The old `parseBpm()`
function only extracted the `bpm` field from the JSON payload, silently discarding
any `paceStatus` sent by the FPGA.  The ViewModel's MQTT BPM coroutine always called
`session.updatePaceStatus(bpm)` app-side, so the FPGA-override path was never
implemented.

#### Fix — `MqttRepository`

`parseBpm()` replaced by `parsePayload()`, which now also sets
`livePaceStatus: MutableStateFlow<PaceStatus?>`:

| Payload format | `liveBpm` | `livePaceStatus` |
|----------------|-----------|-----------------|
| Plain integer `"72"` | 72 | null |
| JSON `{"bpm": 72}` | 72 | null |
| JSON `{"bpm": 72, "paceStatus": "TOO_FAST"}` | 72 | `PaceStatus.TOO_FAST` |

Valid `"paceStatus"` values: `"ON_PACE"`, `"TOO_FAST"`, `"TOO_SLOW"`. Any
unrecognised string resolves to null (app falls back to its own computation).
`livePaceStatus` resets to null on `disconnect()`.

#### Fix — `SessionViewModel`

The MQTT BPM coroutine now checks `mqttRepository.livePaceStatus.value` on each
tick. When non-null, `session.paceStatus` is assigned directly (FPGA wins). When
null, `session.updatePaceStatus(bpm)` is called as before.

#### Planned migration to monitor

The app-side progression evaluation logic — `updatePaceStatus(bpm)` for all training
types and `recordIntervalEnd(bpm, isLastInterval)` for HIIT — is intended to migrate
to the monitor firmware side once the full apparatus is integrated.  When this
migration is complete the FPGA/ESP will compute and publish paceStatus in every
biometrics message, and the app-side `updatePaceStatus` / `recordIntervalEnd` calls
will become dead code (removed at that point).  The FPGA-override path added in this
milestone is the receiver hook that makes this migration possible without any further
changes to the Android app.

### Files Changed

| File | Change |
|------|--------|
| `data/db/SessionEntity.kt` | Added `hrTargetMin: Int` and `hrTargetMax: Int` columns |
| `data/db/AppDatabase.kt` | Version 6 → 7; added `MIGRATION_6_7` |
| `data/MqttRepository.kt` | `parseBpm` → `parsePayload`; added `livePaceStatus: MutableStateFlow<PaceStatus?>`; resets on disconnect |
| `ui/viewmodel/SessionViewModel.kt` | Added `_archiveSessionId`, `archiveSessionId`, `archiveHrSamples`, `archiveSpeedSamples`, `onArchiveSessionSelected()`; FPGA-override check in MQTT BPM coroutine; `hrTargetMin/Max` stored in `SessionEntity` on stop |
| `ui/AppContent.kt` | Collects archive selection + sample flows; passes to `ArchiveScreen` |
| `ui/util/SessionLineGraph.kt` | `colorForY: (Float) → Color` → `colorFor: (Float, Float) → Color`; passes `x1` to `colorFor` in `drawGraph` |
| `ui/screen/SummaryScreen.kt` | `buildHiiHrColorFn`; three-state HII HR graph; `colorFor` call sites updated |
| `ui/screen/ArchiveScreen.kt` | Expandable `ArchiveCard` with elevation, HR zone, HR graph, Speed graph, Terrain profile; `buildHiiHrColorFn`; `colorFor` call sites updated |

---

## Milestone 10 — Standalone Testing, Debug Console & Architecture Decisions

**Date:** 2026-12-04

### Overview

Milestone 10 marks the beginning of standalone app testing on a physical device (SM-A135U, Android 12). The main deliverables this milestone are:

1. A **Debug Console** feature for in-app MQTT and logcat visibility during testing.
2. **Universal navigation** to the Debug Console from every screen via a dedicated icon button.
3. A key **architecture decision** to move pace status determination fully to the app side.
4. A **broker URL correction** to match the ESP32 bridge's configured public broker.

Formal end-to-end integration testing (monitor ↔ app) has not yet been conducted and will be documented in future additions to this milestone entry.

---

### Feature: Debug Console

A development-only console that surfaces MQTT and logcat activity without requiring a laptop or USB connection during field testing.

#### Motivation

During initial device testing it became impractical to keep a laptop attached while moving around with the device. A built-in console allows the app's internal communication to be observed directly on the phone screen.

#### Behaviour

When enabled in **Settings → Development Options**:

- Captures `logcat` warning and error output for the app's own process via `Runtime.exec(["logcat", "-v", "brief", "*:W"])`. Android 4.1+ automatically scopes logcat to the calling app's UID without root.
- Receives MQTT pub/receive events injected by `MqttRepository` via an `onConsoleLog` callback, appending them to the same in-memory ring buffer (capped at 200 entries).
- When **Save last session log** is also enabled, each entry is appended in real-time to `files/debug_log_current.txt` in internal storage. On the next app launch, this file is archived to `debug_log_last.txt` and loaded into the UI's "Last Session Log" section. The file can be pulled via ADB:  
  `adb pull /data/data/edu.pdx.joram2.cardiotraining/files/debug_log_last.txt`

#### New files

| File | Purpose |
|---|---|
| `data/ConsoleLogEntry.kt` | Data class: `timestamp`, `message`, `type` (ERROR / WARNING / MQTT_PUB / MQTT_RCV / INFO) |
| `data/DebugConsoleRepository.kt` | Application-scoped; manages logcat capture coroutine, `entries` ring buffer, and file persistence |
| `ui/viewmodel/DebugConsoleViewModel.kt` | Exposes `entries`, `savedLogText`, `isMonitorConnected` as `StateFlow` to the UI |
| `ui/screen/DebugConsoleScreen.kt` | Full-screen console: MQTT topics table, live log (LazyColumn, auto-scroll), last session log section |

#### Modified files

| File | Change |
|---|---|
| `data/MqttRepository.kt` | Added `onConsoleLog: ((ConsoleLogEntry) -> Unit)?` callback; fires `MQTT_PUB` on `publishSessionConfig` and `MQTT_RCV` on each received biometrics payload |
| `data/SettingsRepository.kt` | Added `KEY_DEBUG_CONSOLE_ENABLED`, `KEY_DEBUG_SAVE_LOG`, corresponding `Flow` accessors and `suspend` setters |
| `data/SettingsUiState.kt` | Added `debugConsoleEnabled` and `debugSaveLog` fields |
| `ui/viewmodel/SettingsViewModel.kt` | Nested `combine` for 6 flows (Kotlin `combine` supports ≤5 parameters; outer combine pairs base 4-flow state with a 2-flow debug state pair); added `onDebugConsoleEnabledChanged`, `onDebugSaveLogChanged` |
| `CardioTrainingApp.kt` | Instantiates `DebugConsoleRepository`; wires `MqttRepository.onConsoleLog` post-construction via `.also {}` to avoid a constructor dependency cycle |

---

### Feature: Settings Screen Reorganisation

The Settings screen was restructured into labelled sections for clarity:

- **Profile** — Date of birth (used to compute max HR for zone calculation).
- **Biometric Monitor** — Monitor enabled toggle + MQTT broker host and port.
- **Development Options** — Debug Console toggle; "Save last session log" checkbox (disabled and greyed when console is off); "View Debug Console" shortcut button (shown only when console enabled).

---

### Feature: Universal Debug Console Navigation

A dedicated icon button (`ic_debug_console` vector drawable, converted from SVG at svgrepo.com/show/361113) is placed in the top-right corner of every screen's header:

- **Home screen**: appears to the left of the existing ⚙ Settings gear icon.
- **All other screens** (Setup, Active, Summary, Archive, Settings): appears at the right end of the back-arrow header row.
- The icon is hidden (button lambda is `null`) when Debug Console is disabled in Settings.
- The `DebugConsoleScreen` itself does not carry the icon.

The `NavHostController` was hoisted from `AppContent` up to `MainActivity` so the debug console route (`debug_console`) can be reached from any navigation destination. `AppContent` now accepts `NavHostController` as a parameter.

---

### Architecture Decision: Pace Status Determination Moved to App

**Decision (confirmed with professors and teammates):** The biometric monitor is responsible only for sampling heart rate and publishing BPM values over MQTT. Pace status (TOO_SLOW / ON_PACE / TOO_FAST) is computed entirely by the Android app.

**Previous design:** The FPGA was planned to optionally include a `"paceStatus"` field in the `cardio/biometrics` JSON payload, overriding the app's own computation (the "FPGA-override" path introduced in Milestone 9).

**Rationale:**
- Keeps the monitor firmware focused on a single responsibility: reliable HR sampling.
- Avoids duplicating training-zone logic (target BPM ranges, HIIT interval progression) across two codebases.
- Simplifies the MQTT protocol — the monitor's only outbound message is `{"bpm": N}` (or a plain integer).
- The app already has correct, tested pace-status logic used in standalone (GPS-only) mode; reusing it for the monitor path ensures consistent behaviour.

**Changes:**

| File | Change |
|---|---|
| `data/MqttRepository.kt` | Removed `livePaceStatus: MutableStateFlow<PaceStatus?>` field; removed paceStatus parsing from `parsePayload()`; simplified to accept `"N"` or `{"bpm": N}` only; updated class-level and method KDoc |
| `ui/viewmodel/SessionViewModel.kt` | Removed FPGA-override branch (`val fpgaStatus = mqttRepository.livePaceStatus.value` and surrounding `if/else`); MQTT BPM coroutine now unconditionally calls `session.updatePaceStatus(bpm)` for both LISS and HII training types |

The session-config payload published to `cardio/session` at session start is unchanged — the monitor still receives `hrTargetMin`, `hrTargetMax`, `type`, `subType`, `durationMs`, and `numIntervals` (HII only) so it can know when a session is active and what parameters are in use.

---

### Fix: Default MQTT Broker Host

The app's hardcoded default broker host was `192.168.1.100` (a local IP placeholder). It has been corrected to `broker.hivemq.com` to match the public HiveMQ broker configured in `sw/esp32Bridge/src/network_config.json`. Port remains `1883`.

> Note: DataStore persists a user-entered broker host across installs. Existing installs with the old IP will keep it until manually updated in Settings → Biometric Monitor.

---

### Testing Status

Initial app installation to SM-A135U (Android 12) was completed via USB ADB (`adb install -r`). The app launches, navigates between screens, and stores/retrieves sessions from the Room database.

**Not yet tested:**
- End-to-end MQTT communication with the ESP32 bridge and FPGA monitor hardware.
- Debug Console live log and save-to-file behaviour under real MQTT traffic.
- HR-based pace status accuracy with live sensor data.
- HIIT interval progression coloring with real HR samples.

Future additions to this milestone entry will document integration test results as hardware testing progresses.

---

### Files Changed This Milestone

| File | Change |
|---|---|
| `data/ConsoleLogEntry.kt` | NEW — console entry data class |
| `data/DebugConsoleRepository.kt` | NEW — logcat capture, ring buffer, file persistence |
| `data/MqttRepository.kt` | Debug console callback; paceStatus removed; broker default corrected |
| `data/SettingsRepository.kt` | Debug console + save log keys and flows; broker default corrected |
| `data/SettingsUiState.kt` | `debugConsoleEnabled`, `debugSaveLog` fields |
| `ui/viewmodel/DebugConsoleViewModel.kt` | NEW — exposes console state to UI |
| `ui/viewmodel/SettingsViewModel.kt` | Nested combine for 6 flows; debug console callbacks |
| `ui/screen/DebugConsoleScreen.kt` | NEW — console UI |
| `ui/screen/SettingsScreen.kt` | Reorganised into Profile / Biometric Monitor / Development Options sections |
| `ui/screen/HomeScreen.kt` | Debug console icon button added |
| `ui/screen/ActiveScreen.kt` | Header Row added; debug console icon button |
| `ui/screen/SetupScreen.kt` | Debug console icon button added |
| `ui/screen/SummaryScreen.kt` | Debug console icon button added |
| `ui/screen/ArchiveScreen.kt` | Debug console icon button added |
| `ui/util/DebugConsoleIconButton.kt` | NEW — reusable icon button composable |
| `ui/AppContent.kt` | Accepts `NavHostController` param; `debug_console` route; per-route debug icon wiring; Settings callbacks updated |
| `MainActivity.kt` | `NavHostController` hoisted; passed to `AppContent` |
| `ui/viewmodel/SessionViewModel.kt` | FPGA-override removed; unconditional `updatePaceStatus(bpm)` |
| `res/drawable/ic_debug_console.xml` | NEW — vector drawable converted from SVG |

---

### Update: Simplified `cardio/session` Protocol to Run Flag

**Decision:** With pace status computation moved to the app, the monitor no longer needs training-zone parameters. The `cardio/session` payload was replaced with a single boolean field:

| Event | Payload |
|---|---|
| Session start | `{"run": true}` |
| Session end | `{"run": false}` |

**Previous payload** contained `type`, `subType`, `durationMs`, `hrTargetMin`, `hrTargetMax`, and (for HII) `numIntervals` — all of which were only needed to compute pace status on the monitor. Now that the app owns that computation, the monitor only needs to know when to start and stop sampling.

**Changes:**

| File | Change |
|---|---|
| `data/MqttRepository.kt` | Renamed `publishSessionConfig` → `publishToSession`; renamed `sessionConfigJson` parameter → `sessionPayload` throughout; `disconnect()` now publishes `{"run":false}` before tearing down the connection; updated KDoc to document the new two-message protocol |
| `ui/viewmodel/SessionViewModel.kt` | Replaced `buildSessionConfigJson()` call with inline `{"run":true}` literal; removed `buildSessionConfigJson()` helper method entirely; removed unused `org.json.JSONObject` import |

---

### Update: MQTT Connection Logging & Topic Namespace

#### Fix: Silent MQTT Connection Failures

Initial device testing revealed that broker connection failures were invisible in the Debug Console. The `connect()` path in `MqttRepository` called `return@whenComplete` on error with no log entry, so users had no feedback on whether the connection was attempted, succeeded, or failed.

Three INFO/ERROR entries are now emitted to the console:

| Event | Type | Message |
|---|---|---|
| Connection attempt begins | INFO | `Connecting to <host>:<port>…` |
| Handshake succeeded | INFO | `Connected to <host>:<port>` |
| Handshake failed | ERROR | `Connection failed: <error message>` |

#### Change: Topic Namespace Prefix

All MQTT topic strings were prefixed with `psu/ece/544_558/` to reduce the chance of collisions with other clients on the shared public broker:

| Before | After |
|---|---|
| `cardio/biometrics` | `psu/ece/544_558/cardio/biometrics` |
| `cardio/session` | `psu/ece/544_558/cardio/session` |

The topic strings are defined as constants in `MqttRepository.TOPIC_BIOMETRICS` and `MqttRepository.TOPIC_SESSION`; all publish, subscribe, and Debug Console display sites reference these constants, so no other files required changes.

**File changed:** `data/MqttRepository.kt`

---

### Update: IPv4 Preference Fix for MQTT Connection Timeout

#### Problem

After adding the INTERNET permission, device testing revealed a new failure:

```
Connection failed: io.netty.channel.ConnectTimeoutException:
  connection timed out: broker.hivemq.com/[2a01:578:13::37d:3b80]:1883
```

The HiveMQ Netty client resolves the broker hostname via the system DNS and connects to whichever address is returned first. On the test network (university Wi-Fi), DNS returns an IPv6 address (`2a01:578:13::37d:3b80`) first, but the network does not route IPv6 traffic to the public broker — resulting in a 10-second timeout before the connection attempt is abandoned.

#### Fix

`MqttRepository.connect()` now performs an explicit DNS lookup on the IO dispatcher using `InetAddress.getAllByName()`, filters the results for the first `Inet4Address`, and passes that resolved address directly to the HiveMQ client builder via `serverHost(InetAddress)`. Because a concrete `InetAddress` is supplied instead of a hostname string, the Netty client skips its own internal DNS resolution entirely and dials the IPv4 address directly.

If DNS resolution fails or returns no IPv4 results, the method falls back to passing the hostname string as before (preserving the original behaviour on IPv6-capable networks).

The "Connecting to…" log message now also shows the resolved IP:

```
Connecting to broker.hivemq.com (18.185.216.138):1883…
```

| File | Change |
|---|---|
| `data/MqttRepository.kt` | `connect()` wrapped in `scope.launch`; IPv4 DNS pre-resolution added before client construction; imports `java.net.Inet4Address` and `java.net.InetAddress` |

---

### Integration Testing Results

**Date:** 2026-12-05

#### Result: Success

End-to-end integration between the Android app and the biometric monitor was successful. The full data path was verified:

```
Pulse sensor → Pmod AD1 → FPGA (MicroBlaze BPM detection) → Pmod ESP32 → MQTT broker → Android app
```

- Starting a session in the app publishes `{"run": true}` on `psu/ece/544_558/cardio/session`, and the ESP32 bridge begins publishing heart rate.
- The app receives `{"bpm": N}` on `psu/ece/544_558/cardio/biometrics`, displays the live heart rate, and computes pace status (TOO_SLOW / ON_PACE / TOO_FAST) from it, as described in the architecture decision above.
- Ending the session publishes `{"run": false}`, and the bridge stops publishing.
- Completed sessions are saved with their HR samples, and the Summary and Archive screens draw the heart-rate graphs from the live sensor data.

Only a few edits were needed on the app side to complete integration. These were protocol and connectivity adjustments (see the *Update* sections above: the `{"run": true/false}` session flag, MQTT connection logging and the topic namespace, and the IPv4 preference fix). No changes were required to the session, pace-status, or summary logic.

#### Known Bug: Settings Reset to Defaults When Re-entering the Settings Screen

**Status:** Open

**Symptom:** User-entered values for the **MQTT broker host/port** and **date of birth** are saved correctly and stay in effect, but only **until** the user opens the Settings screen again. On re-entering Settings, these fields reset to the app defaults (`broker.hivemq.com`, `1883`, `1995-01-01`), and the defaults overwrite the saved values. Toggles such as *Monitor enabled* and the Debug Console options are not affected.

**Suspected cause:**

1. Each visit to the Settings route creates a new `SettingsViewModel`. Its `uiState` uses `stateIn(..., initialValue = SettingsUiState())`, so for the first frame the state holds the defaults from `SettingsUiState` rather than the stored DataStore values.
2. `SettingsScreen` seeds `hostText`, `portText`, and `dobText` from that state with `remember(state.…)`.
3. The text fields save their value in `Modifier.onFocusChanged { if (!focus.isFocused) … }`. Compose calls `onFocusChanged` once with the initial (unfocused) state when the modifier is first attached. That call happens while the fields still hold the defaults, so `onBrokerHostChanged`, `onBrokerPortChanged`, and `onDateOfBirthChanged` write the defaults back to DataStore. The switches save only on user interaction, which is why they are unaffected.

**Possible fixes (not yet implemented):**

- Save a field only after it has actually been focused and then loses focus (track a `wasFocused` flag per field).
- Or save on an explicit IME action (`KeyboardActions(onDone = …)`) or a Save button instead of on focus loss.
- Optionally, model the "not yet loaded" state (e.g. nullable `uiState` or a `loaded` flag) so the screen doesn't show defaults before the stored values arrive.

**Workaround:** After re-entering Settings, re-enter the broker host, port, and date of birth before starting a session.

| File | Relevant code |
|---|---|
| `ui/screen/SettingsScreen.kt` | `remember(state.…)` text state; `onFocusChanged` save handlers for DOB, host, and port |
| `ui/viewmodel/SettingsViewModel.kt` | `stateIn(initialValue = SettingsUiState())` |
| `data/SettingsUiState.kt` | Default values for `brokerHost`, `brokerPort`, `dateOfBirth` |
