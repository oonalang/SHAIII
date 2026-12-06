#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/shai-ui-benchmark.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O2 -DNDEBUG -DIMGUI_DEFINE_MATH_OPERATORS -DSTUDIO_STANDALONE_PREVIEW \
    -DIMGUI_IMPL_OPENGL_ES3 -DIMGUI_ENABLE_TEST_ENGINE -ffunction-sections -fdata-sections \
    -I"${JNI_INCLUDE_DIR:-/usr/include}" -I"${JNI_INCLUDE_DIR:-/usr/include}/linux" \
    -I"${EGL_INCLUDE_DIR:-/usr/include}" -I"$project_dir/tests/stubs" \
    -I"$project_dir/src/main/jni" -I"$project_dir/src/main/jni/ImGui" \
    "$project_dir/tests/runtime_ui_benchmark.cpp" "$project_dir/src/main/jni/Preview/FeatureStubs.cpp" \
    "$project_dir/src/main/jni/Trigger/TriggerRuntime.cpp" "$project_dir/src/main/jni/UI/UiAssets.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui.cpp" "$project_dir/src/main/jni/ImGui/imgui_draw.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_widgets.cpp" "$project_dir/src/main/jni/ImGui/imgui_tables.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_impl_opengl3.cpp" "$project_dir/src/main/jni/ImGui/stb_image.cpp" \
    -Wl,--gc-sections,-l:libEGL.so.1,-l:libGL.so.1 -lpthread -o "$binary"
"$binary"
