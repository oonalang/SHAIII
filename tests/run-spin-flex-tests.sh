#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(mktemp "${TMPDIR:-/tmp}/shai-spin-flex.XXXXXX")
trap 'rm -f "$binary"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -pedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    "$project_dir/tests/spin_flex_test.cpp" "$project_dir/src/main/jni/System/Hooks/SpinToFlex.cpp" -o "$binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$binary"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}" "$binary" --fresh-process
python3 - "$project_dir" <<'PY'
from pathlib import Path
import re,sys
root=Path(sys.argv[1]);base=root/'src/main/jni'
for name in ['System/Hooks/SpinToFlex.h','System/Hooks/SpinToFlex.cpp','UI/SpinToFlexControls.h']:
    source=(base/name).read_text()
    assert not re.search(r'Dobby|NativeProfile|ManagedRead|managed_read|CurrencyDisplay|il2cpp|https?://|fstream|socket|JNI|Install\(|originalPayment|eventCreate|currentBox',source),name
bridge=(base/'Migration/FeatureRuntime.h').read_text()
assert not re.search(r'spin_flex|SpinToFlex|currency_display|CurrencyDisplay',bridge)
assert not (base/'System/Hooks/CurrencyDisplay.cpp').exists()
print('Isolation: core links without game/auth/network libraries; no legacy hook, wallet, managed-object or worker bridge in preview sources')
PY
