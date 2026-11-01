package com.varun.cubescrambler

import androidx.appcompat.app.AppCompatActivity
import android.os.Bundle
import android.opengl.GLSurfaceView
import android.view.MotionEvent
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10
import com.varun.cubescrambler.databinding.ActivityMainBinding

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private var prevX: Float = 0f
    private var prevY: Float = 0f

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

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

    companion object {
        // Used to load the 'cubescrambler' library on application startup.
        init {
            System.loadLibrary("cubescrambler")
        }
    }
}