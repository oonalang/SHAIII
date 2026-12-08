# Unlimited CP display

`SHAIII/OPTIMIZED` adds **Memory → Screenshots → Unlimited CP**. This is a local display override for screenshots. It supplies custom text through the game's CP total-formatting getters. The account's numeric CP fields and purchase/balance-update methods keep their native behavior.

## Use

1. Open the Memory tab and enable Unlimited CP in Screenshots.
2. Select Set CP amount. Enter digits with the on-screen keypad or a keyboard, then select Apply.
3. Reopen the lobby or store so its currency label refreshes. Existing labels can retain their previous text until the game updates them.
4. Hide the SHAI menu to capture the game screen.
5. Disable Unlimited CP and refresh the currency view to show the real balance again.

The default displayed amount is **99,999,999**. The editor accepts whole numbers from **0** through **18,446,744,073,709,551,615**, without floating-point rounding. Empty, signed, fractional and overflowing input is rejected. Cancel leaves the applied amount unchanged. The feature starts disabled; settings last for the current app session.

The keypad has a minimum 48-pixel target height. The modal is centered within the usable display, constrained to the viewport and scrollable on short displays. The tests cover 1280×720, 1280×576, 640×360 and 360×720.

## Native integration

The implementation uses the existing supported ARM64 game profile from `Dump 1.6.59.cs`, dataset revision `60f0056cd45d4efdf161f11e40fe03ad6ab943d0`, dump SHA-256 `f370b52ac099770074b888a745e0d255407c6ea6d5314f10561a10e2927954b6`, native build ID `056d6390cc712865`.

| Method | RVA | Role |
| --- | --- | --- |
| `GameBase.LocalPlayerDataStore.get_DiamondNumFormat()` | `0x5BA329C` | CP total text callback |
| `GameBase.LocalPlayerDataStore.get_PlayerCurrentDiamondFormated()` | `0x5BA3824` | CP balance text callback |
| `System.String.InternalAllocateStr(int)` | `0x51B8078` | Allocate a managed string for the replacement text |
| Native string-allocation target | `0x34197C0` | Validate the allocator's branch target |

The two formatting callbacks preserve their instance and method-metadata arguments and call their original implementations. With the feature disabled, access expired, installation incomplete or allocation unsuccessful, they return the native result.

The game's native string allocator creates each replacement on the calling game thread. Its adapter starts with `mov w0, w1`, confirming the static placeholder/length ABI used by the implementation. The allocated string length is checked before copying the decimal digits as UTF-16 into that new string. The implementation does not modify the native result string or retain an unrooted managed-string pointer across calls. Failed or read-only copies fall back to the native display result.

Installation verifies the module build ID, executable ranges and all four recorded byte prefixes before installing the two display hooks. Partial hook installation is retried without reinstalling successful hooks. A different library base is rejected after verification. The feature is published through the existing access-gated runtime bridge and installed on demand.

There is no periodic wallet scan, background UI mutation or work added to the per-player ESP loop. The existing 99,999 FPS request and other feature settings are unchanged.

## Validation

```sh
tests/run-currency-display-tests.sh
tests/run-migrated-feature-tests.sh
JNI_INCLUDE_DIR=/path/to/jni/includes EGL_INCLUDE_DIR=/path/to/egl/includes \
  tools/capture-ui.sh /path/to/captures
```

The sanitizer fixture checks full-width input, overflow rejection, profile verification, partial hook retry, native argument forwarding, failed/wrong-size/read-only allocations, feature/access restoration and unchanged wallet bytes. The migrated runtime fixture checks that CP settings are published and disabled on access loss. The actual ImGui/EGL suite exercises the toggle, numeric keypad, zero/maximum values, cancellation, overflow rejection and four viewport sizes alongside existing controls.

Production and preview ARM64 builds and API 28 import audits are checked. No physical Android device or live game session was attached. Currency screens that bypass the two total-formatting getters retain their native text; this change does not override every promotional, split-balance or reward label.

No code comments were added.
