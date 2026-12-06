#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_binary=$(mktemp "${TMPDIR:-/tmp}/shai-esp-stability.XXXXXX")
trap 'rm -f "$test_binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-omit-frame-pointer -Wl,--wrap=syscall "$project_dir/tests/esp_stability_test.cpp" \
    "$project_dir/src/main/jni/IL2CppSDKGenerator/IL2Cpp/ManagedString.cpp" -lpthread -o "$test_binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$test_binary"
"${CXX:-c++}" -std=c++17 -O0 -g1 -w -DIMGUI_DEFINE_MATH_OPERATORS -fsanitize=address,undefined \
    -fno-omit-frame-pointer -ffunction-sections -fdata-sections -I"$project_dir/src/main/jni" \
    "$project_dir/tests/esp_render_test.cpp" "$project_dir/tests/license_gate_stub.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui.cpp" "$project_dir/src/main/jni/ImGui/imgui_draw.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_widgets.cpp" "$project_dir/src/main/jni/ImGui/imgui_tables.cpp" \
    -Wl,--gc-sections -lpthread -o "$test_binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$test_binary"
"${CXX:-c++}" -std=c++17 -O0 -g1 -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/overlay_runtime_test.cpp" "$project_dir/src/main/jni/ImGui/imgui.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_draw.cpp" "$project_dir/src/main/jni/ImGui/imgui_widgets.cpp" \
    "$project_dir/src/main/jni/ImGui/imgui_tables.cpp" -lpthread -o "$test_binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$test_binary"
