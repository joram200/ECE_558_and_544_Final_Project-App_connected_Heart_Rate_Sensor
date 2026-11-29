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
