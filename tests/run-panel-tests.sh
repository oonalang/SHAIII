#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output=$(mktemp -d "${TMPDIR:-/tmp}/shai-panel-tests.XXXXXX")
trap 'rm -rf "$output"' EXIT HUP INT TERM
compile() {
    "${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer "$@" -lcrypto -lpthread -o "$output/test"
}
run() { ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$output/test" "$@"; }
compile -Wl,--wrap=curl_global_init "$project_dir/tests/curl_runtime_test.cpp" "$project_dir/tests/curl_runtime_worker.cpp"
run
run --fail
compile "$project_dir/tests/license_session_test.cpp"
run
compile "$project_dir/tests/license_runtime_test.cpp" "$project_dir/src/main/jni/Security/LicenseRuntime.cpp"
run
compile "$project_dir/tests/panel_transport_test.cpp" "$project_dir/src/main/jni/Security/PanelTransport.cpp" -lcurl -lssl
run "$@"
compile -D__ANDROID__ -DSHAI_PANEL_HOST_FIXTURE "$project_dir/tests/panel_transport_test.cpp" "$project_dir/src/main/jni/Security/PanelTransport.cpp" -lcurl -lssl
run "$@"
"${CXX:-c++}" -std=c++17 -O1 "$project_dir/tests/lease_verify_cli.cpp" -lcrypto -o "$output/verify"
python3 "$project_dir/tests/license_server_test.py" --php "${PHP:-php}" --verifier "$output/verify"
