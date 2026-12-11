#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/shaiii-features.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
compile() {
    "${CXX:-c++}" -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer "$@" -lpthread -o "$binary"
}
run() { ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$binary" "$@"; }
compile "$project_dir/tests/migration_access_test.cpp" "$project_dir/tests/license_gate_stub.cpp"
run
compile "$project_dir/tests/pickup_core_test.cpp"
run
compile "$project_dir/tests/blueprint_filter_test.cpp"
run
compile "$project_dir/tests/blueprint_catalog_test.cpp" "$project_dir/tests/license_gate_stub.cpp"
run
printf '%s\n' 'Migrated blueprint catalog/equipment adapter passed'
compile "$project_dir/tests/kill_decorations_test.cpp" "$project_dir/tests/license_gate_stub.cpp"
run
printf '%s\n' 'Kill cosmetic config loading and inventory restoration passed'
compile "$project_dir/tests/recovery_timing_test.cpp" \
    "$project_dir/src/main/jni/System/Hooks/RecoveryTiming.cpp" "$project_dir/tests/license_gate_stub.cpp"
run
printf '%s\n' 'Recovery duration hooks and local-player ownership passed'
