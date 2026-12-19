package com.shohin.drift
import android.app.Activity
import android.os.Bundle
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.Surface
import android.content.res.AssetManager

class MainActivity : Activity(), SurfaceHolder.Callback {
    private lateinit var surfaceView: SurfaceView
    @Volatile private var running = false
    @Volatile private var surfaceWidth = 1
    @Volatile private var surfaceHeight = 1
    private var renderThread: Thread? = null

    external fun nativeCreate(surface: Surface, assets: AssetManager): Long
    external fun nativeResize(handle: Long, width: Int, height: Int)
    external fun nativeFrame(handle: Long)
    external fun nativeDestroy(handle: Long)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        System.loadLibrary("shohin_android")
        surfaceView = SurfaceView(this)
        surfaceView.holder.addCallback(this)
        setContentView(surfaceView)
    }

    override fun surfaceCreated(holder: SurfaceHolder) {
        if (renderThread != null) return
        running = true
        renderThread = Thread {
            val handle = nativeCreate(holder.surface, assets)
            if (handle != 0L) {
                var oldW = 0
                var oldH = 0
                while (running && holder.surface.isValid) {
                    val w = surfaceWidth.coerceAtLeast(1)
                    val h = surfaceHeight.coerceAtLeast(1)
                    if (w != oldW || h != oldH) {
                        nativeResize(handle, w, h)
                        oldW = w; oldH = h
                    }
                    nativeFrame(handle)
                    try { Thread.sleep(16) } catch (_: InterruptedException) { break }
                }
                nativeDestroy(handle)
            }
        }.apply { name = "SHOHIN-Filament-Render"; start() }
    }

    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
        surfaceWidth = width
        surfaceHeight = height
    }

    override fun surfaceDestroyed(holder: SurfaceHolder) {
        running = false
        renderThread?.join(2000)
        renderThread = null
    }

    override fun onDestroy() {
        running = false
        renderThread?.join(2000)
        renderThread = null
        super.onDestroy()
    }
}
