#!/bin/sh
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
native_dir="$project_dir/src/main/jni"
python3 "$project_dir/tests/pixel_source_pages_test.py"
output_dir=${1:-"${TMPDIR:-/tmp}/shai-pixel-preview"}
jni_include=${JNI_INCLUDE_DIR:-"${JAVA_HOME:-/usr/lib/jvm/default-java}/include"}
egl_include=${EGL_INCLUDE_DIR:-/usr/include}
binary=$(mktemp "${TMPDIR:-/tmp}/shai-pixel.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM

"${CXX:-c++}" -std=c++17 -O1 -DIMGUI_DEFINE_MATH_OPERATORS -DIMGUI_IMPL_OPENGL_ES3 \
    -DIMGUI_ENABLE_TEST_ENGINE -I"$jni_include" -I"$jni_include/linux" -I"$egl_include" \
    -I"$native_dir" -I"$native_dir/ImGui" -I"$native_dir/Preview" \
    "$project_dir/tests/pixel_ui_capture.cpp" "$native_dir/Preview/PixelUI.cpp" \
    "$native_dir/Preview/PreviewNative.cpp" "$native_dir/Preview/PixelMascot.S" \
    "$native_dir/ImGui/imgui.cpp" "$native_dir/ImGui/imgui_draw.cpp" \
    "$native_dir/ImGui/imgui_tables.cpp" "$native_dir/ImGui/imgui_widgets.cpp" \
    "$native_dir/ImGui/imgui_impl_opengl3.cpp" "$native_dir/ImGui/stb_image.cpp" \
    -Wl,-l:libEGL.so.1,-l:libGL.so.1 -o "$binary"

EGL_PLATFORM=${EGL_PLATFORM:-surfaceless} "$binary" "$output_dir"
python3 - "$output_dir" <<'PY'
from pathlib import Path
from PIL import Image
import sys

for path in Path(sys.argv[1]).glob('pixel-*.ppm'):
    with Image.open(path) as capture:
        capture.save(path.with_suffix('.png'))
    path.unlink()
PY
