#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_binary=$(mktemp "${TMPDIR:-/tmp}/shai-runtime.XXXXXX")
trap 'rm -f "$test_binary"' EXIT HUP INT TERM
compile() {
    "${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
        "$@" -lpthread -o "$test_binary"
}
run() { ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$test_binary"; }
compile "$project_dir/tests/overlay_schedule_test.cpp"
run
compile "$project_dir/tests/launcher_tracking_test.cpp" \
    "$project_dir/src/main/jni/System/Hooks/LauncherTracking.cpp" "$project_dir/tests/license_gate_stub.cpp"
run
compile -ffunction-sections -fdata-sections -Wl,--gc-sections \
    "$project_dir/tests/launcher_vehicle_queries_test.cpp" "$project_dir/src/main/jni/Trigger/NativeQueries.cpp"
run
printf '%s\n' 'Auto Track MP/BR ownership, players/both/vehicles, FOV and native callbacks passed'
