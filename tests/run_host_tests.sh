#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/host-tests
python3 tests/test_compare_perf.py
cc -std=c99 -Wall -Wextra -Werror tests/test_lan_network.c -o build/host-tests/test_lan_network
cc -std=c99 -Wall -Wextra -Werror -Iandroid/native tests/test_prerotate.c -o build/host-tests/test_prerotate -lm
build/host-tests/test_prerotate
cc -std=c99 -Wall -Wextra -Werror tests/test_touch_gameplay.c -o build/host-tests/test_touch_gameplay -lm
build/host-tests/test_touch_gameplay
build/host-tests/test_lan_network
cc -std=c99 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -Iandroid/native tests/test_net_mobile.c -o build/host-tests/test_net_mobile
build/host-tests/test_net_mobile
cc -std=gnu11 -Wall -Wextra -Werror -pthread -Iandroid/native tests/test_threads.c -o build/host-tests/test_threads
build/host-tests/test_threads
sh tests/run_touch_menu_tests.sh
cc -std=c99 -Wall -Wextra -Werror -Iandroid/native tests/test_motion_blur.c -o build/host-tests/test_motion_blur -lm
build/host-tests/test_motion_blur
cc -std=c99 -Wall -Wextra -Werror -Iandroid/native tests/test_camera_motion.c -o build/host-tests/test_camera_motion -lm
build/host-tests/test_camera_motion
cc -std=gnu99 -Iandroid/native tests/gles_test.c android/native/gles_compat.c -o build/host-tests/gles_test -lEGL -lGLESv2 -lm
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 build/host-tests/gles_test
cc -std=gnu99 -Wall -Iandroid/native tests/gles_motion_blur_test.c android/native/gles_compat.c -o build/host-tests/gles_motion_blur_test -lEGL -lGLESv2 -lm
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 build/host-tests/gles_motion_blur_test
cc -std=c99 -Wall -Wextra -Werror -Iandroid/native tests/lan_endpoint_test.c android/native/lan_endpoint.c -o build/host-tests/lan_endpoint_test
build/host-tests/lan_endpoint_test
python3 -m unittest discover -s tests -p 'test_lan_udp_transport.py' -v
cc -std=c99 -Wall -Wextra -Werror tests/test_native_resolution.c -lm -o build/host-tests/test_native_resolution
build/host-tests/test_native_resolution
javac -encoding UTF-8 -d build/host-tests android/app/src/main/java/org/nzportable/android/DataInstaller.java android/app/src/main/java/org/nzportable/android/MapInstaller.java tests/DataInstallerTest.java tests/MapInstallerTest.java
java -cp build/host-tests DataInstallerTest "$@"
java -cp build/host-tests MapInstallerTest
javac -d build/host-tests android/app/src/main/java/org/nzportable/android/DynamicStick.java android/app/src/main/java/org/nzportable/android/DynamicStickConfig.java android/app/src/main/java/org/nzportable/android/DynamicStickEditor.java tests/DynamicStickTest.java
java -cp build/host-tests org.nzportable.android.DynamicStickTest
javac -d build/host-tests android/app/src/main/java/org/nzportable/android/StickEditPlacement.java tests/StickEditPlacementTest.java
java -cp build/host-tests org.nzportable.android.StickEditPlacementTest
# interface language: the real i18n.c (its engine include pointed at a stand-in), the shipped ru/uk tables and glyph coverage
sed -e 's#"nzportable_def.h"#"i18n_stub.h"#' third_party/vril/source/i18n.c > build/host-tests/i18n_under_test.c
cc -std=gnu99 -Wall -Wextra -Werror -Wno-missing-field-initializers -Itests/stubs/i18n -Ithird_party/vril/source tests/test_i18n.c build/host-tests/i18n_under_test.c -o build/host-tests/test_i18n
build/host-tests/test_i18n
