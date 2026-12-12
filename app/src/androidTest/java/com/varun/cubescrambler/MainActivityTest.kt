package com.varun.cubescrambler

import androidx.test.core.app.ActivityScenario
import androidx.test.espresso.Espresso.onView
import androidx.test.espresso.action.ViewActions.click
import androidx.test.espresso.action.ViewActions.swipeLeft
import androidx.test.espresso.assertion.ViewAssertions.matches
import androidx.test.espresso.matcher.ViewMatchers.Visibility
import androidx.test.espresso.matcher.ViewMatchers.isDisplayed
import androidx.test.espresso.matcher.ViewMatchers.withEffectiveVisibility
import androidx.test.espresso.matcher.ViewMatchers.withId
import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Test
import org.junit.runner.RunWith

/**
 * Instrumented Espresso tests for [MainActivity] UI controls, camera recenter visibility,
 * and state preservation across theme-change activity recreation.
 */
@RunWith(AndroidJUnit4::class)
class MainActivityTest {

    @Test
    fun launch_displaysInitialControlsAndHidesRecenter() {
        ActivityScenario.launch(MainActivity::class.java).use {
            onView(withId(R.id.btn_theme)).check(matches(isDisplayed()))
            onView(withId(R.id.btn_new)).check(matches(isDisplayed()))
            onView(withId(R.id.btn_next)).check(matches(isDisplayed()))
            onView(withId(R.id.btn_prev)).check(matches(isDisplayed()))
            onView(withId(R.id.btn_reset)).check(matches(isDisplayed()))
            onView(withId(R.id.btn_play_pause)).check(matches(isDisplayed()))
            onView(withId(R.id.btn_speed)).check(matches(isDisplayed()))
            onView(withId(R.id.btn_recenter))
                .check(matches(withEffectiveVisibility(Visibility.GONE)))
        }
    }

    @Test
    fun themeToggle_preservesRecenterButtonVisibilityAfterRecreation() {
        ActivityScenario.launch(MainActivity::class.java).use { scenario ->
            // Orbit the 3D cube so the camera is no longer at its default angle
            onView(withId(R.id.gl_surface_view)).perform(swipeLeft())
            Thread.sleep(300)

            // Recenter button should now be visible
            onView(withId(R.id.btn_recenter)).check(matches(isDisplayed()))

            // Toggle theme (triggers activity recreation)
            onView(withId(R.id.btn_theme)).perform(click())
            scenario.recreate()
            Thread.sleep(300)

            // Recenter button must remain visible after recreation
            onView(withId(R.id.btn_recenter)).check(matches(isDisplayed()))
        }
    }

    @Test
    fun scrambleControls_stepResetAndNewScrambleRespondCleanly() {
        ActivityScenario.launch(MainActivity::class.java).use {
            onView(withId(R.id.btn_next)).perform(click())
            onView(withId(R.id.btn_prev)).perform(click())
            onView(withId(R.id.btn_reset)).perform(click())
            onView(withId(R.id.btn_new)).perform(click())

            onView(withId(R.id.btn_new)).check(matches(isDisplayed()))
        }
    }

    @Test
    fun recenterButton_clickHidesRecenterButton() {
        ActivityScenario.launch(MainActivity::class.java).use {
            onView(withId(R.id.gl_surface_view)).perform(swipeLeft())
            Thread.sleep(300)
            onView(withId(R.id.btn_recenter)).check(matches(isDisplayed()))

            onView(withId(R.id.btn_recenter)).perform(click())
            Thread.sleep(300)
            onView(withId(R.id.btn_recenter))
                .check(matches(withEffectiveVisibility(Visibility.GONE)))
        }
    }

    @Test
    fun speedButton_togglesSpeedDrawerVisibility() {
        ActivityScenario.launch(MainActivity::class.java).use {
            onView(withId(R.id.speed_drawer))
                .check(matches(withEffectiveVisibility(Visibility.GONE)))

            onView(withId(R.id.btn_speed)).perform(click())
            Thread.sleep(300)
            onView(withId(R.id.speed_drawer)).check(matches(isDisplayed()))

            onView(withId(R.id.btn_speed)).perform(click())
            Thread.sleep(300)
            onView(withId(R.id.speed_drawer))
                .check(matches(withEffectiveVisibility(Visibility.GONE)))
        }
    }

    @Test
    fun playPauseButton_togglesWithoutCrashing() {
        ActivityScenario.launch(MainActivity::class.java).use {
            onView(withId(R.id.btn_play_pause)).perform(click())
            Thread.sleep(200)
            onView(withId(R.id.btn_play_pause)).perform(click())
            onView(withId(R.id.btn_play_pause)).check(matches(isDisplayed()))
        }
    }
}
