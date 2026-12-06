#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_binary=$(mktemp "${TMPDIR:-/tmp}/shai-android-compat.XXXXXX")
trap 'rm -f "$test_binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -D__ANDROID__ -O1 -g -Wall -Wextra -Werror \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -I"${JNI_INCLUDE_DIR:-/usr/include}" -I"${JNI_INCLUDE_DIR:-/usr/include}/linux" \
    -I"$project_dir/tests/stubs" "$project_dir/tests/android_compatibility_test.cpp" \
    "$project_dir/tests/license_gate_stub.cpp" -lpthread -o "$test_binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$test_binary"
