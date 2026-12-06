# Floating (dynamic) left stick

The movement stick appears under the thumb: put a finger anywhere in the stick zone (by default the **left 30% of the screen**,
below the top 20%) and the stick is centred there; the movement is measured from that point. It is **on by default**; *Options > Controls > DYNAMIC LEFT STICK*
(cvar `touch_dynamic_stick`, archived) switches back to the fixed RetroTouch stick, live.

## Editing the zone and the size

The zone and the size are edited where the rest of the touch controls are edited, not in the settings: tap the **gear** on the touch
controls (the RetroTouch layout editor) and press **STICK ZONE** (top left, only while the stick is DYNAMIC and the layout editor is
open; with the fixed stick the stick is an ordinary control of the layout and is resized there with SMALL / LARGE). It opens a
full-screen editor:

* the zone is the highlighted rectangle at the bottom left. Drag the handle on its **right edge** for the width, the one on its
  **top edge** for the height, or the **corner** handle for both. Limits: width 12-45% of the screen (the camera zone starts at 46%),
  height 30-95% (the top edge of the zone 5-70% down);
* **- / +** change the stick size in steps of 10% (50-160% of the default radius); the preview shows the stick at its real size;
* **RESET** restores 30% x 80% at 100%; **CANCEL** (or the Back key) discards; **DONE** saves.

The choice is stored on the device (`SharedPreferences` `nzp_dynamic_stick`), is separate from the RetroTouch layout, and applies at
once. A zone larger than the default can cover buttons that lie under it (RUN begins at about 31% of the width): the stick view is
above the overlay, so a touch there starts the stick. Move the button with the RetroTouch layout editor or make the zone smaller.

## How it works

RetroTouch (the pinned MIT overlay) has no floating stick and its view is `final`, so the stick is a small layer on top of it:

* `DynamicStickConfig` (pure Java) is the player's zone and size, with limits; one shared instance is used by everything below.
* `DynamicStick` (pure Java, tested on the host) holds the geometry: zone, radius, dead zone, finger ownership.
  It reports exactly what the fixed stick reports, because the native side and the auto-sprint threshold expect it: x to the right,
  y **down** (the engine negates it), length at most 1, dead zone 0.08 per axis, and the same radius (half of 0.33 of the shorter side).
* `DynamicStickView` is the touch surface, above the overlay, and it is **exactly as large as the zone** (bottom left, via
  `onMeasure` and gravity). `DynamicStickHud` is a separate full-screen view that only draws (base ring and knob while the stick is
  held, a faint ring where the fixed stick used to be while it is idle) and never takes a touch.
  The size matters. `ViewGroup.dispatchTouchEvent` skips every child whose bounds do not contain the new finger, but gives a finger
  inside the bounds of a view that is *already* receiving touches to that view straight away, without asking the views below
  (the "Child is already receiving touch within its bounds" branch). The first version of the stick view covered the screen, so
  while the stick was held the camera finger was handed to it and RetroTouch never saw it: no camera while moving. A finger outside
  the zone can no longer reach the stick view at all. The finger that started the stick keeps it until lifted, even if it leaves
  the zone.
* `StickEditButton` is the STICK ZONE button, a small view above the overlay that `RetroTouchBridge` shows only while the RetroTouch editor
  is open (`onEditorStateChanged`) and the stick is floating. RetroTouch is `final` and has no hook for another tool, so the button cannot
  be part of its toolbar. That toolbar spans the screen and can be dragged up and down, so the button keeps clear of it:
  `StickEditPlacement` (pure Java, tested) has the toolbar's height and position formulas, read from the pinned RetroTouch bytecode, and
  puts the button at the top left, or just below the toolbar if the player has dragged the toolbar there. The toolbar's position is a
  private field (`toolbarCenterY`), read by reflection once per frame while the button is shown; if that fails the toolbar is assumed to be
  at the bottom, where it starts. Closing the stick editor returns to the layout editor.
* `DynamicStickEditor` (pure Java, tested) is the logic of the editor screen: handles, size buttons, limits, reset/cancel/done, working
  on a copy so cancelling changes nothing. `DynamicStickEditorView` draws it and forwards the touches; it takes every touch while open.
* `RetroTouchBridge` gives the floating mode its own gameplay layout (no stick control, saved-layout ID
  `nzportable_android_v3_dynamic`); the fixed mode keeps `nzportable_android_v2_large`, so each remembers its own edits. The bridge
  switches touch splitting on for the content layout (two thumbs must reach two different views) and ignores the overlay's own
  "all fingers released" `onMove(0, 0)` while floating, which would otherwise cancel a thumb still holding the stick.
* The layout editor, a paused game and the menus release the stick and disable the layer.

## Limits

* The zone is a rectangle anchored at the bottom left (width and height are editable, the position is not). RUN starts at about 31% of the width, hence 30%. Buttons the player drags into the zone with the
  RetroTouch editor will not take touches there while the floating stick is on (the editor itself is not affected).
* The base does not follow a thumb that is pulled past the ring: the knob stays on the ring.
* Changing the setting resets nothing else, but a layout edited with the fixed stick does not carry over to the floating layout.

## What was verified

* Host test `tests/DynamicStickTest.java` also covers the configuration (limits, NaN from corrupt preferences), that the chosen zone and
  size are really what the stick uses, and the editor (handle dragging without a jump, limits, buttons never overlapping or inside the
  largest zone, a press that slides off a button does nothing, size steps, reset/cancel/done, narrow zones, portrait). Five deliberate
  breakages of the code (zone reaching the camera zone, size ignored, dragging jumping to the finger, a slid-off press firing, the
  stick ignoring the zone setting) each make it fail.
* Host test `tests/StickEditPlacementTest.java`: the toolbar formulas with worked values, the button at the top by default, and over 4000
  combinations of screen height, density and toolbar position: never on the toolbar, always on the screen, not moved when it need not
  be. Six deliberate breakages of `StickEditPlacement` are each caught.
* Host test `tests/DynamicStickTest.java`: zone edges, radius equal to the fixed stick, per-axis dead zone, length limit, the sign
  convention (up the screen is negative y), the sprint threshold being reachable, a second finger cannot take or move the stick, other
  fingers lifting do not end it, cancel, floating to a new place, portrait screens.
* The size of the touch view and `inZone` agree on seven screen sizes (landscape and portrait) down to the pixel, so a finger outside
  the view is never a stick touch; the camera zone and RUN are outside it.
* The `ViewGroup` behaviour described above was read in the AOSP source (`dispatchTouchEvent`), not recalled.
* All Java compiles with `--release 8` against a real `android.jar` (API 30), the pinned RetroTouch classes and the SDL sources, as
  `scripts/build_apk.py` does (the only error is SDL's own use of an API 31 constant, because the jar used here is older than the
  project's API 35). The touched C files were syntax-checked on the host (`android_port.c` with small stand-ins for two NDK headers).

**Not verified: anything on a device.** The STICK ZONE button (how it looks next to the RetroTouch toolbar, that a tap reaches it above the
overlay, that it follows the toolbar when that is dragged, that the reflection on `toolbarCenterY` works). The editor screen (how it looks and how easy the handles are to hit), that the Back key closes it, and that the camera works with the stick held (the logic follows the AOSP
code and the RetroTouch `onTouchEvent` bytecode, which handles split events per pointer, but it has not been run), the visuals, and
the feel. There is no emulator or device here.
