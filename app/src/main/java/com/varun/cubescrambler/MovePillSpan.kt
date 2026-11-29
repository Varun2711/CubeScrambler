package com.varun.cubescrambler

import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Typeface
import android.text.style.ReplacementSpan
import kotlin.math.roundToInt

/**
 * Custom [ReplacementSpan] that highlights the currently active scramble move inside a
 * `TextView` with a bold rounded-rectangle accent pill.
 */
class MovePillSpan(
    private val bgColor: Int,
    private val textColor: Int,
    private val cornerRadiusPx: Float,
    private val horizontalPaddingPx: Float,
    private val verticalPaddingPx: Float
) : ReplacementSpan() {

    // Reused across draw passes to avoid per-frame RectF allocations
    private val rect = RectF()

    /**
     * Measures the bold move token width plus horizontal pill padding so line wrapping
     * reserves space for the full pill.
     */
    override fun getSize(
        paint: Paint,
        text: CharSequence,
        start: Int,
        end: Int,
        fm: Paint.FontMetricsInt?
    ): Int {
        val prevTypeface = paint.typeface
        paint.typeface = Typeface.create(prevTypeface, Typeface.BOLD)
        val textWidth = paint.measureText(text, start, end)
        paint.typeface = prevTypeface
        return (textWidth + horizontalPaddingPx * 2f).roundToInt()
    }

    /**
     * Draws the rounded accent background using font ascent/descent metrics around baseline [y],
     * renders the bold move text inside, and restores all mutated [Paint] attributes.
     */
    override fun draw(
        canvas: Canvas,
        text: CharSequence,
        start: Int,
        end: Int,
        x: Float,
        top: Int,
        y: Int,
        bottom: Int,
        paint: Paint
    ) {
        val prevColor = paint.color
        val prevTypeface = paint.typeface
        val prevAntiAlias = paint.isAntiAlias
        paint.isAntiAlias = true
        paint.typeface = Typeface.create(prevTypeface, Typeface.BOLD)

        val textWidth = paint.measureText(text, start, end)
        val fm = paint.fontMetrics
        val pillTop = y + fm.ascent - verticalPaddingPx
        val pillBottom = y + fm.descent + verticalPaddingPx

        rect.set(x, pillTop, x + textWidth + horizontalPaddingPx * 2f, pillBottom)
        paint.color = bgColor
        canvas.drawRoundRect(rect, cornerRadiusPx, cornerRadiusPx, paint)

        paint.color = textColor
        canvas.drawText(text, start, end, x + horizontalPaddingPx, y.toFloat(), paint)

        // Restore Paint state so subsequent spans in the same TextView are unaffected
        paint.color = prevColor
        paint.typeface = prevTypeface
        paint.isAntiAlias = prevAntiAlias
    }
}
