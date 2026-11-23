package com.varun.cubescrambler

import androidx.appcompat.app.AppCompatActivity
import androidx.core.text.HtmlCompat
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import android.os.Bundle
import android.opengl.GLSurfaceView
import android.view.MotionEvent
import android.view.ViewGroup
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10
import com.varun.cubescrambler.databinding.ActivityMainBinding

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private var prevX: Float = 0f
    private var prevY: Float = 0f

    private var movesList: List<String> = emptyList()

    private fun updateScrambleDisplay(currentStep: Int) {
        if (movesList.isEmpty()) return

        val html = movesList.mapIndexed { index, move ->
            when {
                index < currentStep -> "<font color='#777777'>$move</font>"
                index == currentStep -> "<b><font color='#FFD70A'>[$move]</font></b>"

                else -> "<font color='#FFFFFF'>$move</font>"
            }
        }.joinToString(" ")

        binding.scrambleText.text = HtmlCompat.fromHtml(html, HtmlCompat.FROM_HTML_MODE_LEGACY)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        val density = resources.displayMetrics.density
        val baseTopMarginPx = (16 * density).toInt()
        val baseBottomMarginPx = (16 * density).toInt()

        ViewCompat.setOnApplyWindowInsetsListener(binding.root) { _, windowInsets ->
            val insets = windowInsets.getInsets(
                WindowInsetsCompat.Type.systemBars() or WindowInsetsCompat.Type.displayCutout()
            )

            (binding.scrambleText.layoutParams as? ViewGroup.MarginLayoutParams)?.let { lp ->
                lp.topMargin = insets.top + baseTopMarginPx
                binding.scrambleText.layoutParams = lp
            }

            (binding.controlsBar.layoutParams as? ViewGroup.MarginLayoutParams)?.let { lp ->
                lp.bottomMargin = insets.bottom + baseBottomMarginPx
                binding.controlsBar.layoutParams = lp
            }

            windowInsets
        }

        binding.glSurfaceView.setEGLContextClientVersion(3)
        binding.glSurfaceView.setRenderer(object : GLSurfaceView.Renderer {
            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                nativeInit()
            }

            override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
                nativeResize(width, height)
            }

            override fun onDrawFrame(gl: GL10?) {
                nativeRender()
            }
        })

        binding.glSurfaceView.setOnTouchListener { _, event ->
            if(event.action == MotionEvent.ACTION_MOVE) {
                val dx = event.x - prevX
                val dy = event.y - prevY

                binding.glSurfaceView.queueEvent { nativeOnTouchDrag(dx, dy) }
            }

            prevX = event.x
            prevY = event.y

            true
        }

        binding.btnNew.setOnClickListener {
            binding.glSurfaceView.queueEvent {
                val scramble = nativeNewScramble()
                runOnUiThread {
                    movesList = scramble.split(" ").filter { it.isNotEmpty() }
                    updateScrambleDisplay(0)
                }
            }
        }

        binding.btnNext.setOnClickListener {
            binding.glSurfaceView.queueEvent {
                val step = nativeNextStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
        }

        binding.btnPrev.setOnClickListener {
            binding.glSurfaceView.queueEvent {
                val step = nativePrevStep()
                runOnUiThread {
                    updateScrambleDisplay(step)
                }
            }
        }

        binding.btnReset.setOnClickListener {
            binding.glSurfaceView.queueEvent {
                nativeReset()
                runOnUiThread {
                    updateScrambleDisplay(0)
                }
            }
        }
    }

    override fun onResume() {
        super.onResume()
        binding.glSurfaceView.onResume()
    }

    override fun onPause() {
        super.onPause()
        binding.glSurfaceView.onPause()
    }

    /**
     * A native method that is implemented by the 'cubescrambler' native library,
     * which is packaged with this application.
     */
    external fun nativeInit()
    external fun nativeResize(width: Int, height: Int)
    external fun nativeRender()
    external fun nativeOnTouchDrag(dx: Float, dy: Float)
    external fun nativeNewScramble(): String
    external fun nativeReset()
    external fun nativeNextStep(): Int
    external fun nativePrevStep(): Int

    companion object {
        // Used to load the 'cubescrambler' library on application startup.
        init {
            System.loadLibrary("cubescrambler")
        }
    }
}