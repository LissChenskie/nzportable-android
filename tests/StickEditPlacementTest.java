// SPDX-License-Identifier: GPL-2.0-or-later
package org.nzportable.android;

/**
 * Where the STICK ZONE button of the layout editor goes: at the top left, and out of the way of the RetroTouch toolbar wherever the
 * player has dragged it. The toolbar formulas are those read from the pinned RetroTouch bytecode, checked here by hand-worked values.
 */
public class StickEditPlacementTest {
    static void check(boolean ok, String what) { if (!ok) throw new AssertionError(what); }
    static boolean near(float a, float b) { return Math.abs(a - b) < 1e-3f; }

    public static void main(String[] args) {
        // A phone in landscape, 1080 px high at density 2.75 (440 dpi): the toolbar is max(76 dp = 209 px, 17% = 183.6 px) = 209 px.
        final float H = 1080f, D = 2.75f, BH = 40f * D, M = 12f * D;
        check(near(StickEditPlacement.toolbarHeight(H, D), 209f), "toolbar height is 76 dp here");
        check(near(StickEditPlacement.toolbarHeight(1600f, 2f), 272f), "on a tall screen the 17% rule wins");
        check(near(StickEditPlacement.toolbarHeight(100f, 3f), 100f), "never more than the screen");

        // Not moved (NaN): at the bottom. Moved: its middle at a fraction of the height, kept on the screen.
        check(near(StickEditPlacement.toolbarTop(H, D, Float.NaN), H - 209f), "starts at the bottom");
        check(near(StickEditPlacement.toolbarTop(H, D, 0.5f), 540f - 104.5f), "centred");
        check(near(StickEditPlacement.toolbarTop(H, D, 0f), 0f) && near(StickEditPlacement.toolbarTop(H, D, -3f), 0f), "kept at the top edge");
        check(near(StickEditPlacement.toolbarTop(H, D, 1f), H - 209f) && near(StickEditPlacement.toolbarTop(H, D, 9f), H - 209f), "kept at the bottom edge");

        // The usual case: the toolbar is at the bottom, so the button stays at the top.
        check(near(StickEditPlacement.buttonTop(H, D, Float.NaN, BH, M), M), "toolbar at the bottom: the button is at the top");
        check(near(StickEditPlacement.buttonTop(H, D, 0.5f, BH, M), M), "toolbar in the middle: the button stays at the top");

        // The toolbar dragged to the top: the button goes just below it, not on it.
        check(near(StickEditPlacement.buttonTop(H, D, 0f, BH, M), 209f + M), "toolbar at the top: the button goes below it");
        // Dragged so that it only just clears the button's margin: still moved, so there is a gap.
        final float tt = BH + 2f * M + 1f;   // toolbar top 1 px beyond the button's bottom margin
        check(near(StickEditPlacement.buttonTop(H, D, (tt + 104.5f) / H, BH, M), M), "toolbar clear of the button by its margin: not moved");
        check(StickEditPlacement.buttonTop(H, D, (tt - 4f + 104.5f) / H, BH, M) > M, "toolbar closer than the margin: moved");

        // Whatever the screen, density and drag: never on the toolbar, always on the screen, and not moved when it does not have to be.
        final float[] heights = {400f, 540f, 720f, 1080f, 1440f, 1600f};
        final float[] densities = {1f, 1.5f, 2f, 2.75f, 3.5f};
        int cases = 0, moved = 0;
        for (float h : heights) {
            for (float d : densities) {
                final float bh = 40f * d, m = 12f * d, th = StickEditPlacement.toolbarHeight(h, d);
                final boolean fits = h >= 2f * (th + 2f * m + bh);   // plenty of room: a spot always exists
                for (int i = -20; i <= 120; i++) {
                    final float centre = i == -20 ? Float.NaN : i / 100f;
                    final float top = StickEditPlacement.buttonTop(h, d, centre, bh, m);
                    final float tbTop = StickEditPlacement.toolbarTop(h, d, centre), tbBottom = tbTop + th;
                    cases++;
                    check(!Float.isNaN(top) && top >= 0f, "never above the screen (h=" + h + " d=" + d + " c=" + centre + ")");
                    final boolean overlapsPreferred = m < tbBottom + m && m + bh + m > tbTop;
                    if (!overlapsPreferred) check(near(top, m), "not moved without need (h=" + h + " d=" + d + " c=" + centre + ")");
                    else moved++;
                    if (fits) {
                        check(top + bh <= h, "inside the screen (h=" + h + " d=" + d + " c=" + centre + ")");
                        check(top + bh <= tbTop || top >= tbBottom, "never on the toolbar (h=" + h + " d=" + d + " c=" + centre + " top=" + top + ")");
                    }
                }
            }
        }
        check(moved > 0, "the sweep does reach the moving case");

        // Degenerate input does not throw or produce NaN.
        check(StickEditPlacement.buttonTop(0f, D, Float.NaN, BH, M) == M, "no screen yet: the margin");
        check(StickEditPlacement.buttonTop(H, D, Float.NaN, 0f, M) == M, "no button yet: the margin");
        check(StickEditPlacement.buttonTop(120f, 3f, 0.5f, 120f, 36f) >= 0f, "a tiny screen: the toolbar covers it, the button stays at the top");

        System.out.println("Stick zone button: toolbar formulas, at the top by default, clear of the toolbar wherever it is dragged (" + cases + " cases, " + moved + " moved) passed");
    }
}
