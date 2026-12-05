#!/bin/sh
# Touch settings screen: the core (layout, gestures, drawing of the real texts on 7 screen sizes) and the engine glue (every row
# reads and writes its own cvar), both on the host. Optional: TM_DUMP_DIR=<dir> also writes the drawn states for
# tests/render_touch_menu.py.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host-tests
cc -std=c99 -Wall -Wextra -Werror -Iandroid/native tests/test_touch_menu.c android/native/touch_menu.c android/native/touch_menu_content.c -o build/host-tests/test_touch_menu -lm
build/host-tests/test_touch_menu
# the glue test uses the real menu_touch_settings.c with its two engine includes pointed at the stand-in header
sed -e 's#"../nzportable_def.h"#"stub_engine.h"#' -e 's#"menu_defs.h"#"stub_engine.h"#' third_party/vril/source/menu/menu_touch_settings.c > build/host-tests/glue_under_test.c
cc -std=gnu99 -Wall -Wextra -Wno-unused-parameter -DPLATFORM_ANDROID -DRENDERER_SUPPORTS_DITHERING -Itests/stubs -Ibuild/host-tests -Iandroid/native \
   tests/touch_settings_glue_test.c android/native/touch_menu.c android/native/touch_menu_content.c -o build/host-tests/touch_settings_glue_test -lm
build/host-tests/touch_settings_glue_test
# the touch screens (main, pause, maps, lobby, LAN, bios, credits, key bindings): the real menu_touch_screens.c on the host
sed -e 's#"../nzportable_def.h"#"stub_screens.h"#' -e 's#"menu_defs.h"#"stub_screens.h"#' third_party/vril/source/menu/menu_touch_screens.c > build/host-tests/screens_under_test.c
cc -std=gnu99 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -DPLATFORM_ANDROID -Itests/stubs -Ibuild/host-tests -Iandroid/native \
   tests/touch_screens_test.c android/native/touch_menu.c android/native/touch_menu_content.c -o build/host-tests/touch_screens_test -lm
build/host-tests/touch_screens_test
# the map screens once did not work because android_port.c still gave their touches to the old swipe code before the touch screens
# saw them: every state the touch screens handle must go through Menu_TouchScreens_Finger, so none may be special-cased there
if grep -nE 'm_(stockmaps|custommaps|lobby|lan|lancreate|lanfind|lanhost|bios|credits|bindings|gamesettings)\b' android/native/android_port.c; then
    echo "FAIL: android_port.c special-cases a menu state that the touch screens handle (see above)"; exit 1
fi
echo "routing: android_port.c leaves every touch screen state to Menu_TouchScreens_Finger"
