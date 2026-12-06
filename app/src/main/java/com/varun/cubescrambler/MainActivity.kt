package com.varun.cubescrambler

import android.animation.ObjectAnimator
import android.content.Context
import android.graphics.Color
import android.opengl.GLSurfaceView
import android.os.Bundle
import android.text.SpannableStringBuilder
import android.text.Spanned
import android.text.style.ForegroundColorSpan
import android.transition.TransitionManager
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.View
import android.view.ViewConfiguration
import android.view.ViewGroup
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import com.google.android.material.slider.Slider
import com.varun.cubescrambler.databinding.ActivityMainBinding
import java.util.Locale
import java.util.concurrent.atomic.AtomicBoolean
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

/**
 * Single-activity host combining the full-screen OpenGL ES 3.0 cube canvas with the
 * top scramble notation card, floating camera recenter button, and bottom control deck.
 * All native OpenGL/scrambler calls are dispatched to the GLSurfaceView render thread.
 */
class MainActivity : AppCompatActivity() {

    // ========================================================================
    // State & Fields
    // ========================================================================

    private lateinit var binding: ActivityMainBinding
    private var downX: Float = 0f
    private var downY: Float = 0f
    private var prevX: Float = 0f
    private var prevY: Float = 0f
    private var activePointerId: Int = MotionEvent.INVALID_POINTER_ID
    private var hasDragged: Boolean = false

    private var movesList: List<String> = emptyList()
    @Volatile private var totalMoves: Int = 0
    private var currentIsDark: Boolean = true
    private var progressAnimator: ObjectAnimator? = null
    private var pendingSpeedSave: Runnable? = null

    private var isRecenterVisible: Boolean = false

    private val isAutoPlaying = AtomicBoolean(false)
    private var currentStep: Int = 0
    private var shouldResumePlay: Boolean = false

    private var currentSpeed: Float = 1.0f

    private fun formatSpeed(multiplier: Float): String {
        return if ((multiplier * 10f) % 1f == 0f) {
            String.format(Locale.US, "%.1fx", multiplier)
        } else {
            String.format(Locale.US, "%.2fx", multiplier)
        }
    }

    /** Queues work onto the GL thread and immediately requests a dirty-mode frame redraw. */
    private fun queueGlEvent(block: () -> Unit) {
        binding.glSurfaceView.queueEvent(block)
        binding.glSurfaceView.requestRender()
    }

    /** Restores or updates the camera recenter FAB visibility without playing a fade animation. */
    private fun syncRecenterVisibility(visible: Boolean) {
        isRecenterVisible = visible
        binding.btnRecenter.animate().cancel()
        binding.btnRecenter.visibility = if (visible) View.VISIBLE else View.GONE
        binding.btnRecenter.alpha = if (visible) 1f else 0f
    }

    // ========================================================================
    // Auto-Play Controls
    // ========================================================================

    /** Restores the Play icon, label, and accessibility description on the main thread. */
    private fun resetPlayPauseUi() {
        binding.iconPlayPause.setImageResource(R.drawable.ic_play)
        binding.labelPlayPause.setText(R.string.btn_play)
        binding.btnPlayPause.contentDescription = getString(R.string.btn_play)
    }

    /** Starts sequential playback, automatically resetting a finished scramble to step 0 first. */
    private fun startAutoPlay() {
        if (movesList.isEmpty()) return

        if (currentStep >= movesList.size) {
            updateScrambleDisplay(0, animateProgress = false)
            queueGlEvent { nativeReset() }
        }

        isAutoPlaying.set(true)
        binding.iconPlayPause.setImageResource(R.drawable.ic_pause)
        binding.labelPlayPause.setText(R.string.btn_pause)
        binding.btnPlayPause.contentDescription = getString(R.string.btn_pause)
        queueGlEvent { nativeClearAutoPlayDelay() }
    }

    /** Halts sequential playback and restores the Play icon/label. */
    private fun stopAutoPlay() {
        if (!isAutoPlaying.compareAndSet(true, false)) return
        resetPlayPauseUi()
        queueGlEvent { nativeClearAutoPlayDelay() }
    }

    // ========================================================================
    // Theme & Display Helpers
    // ========================================================================

    /** Sends the resolved `canvas_bg` color (normalized 0..1 RGB) and dark flag to GL. Must run on GL thread. */
    private fun syncGlTheme(isDark: Boolean) {
        val bgColor = ContextCompat.getColor(this, R.color.canvas_bg)
        val r = Color.red(bgColor) / 255f
        val g = Color.green(bgColor) / 255f
        val b = Color.blue(bgColor) / 255f
        nativeSetTheme(r, g, b, isDark)
    }

    /** Updates the header theme pill's icon and label to match [mode]. */
    private fun updateThemePill(mode: ThemeMode) {
        val (iconRes, labelRes) = when (mode) {
            ThemeMode.AUTO -> R.drawable.ic_theme_auto to R.string.theme_auto
            ThemeMode.LIGHT -> R.drawable.ic_theme_light to R.string.theme_light
            ThemeMode.DARK -> R.drawable.ic_theme_dark to R.string.theme_dark
        }
        binding.iconTheme.setImageResource(iconRes)
        binding.labelTheme.setText(labelRes)
    }

    /** Enables or disables a tactile deck key while dimming its icon and label. */
    private fun setKeyEnabled(container: View, icon: View, label: View, enabled: Boolean, disabledAlpha: Float) {
        container.isEnabled = enabled
        val contentAlpha = if (enabled) 1.0f else disabledAlpha
        icon.alpha = contentAlpha
        label.alpha = contentAlpha
    }

    /**
     * Rebuilds the spanned scramble notation (completed moves muted, active move highlighted
     * with [MovePillSpan], upcoming moves primary), animates the progress bar, and updates
     * Reset/Prev/Next enabled states for [currentStep].
     */
    private fun updateScrambleDisplay(currentStep: Int, animateProgress: Boolean = true) {
        if (movesList.isEmpty()) return

        val density = resources.displayMetrics.density
        val completedColor = ContextCompat.getColor(this, R.color.text_completed)
        val upcomingColor = ContextCompat.getColor(this, R.color.text_primary)
        val accentBg = ContextCompat.getColor(this, R.color.accent_primary)
        val accentFg = ContextCompat.getColor(this, R.color.on_accent)

        val builder = SpannableStringBuilder()
        movesList.forEachIndexed { index, move ->
            if (index > 0) builder.append(" ")
            val start = builder.length
            builder.append(move)
            val end = builder.length

            val span: Any = when {
                index < currentStep -> ForegroundColorSpan(completedColor)
                index == currentStep -> MovePillSpan(
                    bgColor = accentBg,
                    textColor = accentFg,
                    cornerRadiusPx = 6f * density,
                    horizontalPaddingPx = 6f * density,
                    verticalPaddingPx = 2f * density
                )
                else -> ForegroundColorSpan(upcomingColor)
            }
            builder.setSpan(span, start, end, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE)
        }

        binding.scrambleText.text = builder
        binding.stepCounter.text = getString(R.string.step_counter_format, currentStep, movesList.size)

        val targetProgress = (currentStep * PROGRESS_MAX) / movesList.size
        progressAnimator?.cancel()
        if (animateProgress) {
            progressAnimator = ObjectAnimator.ofInt(binding.scrambleProgress, "progress", targetProgress).apply {
                duration = 180L
                start()
            }
        } else {
            binding.scrambleProgress.progress = targetProgress
        }

        this.currentStep = currentStep

        val canStepBack = currentStep > 0
        val canStepForward = currentStep < movesList.size
        setKeyEnabled(binding.btnReset, binding.iconReset, binding.labelReset, canStepBack, 0.42f)
        setKeyEnabled(binding.btnPrev, binding.iconPrev, binding.labelPrev, canStepBack, 0.42f)
        setKeyEnabled(binding.btnNext, binding.iconNext, binding.labelNext, canStepForward, 0.55f)
    }

    // ========================================================================
    // Activity Lifecycle & UI Wiring
    // ========================================================================

    override fun onCreate(savedInstanceState: Bundle?) {
        // Apply night mode before super.onCreate so inflated resources match the active theme
        currentIsDark = ThemeManager.applyTheme(this)
        shouldResumePlay = savedInstanceState?.getBoolean("auto_playing", false) == true
        super.onCreate(savedInstanceState)

        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)
        ThemeManager.configureEdgeToEdge(this, currentIsDark)

        // Pad floating card and control deck clear of system bars and display cutouts
        val density = resources.displayMetrics.density
        val baseTopMarginPx = (16 * density).toInt()
        val baseBottomMarginPx = (16 * density).toInt()
        val baseSideMarginPx = (16 * density).toInt()

        ViewCompat.setOnApplyWindowInsetsListener(binding.root) { _, windowInsets ->
            val insets = windowInsets.getInsets(
                WindowInsetsCompat.Type.systemBars() or WindowInsetsCompat.Type.displayCutout()
            )

            (binding.scrambleCard.layoutParams as? ViewGroup.MarginLayoutParams)?.let { lp ->
                lp.topMargin = insets.top + baseTopMarginPx
                lp.leftMargin = insets.left + baseSideMarginPx
                lp.rightMargin = insets.right + baseSideMarginPx
                binding.scrambleCard.layoutParams = lp
            }

            (binding.controlsDeck.layoutParams as? ViewGroup.MarginLayoutParams)?.let { lp ->
                lp.bottomMargin = insets.bottom + baseBottomMarginPx
                lp.leftMargin = insets.left + baseSideMarginPx
                lp.rightMargin = insets.right + baseSideMarginPx
                binding.controlsDeck.layoutParams = lp
            }

            windowInsets
        }

        updateThemePill(ThemeManager.getMode(this))

        val prefs = getSharedPreferences(ThemeManager.PREFS_NAME, Context.MODE_PRIVATE)
        val rawSpeed = prefs.getFloat(KEY_ANIM_SPEED, 1.0f).coerceIn(0.5f, 2.5f)
        currentSpeed = (Math.round(rawSpeed / 0.25f) * 0.25f).coerceIn(0.5f, 2.5f)
        binding.speedSlider.value = currentSpeed
        binding.labelSpeed.text = formatSpeed(currentSpeed)

        // Configure OpenGL ES 3.0 surface with dirty-mode rendering and preserved EGL context;
        // restore existing native scramble and camera recenter visibility across config changes.
        binding.glSurfaceView.setEGLContextClientVersion(3)
        binding.glSurfaceView.setPreserveEGLContextOnPause(true)
        binding.glSurfaceView.setRenderer(object : GLSurfaceView.Renderer {
            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                nativeInit()
                syncGlTheme(currentIsDark)
                nativeSetAnimSpeed(currentSpeed)
                val existing = nativeGetScramble()
                val scramble = if (existing.isEmpty()) nativeNewScramble() else existing
                val parsedMoves = scramble.split(" ").filter { it.isNotEmpty() }
                totalMoves = parsedMoves.size
                val step = if (existing.isEmpty()) 0 else nativeGetCurrentStep()
                val showRecenter = !nativeIsCameraDefault()
                runOnUiThread {
                    movesList = parsedMoves
                    updateScrambleDisplay(step, animateProgress = false)
                    syncRecenterVisibility(showRecenter)
                    if (shouldResumePlay) {
                        shouldResumePlay = false
                        startAutoPlay()
                    }
                }
            }

            override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
                nativeResize(width, height)
            }

            override fun onDrawFrame(gl: GL10?) {
                nativeRender()
                // Drive sequential auto-play directly on frame completion; clear auto-play
                // synchronously on the GL thread at the final step to prevent trailing frames.
                if (isAutoPlaying.get() && !nativeIsBusy()) {
                    val step = nativeNextStep()
                    val reachedEnd = totalMoves > 0 && step >= totalMoves
                    if (reachedEnd) {
                        isAutoPlaying.set(false)
                        nativeClearAutoPlayDelay()
                    } else {
                        nativeArmAutoPlayDelay()
                    }
                    runOnUiThread {
                        updateScrambleDisplay(step)
                        if (reachedEnd) {
                            resetPlayPauseUi()
                        }
                    }
                }
                if (nativeNeedsRender() || isAutoPlaying.get()) {
                    binding.glSurfaceView.requestRender()
                }
            }
        })
        binding.glSurfaceView.renderMode = GLSurfaceView.RENDERMODE_WHEN_DIRTY

        // Multi-touch safe orbit drag gated by touchSlop from initial touch-down so taps never
        // trigger camera rotation or reveal the recenter FAB, while slow drags never trigger click.
        val touchSlop = ViewConfiguration.get(this).scaledTouchSlop.toFloat()
        binding.glSurfaceView.setOnTouchListener { view, event ->
            when (event.actionMasked) {
                MotionEvent.ACTION_DOWN -> {
                    activePointerId = event.getPointerId(0)
                    downX = event.x
                    downY = event.y
                    prevX = event.x
                    prevY = event.y
                    hasDragged = false
                }
                MotionEvent.ACTION_MOVE -> {
                    val idx = event.findPointerIndex(activePointerId)
                    if (idx != -1) {
                        val x = event.getX(idx)
                        val y = event.getY(idx)
                        if (!hasDragged) {
                            if (kotlin.math.hypot((x - downX).toDouble(), (y - downY).toDouble()) > touchSlop) {
                                hasDragged = true
                                prevX = x
                                prevY = y
                            }
                        } else {
                            val dx = x - prevX
                            val dy = y - prevY
                            prevX = x
                            prevY = y
                            if (dx != 0f || dy != 0f) {
                                queueGlEvent { nativeOnTouchDrag(dx, dy) }
                                if (!isRecenterVisible) {
                                    isRecenterVisible = true
                                    binding.btnRecenter.visibility = View.VISIBLE
                                    binding.btnRecenter.animate().cancel()
                                    binding.btnRecenter.animate().alpha(1f).setDuration(160L).start()
                                }
                            }
                        }
                    }
                }
                MotionEvent.ACTION_POINTER_UP -> {
                    val pointerIndex = event.actionIndex
                    val pointerId = event.getPointerId(pointerIndex)
                    if (pointerId == activePointerId) {
                        // Hand off tracking cleanly to another remaining finger
                        val newIndex = if (pointerIndex == 0) 1 else 0
                        activePointerId = event.getPointerId(newIndex)
                        prevX = event.getX(newIndex)
                        prevY = event.getY(newIndex)
                        if (!hasDragged) {
                            downX = prevX
                            downY = prevY
                        }
                    }
                }
                MotionEvent.ACTION_UP -> {
                    if (!hasDragged) {
                        view.performClick()
                    }
                    activePointerId = MotionEvent.INVALID_POINTER_ID
                }
                MotionEvent.ACTION_CANCEL -> {
                    activePointerId = MotionEvent.INVALID_POINTER_ID
                }
            }
            true
        }

        // Cycle AUTO -> LIGHT -> DARK; AppCompatDelegate triggers clean recreation if night mode flips
        binding.btnTheme.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            val nextMode = ThemeManager.getMode(this).next()
            ThemeManager.setMode(this, nextMode)
            updateThemePill(nextMode)
            ThemeManager.applyTheme(this)
        }

        // Generate a fresh 20-move scramble and reset cube + UI to step 0
        binding.btnNew.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            stopAutoPlay()
            queueGlEvent {
                val scramble = nativeNewScramble()
                val parsedMoves = scramble.split(" ").filter { it.isNotEmpty() }
                totalMoves = parsedMoves.size
                runOnUiThread {
                    movesList = parsedMoves
                    updateScrambleDisplay(0)
                }
            }
        }

        // Step one move forward (cancels auto-play before queueing so GL thread cannot race)
        binding.btnNext.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            stopAutoPlay()
            queueGlEvent {
                val step = nativeNextStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
        }

        // Step one move backward with inverse animation (cancels auto-play first)
        binding.btnPrev.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            stopAutoPlay()
            queueGlEvent {
                val step = nativePrevStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
        }

        // Reset cube back to solved state while preserving the current scramble sequence
        binding.btnReset.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            stopAutoPlay()
            queueGlEvent {
                nativeReset()
                runOnUiThread {
                    updateScrambleDisplay(0)
                }
            }
        }

        // Smoothly animate camera back to default isometric angle and fade out the FAB
        binding.btnRecenter.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            queueGlEvent { nativeResetCamera() }

            isRecenterVisible = false
            binding.btnRecenter.animate().cancel()
            binding.btnRecenter.animate()
                .alpha(0f)
                .setDuration(140L)
                .withEndAction { binding.btnRecenter.visibility = View.GONE }
                .start()
        }

        // Toggle sequential scramble playback
        binding.btnPlayPause.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            if (isAutoPlaying.get()) {
                stopAutoPlay()
            } else {
                startAutoPlay()
            }
        }

        binding.btnSpeed.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            TransitionManager.beginDelayedTransition(binding.scrambleCard)
            binding.speedDrawer.visibility =
                if (binding.speedDrawer.visibility == View.VISIBLE) View.GONE else View.VISIBLE
        }

        binding.speedSlider.addOnChangeListener { slider, value, fromUser ->
            currentSpeed = value
            binding.labelSpeed.text = formatSpeed(value)
            queueGlEvent { nativeSetAnimSpeed(value) }
            if (fromUser) {
                // Debounce disk writes so keyboard/a11y adjustments persist without spamming I/O
                pendingSpeedSave?.let { slider.removeCallbacks(it) }
                val saveTask = Runnable {
                    prefs.edit().putFloat(KEY_ANIM_SPEED, value).apply()
                }
                pendingSpeedSave = saveTask
                slider.postDelayed(saveTask, 200L)
            }
        }

        // Flush speed preference immediately when touch drag ends
        binding.speedSlider.addOnSliderTouchListener(object : Slider.OnSliderTouchListener {
            override fun onStartTrackingTouch(slider: Slider) = Unit

            override fun onStopTrackingTouch(slider: Slider) {
                pendingSpeedSave?.let { slider.removeCallbacks(it) }
                pendingSpeedSave = null
                prefs.edit().putFloat(KEY_ANIM_SPEED, slider.value).apply()
            }
        })
    }

    override fun onResume() {
        super.onResume()
        // Re-evaluate time-of-day AUTO theme in case daylight crossed 06:00 or 18:00 while paused;
        // if dark mode flips, applyTheme triggers activity recreation which re-syncs GL/insets.
        if (ThemeManager.getMode(this) == ThemeMode.AUTO) {
            val shouldBeDark = ThemeManager.resolveIsDark(ThemeMode.AUTO)
            if (shouldBeDark != currentIsDark) {
                ThemeManager.applyTheme(this)
            }
        }
        binding.glSurfaceView.onResume()
        binding.glSurfaceView.requestRender()
    }

    override fun onPause() {
        super.onPause()
        binding.glSurfaceView.onPause()
        // Keep `isAutoPlaying` intact across configuration changes (e.g., rotation/theme switch)
        // so `onSaveInstanceState` can resume playback, but stop playback when backgrounded.
        if (!isChangingConfigurations) {
            stopAutoPlay()
        }
    }

    override fun onDestroy() {
        pendingSpeedSave?.let { binding.speedSlider.removeCallbacks(it) }
        pendingSpeedSave = null
        progressAnimator?.cancel()
        super.onDestroy()
    }

    override fun onSaveInstanceState(outState: Bundle) {
        super.onSaveInstanceState(outState)
        outState.putBoolean("auto_playing", isAutoPlaying.get())
    }

    // ========================================================================
    // Native JNI Declarations
    // ========================================================================

    /**
     * Native methods implemented by the 'cubescrambler' C++ library.
     */
    external fun nativeInit()
    external fun nativeResize(width: Int, height: Int)
    external fun nativeRender()
    external fun nativeOnTouchDrag(dx: Float, dy: Float)
    external fun nativeNewScramble(): String
    external fun nativeReset()
    external fun nativeNextStep(): Int
    external fun nativePrevStep(): Int
    external fun nativeSetTheme(r: Float, g: Float, b: Float, isDark: Boolean)
    external fun nativeGetScramble(): String
    external fun nativeGetCurrentStep(): Int
    external fun nativeResetCamera()
    external fun nativeSetAnimSpeed(multiplier: Float)
    external fun nativeIsBusy(): Boolean
    external fun nativeNeedsRender(): Boolean
    external fun nativeIsCameraDefault(): Boolean
    external fun nativeArmAutoPlayDelay()
    external fun nativeClearAutoPlayDelay()

    companion object {
        private const val PROGRESS_MAX = 2000
        private const val KEY_ANIM_SPEED = "anim_speed"

        init {
            System.loadLibrary("cubescrambler")
        }
    }
}
