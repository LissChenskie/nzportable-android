# App icon

The launcher icon is the NZ:P logo used by the original NZPortable desktop builds (and the Switch/Vita ports). Source:
`engine/client/nzportable.ico` in the NZ:P Team's FTEQW fork (https://github.com/nzp-team/fteqw), 256x256 frame. The artwork
belongs to the NZ:P Team; it is used here to make this port look like the original.

* `res/mipmap-*/ic_launcher.png` - 48 to 192 px, downscaled from the 256 px source.
* `res/mipmap-anydpi-v26/ic_launcher*.xml` + `res/drawable-nodpi/ic_launcher_foreground.png` - adaptive icon (minSdk is 26,
  so launchers always use it). The logo sits inside the 66 dp safe zone with feathered edges over a near-black background
  (`#050000`), so circle, squircle and square masks all look right.
* `scripts/build_apk.py` compiles `res/` with `aapt2 compile` and links it; Gradle picks `src/main/res` up by itself.
