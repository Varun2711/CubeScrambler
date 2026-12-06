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
import android.view.ViewGroup
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import com.varun.cubescrambler.databinding.ActivityMainBinding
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
    private var prevX: Float = 0f
    private var prevY: Float = 0f

    private var movesList: List<String> = emptyList()
    private var currentIsDark: Boolean = true
    private var progressAnimator: ObjectAnimator? = null

    private var isRecenterVisible: Boolean = false

    private val isAutoPlaying = AtomicBoolean(false)
    private var currentStep: Int = 0
    private var shouldResumePlay: Boolean = false

    private var currentSpeed: Float = 1.0f

    private fun formatSpeed(multiplier: Float): String {
        return if ((multiplier*10) % 1f == 0f) {
            String.format("%.1fx", multiplier)
        } else {
            String.format("%.2fx", multiplier)
        }
    }

    /** Queues work onto the GL thread and immediately requests a dirty-mode frame redraw. */
    private fun queueGlEvent(block: () -> Unit) {
        binding.glSurfaceView.queueEvent(block)
        binding.glSurfaceView.requestRender()
    }

    // ========================================================================
    // Auto-Play Controls
    // ========================================================================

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
        queueGlEvent { nativeClearAutoPlayDelay() }
    }

    /** Halts sequential playback and restores the Play icon/label. */
    private fun stopAutoPlay() {
        if (!isAutoPlaying.compareAndSet(true, false)) return
        binding.iconPlayPause.setImageResource(R.drawable.ic_play)
        binding.labelPlayPause.setText(R.string.btn_play)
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

        val prefs = getSharedPreferences("cube_scrambler_prefs", Context.MODE_PRIVATE)
        val rawSpeed = prefs.getFloat("anim_speed", 1.0f).coerceIn(0.5f, 2.5f)
        currentSpeed = (Math.round(rawSpeed / 0.25f) * 0.25f).coerceIn(0.5f, 2.5f)
        binding.speedSlider.value = currentSpeed
        binding.labelSpeed.text = formatSpeed(currentSpeed)

        // Configure OpenGL ES 3.0 surface with dirty-mode rendering and preserved EGL context;
        // restore existing native scramble across theme/config changes.
        binding.glSurfaceView.setEGLContextClientVersion(3)
        binding.glSurfaceView.setPreserveEGLContextOnPause(true)
        binding.glSurfaceView.setRenderer(object : GLSurfaceView.Renderer {
            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                nativeInit()
                syncGlTheme(currentIsDark)
                nativeSetAnimSpeed(currentSpeed)
                val existing = nativeGetScramble()
                val scramble = if (existing.isEmpty()) nativeNewScramble() else existing
                val step = if (existing.isEmpty()) 0 else nativeGetCurrentStep()
                runOnUiThread {
                    movesList = scramble.split(" ").filter { it.isNotEmpty() }
                    updateScrambleDisplay(step, animateProgress = false)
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
                // Drive sequential auto-play directly on frame completion to eliminate polling jitter
                if (isAutoPlaying.get() && !nativeIsBusy()) {
                    val step = nativeNextStep()
                    nativeArmAutoPlayDelay()
                    runOnUiThread {
                        updateScrambleDisplay(step)
                        if (step >= movesList.size) {
                            stopAutoPlay()
                        }
                    }
                }
                if (nativeNeedsRender() || isAutoPlaying.get()) {
                    binding.glSurfaceView.requestRender()
                }
            }
        })
        binding.glSurfaceView.renderMode = GLSurfaceView.RENDERMODE_WHEN_DIRTY

        // Orbit cube on finger drag and reveal the floating camera recenter button
        binding.glSurfaceView.setOnTouchListener { _, event ->
            if (event.action == MotionEvent.ACTION_MOVE) {
                val dx = event.x - prevX
                val dy = event.y - prevY

                queueGlEvent { nativeOnTouchDrag(dx, dy) }

                if (!isRecenterVisible && (dx != 0f || dy != 0f)) {
                    isRecenterVisible = true
                    binding.btnRecenter.visibility = View.VISIBLE
                    binding.btnRecenter.animate().cancel()
                    binding.btnRecenter.animate().alpha(1f).setDuration(160L).start()
                }
            }

            prevX = event.x
            prevY = event.y

            true
        }

        // Cycle AUTO -> LIGHT -> DARK; only sync GL/system bars if the resolved dark state changed
        binding.btnTheme.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            val nextMode = ThemeManager.getMode(this).next()
            ThemeManager.setMode(this, nextMode)
            updateThemePill(nextMode)
            val nextIsDark = ThemeManager.applyTheme(this)
            if (nextIsDark != currentIsDark) {
                currentIsDark = nextIsDark
                ThemeManager.configureEdgeToEdge(this, nextIsDark)
                queueGlEvent { syncGlTheme(nextIsDark) }
            }
        }

        // Generate a fresh 20-move scramble and reset cube + UI to step 0
        binding.btnNew.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            queueGlEvent {
                val scramble = nativeNewScramble()
                runOnUiThread {
                    movesList = scramble.split(" ").filter { it.isNotEmpty() }
                    updateScrambleDisplay(0)
                }
            }
            stopAutoPlay()
        }

        // Step one move forward (cancels auto-play if active)
        binding.btnNext.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            queueGlEvent {
                val step = nativeNextStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
            stopAutoPlay()
        }

        // Step one move backward with inverse animation (cancels auto-play if active)
        binding.btnPrev.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            queueGlEvent {
                val step = nativePrevStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
            stopAutoPlay()
        }

        // Reset cube back to solved state while preserving the current scramble sequence
        binding.btnReset.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            queueGlEvent {
                nativeReset()
                runOnUiThread {
                    updateScrambleDisplay(0)
                }
            }
            stopAutoPlay()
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

        binding.speedSlider.addOnChangeListener { _, value, _ ->
            currentSpeed = value
            binding.labelSpeed.text = formatSpeed(value)
            queueGlEvent { nativeSetAnimSpeed(value) }
            prefs.edit().putFloat("anim_speed", value).apply()
        }
    }

    override fun onResume() {
        super.onResume()
        // Re-evaluate time-of-day AUTO theme in case daylight crossed 06:00 or 18:00 while paused
        if (ThemeManager.getMode(this) == ThemeMode.AUTO) {
            val shouldBeDark = ThemeManager.resolveIsDark(ThemeMode.AUTO)
            if (shouldBeDark != currentIsDark) {
                currentIsDark = ThemeManager.applyTheme(this)
                ThemeManager.configureEdgeToEdge(this, currentIsDark)
                queueGlEvent { syncGlTheme(currentIsDark) }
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

        init {
            System.loadLibrary("cubescrambler")
        }
    }
}
