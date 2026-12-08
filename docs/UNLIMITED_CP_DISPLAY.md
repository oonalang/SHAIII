# Cod Points

On `SHAIII/OPTIMIZED`, **Memory → Cod Points** contains one amount field. The old Unlimited CP checkbox, Set CP amount button, status messages and explanatory text have been removed.

## Use

1. Open Memory and tap the field under Cod Points.
2. Enter the amount with the touch keypad, then select Apply. A desktop keyboard can edit the field directly.
3. Reopen the lobby or store if its CP label has not refreshed.
4. To restore the native balance text, clear the field and apply the empty value.

The field accepts integers from **0** through **18,446,744,073,709,551,615**. Zero is a valid override; an empty field disables the override. Overflow, signs and fractions are rejected. Cancel preserves the applied amount. The field and touch keypad use a minimum 48-pixel target height. The modal stays inside the usable display and scrolls on short screens.

The override starts disabled. Its state and amount are held in process memory. A complete game process restart restores the normal startup state. Backgrounding and resuming the same process does not reset it.

## Balance publication

The amount is published through the existing access-gated runtime bridge. Applying the field changes the display override; it does not change the account wallet or any purchase flow.

## Native formatting

The supported profile is ARM64 `Dump 1.6.59.cs` from dataset revision `60f0056cd45d4efdf161f11e40fe03ad6ab943d0`, dump SHA-256 `f370b52ac099770074b888a745e0d255407c6ea6d5314f10561a10e2927954b6`, native build ID `056d6390cc712865`.

| Method | RVA | Purpose |
| --- | --- | --- |
| `GameBase.LocalPlayerDataStore.get_DiamondNumFormat()` | `0x5BA329C` | CP total text |
| `GameBase.LocalPlayerDataStore.get_PlayerCurrentDiamondFormated()` | `0x5BA3824` | CP balance text |
| `System.String.InternalAllocateStr(int)` | `0x51B8078` | Allocate replacement managed text |
| String-allocation branch target | `0x34197C0` | Validate the allocator target |

Both formatter hooks call their original functions and preserve instance and method-metadata arguments. They return the native text when the override is disabled, access is unavailable, installation is incomplete or replacement allocation/copy fails.

The managed string allocator runs on the calling game thread. Its adapter begins with `mov w0,w1`, confirming the static placeholder/length ABI. The allocated length is checked before copying decimal digits as UTF-16. Native strings are not modified, and managed replacement pointers are not cached across calls.

Installation validates the module build ID, readable executable ranges and all four recorded byte prefixes. Successful hooks are retained during a partial-install retry. A different library base is rejected after verification.

## Validation and limits

Run `tests/run-currency-display-tests.sh`, `tests/run-migrated-feature-tests.sh` and `tests/run-trigger-tests.sh`. The currency fixture covers full-width integers, overflow, zero, partial hook retry, argument forwarding, failed/wrong-size/read-only allocations and unchanged native wallet data.

The actual ImGui/EGL capture suite checks the single field, keypad, cancellation, overflow, empty reset and 1280×720, 1280×576, 640×360 and 360×720 viewports. Production and preview ARM64 builds pass the Android API 28 import audit.

No physical Android device or live game session was attached. Existing labels refresh when their native UI requests formatted text. Currency labels that bypass these two getters retain their native text. The feature does not promise an immediate counter refresh on every screen.

No code comments were added.
