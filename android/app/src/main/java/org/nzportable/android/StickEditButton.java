// SPDX-License-Identifier: GPL-2.0-or-later
package org.nzportable.android;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.View;
import android.widget.FrameLayout;
import java.lang.reflect.Field;

/**
 * The STICK ZONE button: while the player edits the touch layout (the gear button of RetroTouch) and the floating stick is on,
 * it sits next to the editor's toolbar and opens the zone / size editor of the stick, so that everything about the touch controls
 * is edited in one place. The RetroTouch view is final and has no room for another tool, hence a small view above it.
 *
 * It lies in a FrameLayout at the top left (gravity and left margin are the owner's); only its top margin is managed here,
 * to keep clear of the editor's toolbar, which the player can drag (see StickEditPlacement). The toolbar's position is a private
 * field of the pinned RetroTouch classes, read by reflection; if that fails the toolbar is assumed to be at the bottom, where
 * it starts, and the button stays at the top.
 */
final class StickEditButton extends View {
    private static final String LABEL = "STICK ZONE";

    private final View editorView;          // the RetroTouch view: the toolbar position and the screen height are its
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint line = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF rect = new RectF();
    private final float density;
    private Field toolbarCenterY;
    private boolean fieldLookedUp;
    private boolean following;

    private final Runnable follow = new Runnable() {
        @Override public void run() {
            following = false;
            if (getVisibility() != VISIBLE) return;
            place();
            startFollowing();
        }
    };

    StickEditButton(Context context, View editorView, OnClickListener onClick) {
        super(context);
        this.editorView = editorView;
        density = context.getResources().getDisplayMetrics().density;
        fill.setStyle(Paint.Style.FILL);
        line.setStyle(Paint.Style.STROKE);
        line.setStrokeWidth(Math.max(2f, 2f * density));
        text.setTextAlign(Paint.Align.CENTER);
        text.setColor(0xFFFFFFFF);
        text.setFakeBoldText(true);
        text.setTextSize(14f * density);
        setClickable(true);
        setOnClickListener(onClick);
        setContentDescription("Edit the stick zone and size");
    }

    @Override protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        setMeasuredDimension(Math.round(text.measureText(LABEL) + 32f * density), Math.round(40f * density));
    }

    @Override public void setPressed(boolean pressed) {
        super.setPressed(pressed);
        invalidate();
    }

    @Override protected void onDraw(Canvas canvas) {
        rect.set(line.getStrokeWidth(), line.getStrokeWidth(), getWidth() - line.getStrokeWidth(), getHeight() - line.getStrokeWidth());
        fill.setColor(isPressed() ? 0xCC5A8CFF : 0xAA202838);
        canvas.drawRoundRect(rect, 12f * density, 12f * density, fill);
        line.setColor(0xFFFFFFFF);
        canvas.drawRoundRect(rect, 12f * density, 12f * density, line);
        canvas.drawText(LABEL, getWidth() * 0.5f, getHeight() * 0.5f + text.getTextSize() * 0.35f, text);
    }

    @Override protected void onVisibilityChanged(View changed, int visibility) {
        super.onVisibilityChanged(changed, visibility);
        if (changed == this && visibility == VISIBLE) {
            place();
            startFollowing();
        }
    }

    @Override protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        if (getVisibility() == VISIBLE) startFollowing();
    }

    @Override protected void onDetachedFromWindow() {
        removeCallbacks(follow);
        following = false;
        super.onDetachedFromWindow();
    }

    /** One check per frame while the button is shown (the editor is open); the toolbar can be dragged at any time. */
    private void startFollowing() {
        if (following || !isAttachedToWindow()) return;
        following = true;
        postOnAnimation(follow);
    }

    private float toolbarCenter() {
        if (!fieldLookedUp) {
            fieldLookedUp = true;
            try {
                final Field field = editorView.getClass().getDeclaredField("toolbarCenterY");
                field.setAccessible(true);
                toolbarCenterY = field;
            } catch (Throwable ignored) {
                toolbarCenterY = null;
            }
        }
        if (toolbarCenterY == null) return Float.NaN;
        try {
            return toolbarCenterY.getFloat(editorView);
        } catch (Throwable ignored) {
            toolbarCenterY = null;
            return Float.NaN;
        }
    }

    /** Puts the button above, below or clear of the toolbar; changes the layout only when the place actually changes. */
    private void place() {
        if (!(getLayoutParams() instanceof FrameLayout.LayoutParams)) return;
        final FrameLayout.LayoutParams params = (FrameLayout.LayoutParams) getLayoutParams();
        final float margin = 12f * density;
        final int height = getMeasuredHeight() > 0 ? getMeasuredHeight() : Math.round(40f * density);
        final int top = Math.round(StickEditPlacement.buttonTop(editorView.getHeight(), density, toolbarCenter(), height, margin));
        if (params.topMargin != top) {
            params.topMargin = top;
            setLayoutParams(params);
        }
    }
}
