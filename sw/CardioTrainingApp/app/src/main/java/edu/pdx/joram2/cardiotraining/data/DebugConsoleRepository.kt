package edu.pdx.joram2.cardiotraining.data

import android.content.Context
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.File
import java.time.Instant
import java.time.ZoneId
import java.time.format.DateTimeFormatter

private val FILE_TIME_FMT: DateTimeFormatter = DateTimeFormatter
    .ofPattern("HH:mm:ss.SSS")
    .withZone(ZoneId.systemDefault())

private fun formatTs(ms: Long): String = FILE_TIME_FMT.format(Instant.ofEpochMilli(ms))

/**
 * Application-scoped debug console.
 *
 * When the "Debug Console" setting is enabled:
 *   - Captures this process's logcat output (W and E levels) via a background coroutine.
 *   - Receives MQTT pub/receive events injected by [MqttRepository] via [addEntry].
 *   - Maintains an in-memory ring buffer of the last 200 [ConsoleLogEntry]s exposed as
 *     [entries].
 *
 * When "Save last session log" is also enabled:
 *   - Each entry is appended in real-time to `files/debug_log_current.txt` in internal
 *     storage.
 *   - On the next app start, `debug_log_current.txt` is archived to `debug_log_last.txt`
 *     and its text is loaded into [savedLogText].
 *   - `debug_log_last.txt` is retrievable via ADB:
 *     `adb pull /data/data/edu.pdx.joram2.cardiotraining/files/debug_log_last.txt`
 */
class DebugConsoleRepository(
    private val context            : Context,
    private val settingsRepository : SettingsRepository
) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main)

    /** In-memory ring buffer — newest entries appended at the end, capped at 200. */
    val entries: MutableStateFlow<List<ConsoleLogEntry>> = MutableStateFlow(emptyList())

    /** Raw text of the previous session's saved log; empty string when none exists. */
    val savedLogText: MutableStateFlow<String> = MutableStateFlow("")

    @Volatile private var consoleEnabled = false
    @Volatile private var saveEnabled    = false

    private var logcatJob: Job? = null

    // ── Files ─────────────────────────────────────────────────────────────────

    private val currentLogFile: File get() = File(context.filesDir, "debug_log_current.txt")
    private val lastLogFile   : File get() = File(context.filesDir, "debug_log_last.txt")

    // ── Init ──────────────────────────────────────────────────────────────────

    init {
        // Shadow settings reactively
        scope.launch {
            settingsRepository.debugConsoleEnabled.collect { enabled ->
                consoleEnabled = enabled
                if (enabled) startLogcatCapture() else stopLogcatCapture()
            }
        }
        scope.launch {
            settingsRepository.debugSaveLog.collect { save ->
                saveEnabled = save
            }
        }
        // On fresh app start: archive any log file left by the previous session.
        scope.launch {
            val saveNow = settingsRepository.debugSaveLog.first()
            if (saveNow) archivePreviousLog()
        }
    }

    // ── Public API ────────────────────────────────────────────────────────────

    /**
     * Adds an entry to the in-memory buffer.  Also appends to the current-session
     * log file when "save last session" is enabled.
     *
     * Thread-safe — may be called from any thread (HiveMQ callback threads, IO pool, Main).
     */
    fun addEntry(entry: ConsoleLogEntry) {
        entries.update { (it + entry).takeLast(200) }
        if (saveEnabled) {
            scope.launch(Dispatchers.IO) { appendToCurrentLog(entry) }
        }
    }

    // ── Logcat capture ────────────────────────────────────────────────────────

    private fun startLogcatCapture() {
        if (logcatJob?.isActive == true) return
        addEntry(ConsoleLogEntry(System.currentTimeMillis(), "Debug console started", ConsoleLogEntry.Type.INFO))
        logcatJob = scope.launch(Dispatchers.IO) {
            runCatching {
                // Android 4.1+: logcat without root only shows the current app's UID logs.
                val process = Runtime.getRuntime().exec(arrayOf("logcat", "-v", "brief", "*:W"))
                process.inputStream.bufferedReader().use { reader ->
                    for (line in reader.lineSequence()) {
                        if (!consoleEnabled) break
                        parseLogcatLine(line)?.let { entry ->
                            withContext(Dispatchers.Main) { addEntry(entry) }
                        }
                    }
                }
                process.destroy()
            }
        }
    }

    private fun stopLogcatCapture() {
        logcatJob?.cancel()
        logcatJob = null
        addEntry(ConsoleLogEntry(System.currentTimeMillis(), "Debug console stopped", ConsoleLogEntry.Type.INFO))
    }

    /**
     * Parses a logcat `-v brief` line of the form:
     *   `W/TagName(1234): message text`
     *   `E/TagName(1234): message text`
     *
     * Returns null for any other format (INFO, DEBUG, VERBOSE, header lines).
     */
    private fun parseLogcatLine(line: String): ConsoleLogEntry? {
        if (line.length < 4) return null
        val level = line[0]
        if (level != 'W' && level != 'E') return null
        if (line[1] != '/') return null
        // Extract tag and message: "W/Tag(PID): msg"
        val colonIdx = line.indexOf(')')
        if (colonIdx < 0) return null
        val msg = line.substringAfter("): ").trim().ifBlank { line.trim() }
        val type = if (level == 'E') ConsoleLogEntry.Type.ERROR else ConsoleLogEntry.Type.WARNING
        return ConsoleLogEntry(System.currentTimeMillis(), msg, type)
    }

    // ── File persistence ──────────────────────────────────────────────────────

    private suspend fun archivePreviousLog() = withContext(Dispatchers.IO) {
        if (!currentLogFile.exists()) return@withContext
        runCatching {
            currentLogFile.copyTo(lastLogFile, overwrite = true)
            val text = lastLogFile.readText()
            withContext(Dispatchers.Main) { savedLogText.value = text }
            currentLogFile.delete()
        }
    }

    private fun appendToCurrentLog(entry: ConsoleLogEntry) {
        runCatching {
            currentLogFile.appendText(
                "[${formatTs(entry.timestamp)}] ${entry.type.name.padEnd(8)} ${entry.message}\n"
            )
        }
    }
}
