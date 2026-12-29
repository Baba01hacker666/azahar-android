// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

package org.citra.citra_emu.overlay

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.util.AttributeSet
import android.view.View

/**
 * Lightweight frametime graph for the performance overlay.
 * Draws recent frame times (ms) as a filled line graph, with a 60 FPS budget guide line.
 */
class PerfOverlayGraphView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {
    private val density = resources.displayMetrics.density
    private val linePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        strokeWidth = 1.5f * density
        style = Paint.Style.STROKE
        strokeJoin = Paint.Join.ROUND
        strokeCap = Paint.Cap.ROUND
    }
    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(70, 255, 255, 255)
        style = Paint.Style.FILL
    }
    private val guidePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(90, 255, 255, 255)
        strokeWidth = 1f * density
        style = Paint.Style.STROKE
    }

    private var samples: DoubleArray = DoubleArray(0)

    fun setFrameTimes(times: DoubleArray) {
        samples = times
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val width = width.toFloat()
        val height = height.toFloat()
        if (width <= 0f || height <= 0f || samples.isEmpty()) {
            return
        }

        var maxMs = 16.6667
        for (sample in samples) {
            if (sample > maxMs) {
                maxMs = sample
            }
        }
        val scaleMax = (maxMs * 1.1).toFloat()
        val budgetY = height - (16.6667f / scaleMax) * height
        if (budgetY > 0f && budgetY < height) {
            canvas.drawLine(0f, budgetY, width, budgetY, guidePaint)
        }

        val path = Path()
        val fillPath = Path()
        val count = samples.size
        val stepX = if (count > 1) width / (count - 1) else 0f
        for (i in 0 until count) {
            val x = i * stepX
            val y = height - (samples[i].toFloat() / scaleMax) * height
            if (i == 0) {
                path.moveTo(x, y)
                fillPath.moveTo(x, height)
                fillPath.lineTo(x, y)
            } else {
                path.lineTo(x, y)
                fillPath.lineTo(x, y)
            }
        }
        fillPath.lineTo(width, height)
        fillPath.close()
        canvas.drawPath(fillPath, fillPaint)
        canvas.drawPath(path, linePaint)
    }
}
