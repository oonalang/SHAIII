#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_binary=$(mktemp "${TMPDIR:-/tmp}/shai-frame-rate.XXXXXX")
trap 'rm -f "$test_binary"' EXIT HUP INT TERM
compile() {
    "${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
        "$@" "$project_dir/tests/license_gate_stub.cpp" -lpthread -o "$test_binary"
}
run() { ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$test_binary"; }
compile -D__ANDROID__ "$project_dir/tests/frame_rate_test.cpp"
run
compile "$project_dir/tests/migration_access_test.cpp"
run
"$project_dir/tests/run-android-compatibility-tests.sh"
