#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/shai-cp-display.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/currency_display_test.cpp" "$project_dir/src/main/jni/System/Hooks/CurrencyDisplay.cpp" \
    "$project_dir/tests/license_gate_stub.cpp" -lpthread -o "$binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$binary"
