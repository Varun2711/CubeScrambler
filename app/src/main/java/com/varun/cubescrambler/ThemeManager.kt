package com.varun.cubescrambler

import android.content.Context
import android.os.Build
import androidx.appcompat.app.AppCompatActivity
import androidx.appcompat.app.AppCompatDelegate
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsControllerCompat
import java.time.LocalTime

/**
 * User-selectable theme modes cycled via the header theme pill:
 * `AUTO -> LIGHT -> DARK -> AUTO`.
 */
enum class ThemeMode {
    AUTO,
    LIGHT,
    DARK;

    /** Returns the next [ThemeMode] in the three-way toggle cycle. */
    fun next(): ThemeMode = when (this) {
        AUTO -> LIGHT
        LIGHT -> DARK
        DARK -> AUTO
    }
}

/**
 * Persists [ThemeMode], resolves time-of-day dark mode for [ThemeMode.AUTO],
 * updates [AppCompatDelegate] night mode, and configures true edge-to-edge system bars.
 */
object ThemeManager {
    private const val PREFS_NAME = "cube_scrambler_prefs"
    private const val KEY_THEME_MODE = "theme_mode"

    /** Reads the persisted [ThemeMode], defaulting to [ThemeMode.AUTO] if unset or invalid. */
    fun getMode(context: Context): ThemeMode {
        val prefs = context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
        val stored = prefs.getString(KEY_THEME_MODE, ThemeMode.AUTO.name)
        return runCatching { ThemeMode.valueOf(stored ?: ThemeMode.AUTO.name) }
            .getOrDefault(ThemeMode.AUTO)
    }

    /** Persists the selected [ThemeMode] asynchronously to SharedPreferences. */
    fun setMode(context: Context, mode: ThemeMode) {
        context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
            .edit()
            .putString(KEY_THEME_MODE, mode.name)
            .apply()
    }

    /**
     * Resolves whether dark mode should be active for [mode].
     * In [ThemeMode.AUTO], hours 06:00–17:59 (`6..17`) resolve to light and 18:00–05:59 to dark.
     */
    fun resolveIsDark(mode: ThemeMode, hour: Int = LocalTime.now().hour): Boolean = when (mode) {
        ThemeMode.AUTO -> hour !in 6..17
        ThemeMode.LIGHT -> false
        ThemeMode.DARK -> true
    }

    /**
     * Applies the resolved night mode via [AppCompatDelegate] and returns whether dark mode is active.
     * Call before `super.onCreate()` or when switching themes at runtime.
     */
    fun applyTheme(context: Context): Boolean {
        val isDark = resolveIsDark(getMode(context))
        val targetNightMode = if (isDark) {
            AppCompatDelegate.MODE_NIGHT_YES
        } else {
            AppCompatDelegate.MODE_NIGHT_NO
        }
        if (AppCompatDelegate.getDefaultNightMode() != targetNightMode) {
            AppCompatDelegate.setDefaultNightMode(targetNightMode)
        }
        return isDark
    }

    /**
     * Enables full edge-to-edge drawing behind system bars, disables API 29+ contrast scrims
     * (keeping 3-button nav bars transparent over the GL canvas), and updates bar icon contrast.
     */
    fun configureEdgeToEdge(activity: AppCompatActivity, isDark: Boolean) {
        val window = activity.window
        WindowCompat.setDecorFitsSystemWindows(window, false)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            window.isNavigationBarContrastEnforced = false
            window.isStatusBarContrastEnforced = false
        }
        val controller = WindowInsetsControllerCompat(window, window.decorView)
        controller.isAppearanceLightStatusBars = !isDark
        controller.isAppearanceLightNavigationBars = !isDark
    }
}
