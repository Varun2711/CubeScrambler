package com.varun.cubescrambler

import android.content.Context
import androidx.appcompat.app.AppCompatDelegate
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Instrumented tests verifying [ThemeManager] SharedPreferences persistence and
 * [AppCompatDelegate] night-mode application on an Android runtime.
 */
@RunWith(AndroidJUnit4::class)
class ThemeManagerInstrumentedTest {

    private lateinit var context: Context

    @Before
    fun setUp() {
        context = InstrumentationRegistry.getInstrumentation().targetContext
        clearPrefs()
    }

    @After
    fun tearDown() {
        clearPrefs()
        AppCompatDelegate.setDefaultNightMode(AppCompatDelegate.MODE_NIGHT_FOLLOW_SYSTEM)
    }

    private fun clearPrefs() {
        context.getSharedPreferences(ThemeManager.PREFS_NAME, Context.MODE_PRIVATE)
            .edit()
            .clear()
            .commit()
    }

    @Test
    fun getMode_defaultsToAutoWhenUnset() {
        assertEquals(ThemeMode.AUTO, ThemeManager.getMode(context))
    }

    @Test
    fun getMode_fallsBackToAutoWhenStoredValueIsInvalid() {
        context.getSharedPreferences(ThemeManager.PREFS_NAME, Context.MODE_PRIVATE)
            .edit()
            .putString("theme_mode", "INVALID_MODE")
            .commit()

        assertEquals(ThemeMode.AUTO, ThemeManager.getMode(context))
    }

    @Test
    fun setMode_persistsAcrossReads() {
        ThemeManager.setMode(context, ThemeMode.LIGHT)
        assertEquals(ThemeMode.LIGHT, ThemeManager.getMode(context))

        ThemeManager.setMode(context, ThemeMode.DARK)
        assertEquals(ThemeMode.DARK, ThemeManager.getMode(context))

        ThemeManager.setMode(context, ThemeMode.AUTO)
        assertEquals(ThemeMode.AUTO, ThemeManager.getMode(context))
    }

    @Test
    fun applyTheme_updatesAppCompatDelegateNightMode() {
        ThemeManager.setMode(context, ThemeMode.LIGHT)
        val isDarkLight = ThemeManager.applyTheme(context)
        assertEquals(false, isDarkLight)
        assertEquals(AppCompatDelegate.MODE_NIGHT_NO, AppCompatDelegate.getDefaultNightMode())

        ThemeManager.setMode(context, ThemeMode.DARK)
        val isDarkDark = ThemeManager.applyTheme(context)
        assertEquals(true, isDarkDark)
        assertEquals(AppCompatDelegate.MODE_NIGHT_YES, AppCompatDelegate.getDefaultNightMode())
    }
}
