// SPDX-License-Identifier: GPL-2.0-or-later
package org.nzportable.android;

/**
 * Where the STICK ZONE button goes while the RetroTouch layout editor is open. Pure Java (host-tested).
 *
 * The editor's toolbar (ADD, ACTION, SMALL, ...) spans the whole width of the screen and the player can drag it up and down, so
 * a button at a fixed place would sooner or later lie on top of it. The button sits at the top left, and only if the toolbar is
 * there too does it move next to the toolbar. The formulas are those of the pinned RetroTouchView.toolbarHeight() and
 * toolbarTop() (read from its bytecode); {@code centerY} is its toolbarCenterY: the middle of the toolbar as a fraction of
 * the height, NaN while the player has not moved it (then it lies at the bottom).
 */
final class StickEditPlacement {
    private StickEditPlacement() { }

    /** RetroTouchView.toolbarHeight(): at least 76 dp or 17% of the height, never more than the screen. */
    static float toolbarHeight(float screenHeight, float density) {
        return Math.min(screenHeight, Math.max(76f * density, screenHeight * 0.17f));
    }

    /** RetroTouchView.toolbarTop(): the top edge of the toolbar, kept on the screen. */
    static float toolbarTop(float screenHeight, float density, float centerY) {
        final float height = toolbarHeight(screenHeight, density);
        final float top = Float.isNaN(centerY) ? screenHeight - height : centerY * screenHeight - height * 0.5f;
        return Math.max(0f, Math.min(top, Math.max(0f, screenHeight - height)));
    }

    /**
     * The top edge of the button: {@code margin} from the top of the screen unless that would touch the toolbar (or come within
     * {@code margin} of it), then just below the toolbar, or above it if there is no room below. If neither fits (a tiny screen)
     * the button stays at the top; it is then the only thing that can be done.
     */
    static float buttonTop(float screenHeight, float density, float centerY, float buttonHeight, float margin) {
        if (!(screenHeight > 0f) || !(buttonHeight > 0f)) return margin;
        final float toolbarTop = toolbarTop(screenHeight, density, centerY);
        final float toolbarBottom = toolbarTop + toolbarHeight(screenHeight, density);
        final float preferred = margin;
        final boolean overlaps = preferred < toolbarBottom + margin && preferred + buttonHeight + margin > toolbarTop;
        if (!overlaps) return preferred;
        final float below = toolbarBottom + margin;
        if (below + buttonHeight <= screenHeight) return below;
        final float above = toolbarTop - margin - buttonHeight;
        return above >= 0f ? above : preferred;
    }
}
