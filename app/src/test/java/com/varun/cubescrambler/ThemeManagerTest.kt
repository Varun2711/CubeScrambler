package com.varun.cubescrambler

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * JVM unit tests verifying [ThemeMode] cycling and time-of-day resolution in [ThemeManager].
 */
class ThemeManagerTest {

    @Test
    fun themeMode_next_cyclesThroughAllModes() {
        assertEquals(ThemeMode.LIGHT, ThemeMode.AUTO.next())
        assertEquals(ThemeMode.DARK, ThemeMode.LIGHT.next())
        assertEquals(ThemeMode.AUTO, ThemeMode.DARK.next())
    }

    @Test
    fun resolveIsDark_autoMode_usesDaylightWindow6To17() {
        // Night hours (00:00..05:59 and 18:00..23:59) should resolve to dark
        assertTrue(ThemeManager.resolveIsDark(ThemeMode.AUTO, hour = 0))
        assertTrue(ThemeManager.resolveIsDark(ThemeMode.AUTO, hour = 5))
        assertTrue(ThemeManager.resolveIsDark(ThemeMode.AUTO, hour = 18))
        assertTrue(ThemeManager.resolveIsDark(ThemeMode.AUTO, hour = 23))

        // Daylight hours (06:00..17:59) should resolve to light
        assertFalse(ThemeManager.resolveIsDark(ThemeMode.AUTO, hour = 6))
        assertFalse(ThemeManager.resolveIsDark(ThemeMode.AUTO, hour = 12))
        assertFalse(ThemeManager.resolveIsDark(ThemeMode.AUTO, hour = 17))
    }

    @Test
    fun resolveIsDark_explicitModes_ignoreHourOfDay() {
        for (hour in listOf(0, 6, 12, 18, 23)) {
            assertFalse(ThemeManager.resolveIsDark(ThemeMode.LIGHT, hour = hour))
            assertTrue(ThemeManager.resolveIsDark(ThemeMode.DARK, hour = hour))
        }
    }
}
