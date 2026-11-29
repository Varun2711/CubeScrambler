package com.varun.cubescrambler

import android.animation.ObjectAnimator
import android.graphics.Color
import android.opengl.GLSurfaceView
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.text.SpannableStringBuilder
import android.text.Spanned
import android.text.style.ForegroundColorSpan
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import com.varun.cubescrambler.databinding.ActivityMainBinding
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private var prevX: Float = 0f
    private var prevY: Float = 0f

    private var movesList: List<String> = emptyList()
    private var currentIsDark: Boolean = true
    private var progressAnimator: ObjectAnimator? = null

    private var isRecenterVisible: Boolean = false

    private var isAutoPlaying: Boolean = false
    private var currentStep: Int = 0
    private var shouldResumePlay: Boolean = false
    private val autoPlayHandler = Handler(Looper.getMainLooper())

    private val autoPlayRunnable = object : Runnable {
        override fun run() {
            if (!isAutoPlaying) return
            binding.glSurfaceView.queueEvent {
                if (!nativeIsBusy()) {
                    val step = nativeNextStep()
                    runOnUiThread {
                        updateScrambleDisplay(step)
                        if (step >= movesList.size) {
                            stopAutoPlay()
                        }
                    }
                }
            }
            autoPlayHandler.postDelayed(this, 80L)
        }
    }

    private fun startAutoPlay() {
       if (movesList.isEmpty()) return

       if (currentStep >= movesList.size) {
           binding.glSurfaceView.queueEvent { nativeReset() }
       }

        isAutoPlaying = true
        binding.iconPlayPause.setImageResource(R.drawable.ic_pause);
        binding.labelPlayPause.setText(R.string.btn_pause)
        autoPlayHandler.removeCallbacks(autoPlayRunnable)
        autoPlayHandler.post(autoPlayRunnable)
    }

    private fun stopAutoPlay() {
        if(!isAutoPlaying) return
        isAutoPlaying = false
        autoPlayHandler.removeCallbacks(autoPlayRunnable)
        binding.iconPlayPause.setImageResource(R.drawable.ic_play);
        binding.labelPlayPause.setText(R.string.btn_play)
    }

    private fun syncGlTheme(isDark: Boolean) {
        val bgColor = ContextCompat.getColor(this, R.color.canvas_bg)
        val r = Color.red(bgColor) / 255f
        val g = Color.green(bgColor) / 255f
        val b = Color.blue(bgColor) / 255f
        nativeSetTheme(r, g, b, isDark)
    }

    private fun updateThemePill(mode: ThemeMode) {
        val (iconRes, labelRes) = when (mode) {
            ThemeMode.AUTO -> R.drawable.ic_theme_auto to R.string.theme_auto
            ThemeMode.LIGHT -> R.drawable.ic_theme_light to R.string.theme_light
            ThemeMode.DARK -> R.drawable.ic_theme_dark to R.string.theme_dark
        }
        binding.iconTheme.setImageResource(iconRes)
        binding.labelTheme.setText(labelRes)
    }

    private fun setKeyEnabled(container: View, icon: View, label: View, enabled: Boolean, disabledAlpha: Float) {
        container.isEnabled = enabled
        val contentAlpha = if (enabled) 1.0f else disabledAlpha
        icon.alpha = contentAlpha
        label.alpha = contentAlpha
    }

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

    override fun onCreate(savedInstanceState: Bundle?) {
        currentIsDark = ThemeManager.applyTheme(this)
        shouldResumePlay = savedInstanceState?.getBoolean("auto_playing", false) == true
        super.onCreate(savedInstanceState)

        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)
        ThemeManager.configureEdgeToEdge(this, currentIsDark)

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

        binding.glSurfaceView.setEGLContextClientVersion(3)
        binding.glSurfaceView.setRenderer(object : GLSurfaceView.Renderer {
            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                nativeInit()
                syncGlTheme(currentIsDark)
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
            }
        })

        binding.glSurfaceView.setOnTouchListener { _, event ->
            if (event.action == MotionEvent.ACTION_MOVE) {
                val dx = event.x - prevX
                val dy = event.y - prevY

                binding.glSurfaceView.queueEvent { nativeOnTouchDrag(dx, dy) }

                if (!isRecenterVisible && (dx != 0f || dy != 0f)) {
                    isRecenterVisible = true;
                    binding.btnRecenter.visibility = View.VISIBLE;
                    binding.btnRecenter.animate().cancel();
                    binding.btnRecenter.animate().alpha(1f).setDuration(160L).start();
                }
            }

            prevX = event.x
            prevY = event.y

            true
        }

        binding.btnTheme.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            val nextMode = ThemeManager.getMode(this).next()
            ThemeManager.setMode(this, nextMode)
            updateThemePill(nextMode)
            val nextIsDark = ThemeManager.applyTheme(this)
            if (nextIsDark != currentIsDark) {
                currentIsDark = nextIsDark
                ThemeManager.configureEdgeToEdge(this, nextIsDark)
                binding.glSurfaceView.queueEvent { syncGlTheme(nextIsDark) }
            }
        }

        binding.btnNew.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            binding.glSurfaceView.queueEvent {
                val scramble = nativeNewScramble()
                runOnUiThread {
                    movesList = scramble.split(" ").filter { it.isNotEmpty() }
                    updateScrambleDisplay(0)
                }
            }
            stopAutoPlay()
        }

        binding.btnNext.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            binding.glSurfaceView.queueEvent {
                val step = nativeNextStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
            stopAutoPlay()
        }

        binding.btnPrev.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            binding.glSurfaceView.queueEvent {
                val step = nativePrevStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
            stopAutoPlay()
        }

        binding.btnReset.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            binding.glSurfaceView.queueEvent {
                nativeReset()
                runOnUiThread {
                    updateScrambleDisplay(0)
                }
            }
            stopAutoPlay()
        }

        binding.btnRecenter.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            binding.glSurfaceView.queueEvent { nativeResetCamera() }

            isRecenterVisible = false
            binding.btnRecenter.animate().cancel()
            binding.btnRecenter.animate()
                .alpha(0f)
                .setDuration(140L)
                .withEndAction { binding.btnRecenter.visibility = View.GONE }
                .start()
        }

        binding.btnPlayPause.setOnClickListener { view ->
            view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP)
            if (isAutoPlaying) {
                stopAutoPlay()
            } else {
                startAutoPlay()
            }
        }
    }

    override fun onResume() {
        super.onResume()
        if (ThemeManager.getMode(this) == ThemeMode.AUTO) {
            val shouldBeDark = ThemeManager.resolveIsDark(ThemeMode.AUTO)
            if (shouldBeDark != currentIsDark) {
                currentIsDark = ThemeManager.applyTheme(this)
                ThemeManager.configureEdgeToEdge(this, currentIsDark)
                binding.glSurfaceView.queueEvent { syncGlTheme(currentIsDark) }
            }
        }
        binding.glSurfaceView.onResume()
    }

    override fun onPause() {
        super.onPause()
        binding.glSurfaceView.onPause()
        if (isChangingConfigurations) {
            autoPlayHandler.removeCallbacks(autoPlayRunnable)
        } else {
            stopAutoPlay()
        }
    }

    override fun onDestroy() {
        progressAnimator?.cancel()
        super.onDestroy()
    }

    override fun onSaveInstanceState(outState: Bundle) {
        super.onSaveInstanceState(outState)
        outState.putBoolean("auto_playing", isAutoPlaying)
    }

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

    companion object {
        private const val PROGRESS_MAX = 2000

        init {
            System.loadLibrary("cubescrambler")
        }
    }
}
