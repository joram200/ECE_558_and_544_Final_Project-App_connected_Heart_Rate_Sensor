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

### No Changes Required

- `MainActivity.kt`: The existing `Scaffold` correctly provides system-bar
  insets to `AppContent`; no structural changes needed.
- `SessionViewModel.kt`: All state and event handlers are unchanged. The
  `AppScreen` enum continues to govern the Setup/Active/Summary sub-flow.
- `SessionUiState.kt`, all domain models, database, and service classes:
  unchanged.
