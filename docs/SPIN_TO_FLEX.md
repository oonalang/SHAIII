# Spin To Flex local preview

Spin To Flex is an independent Lucky Draw preview in **Memory → Lucky Draw → Open local preview**. All balances, prices, rewards and animations belong to this overlay. `LOCAL PREVIEW` labels identify the preview, reveal and reward grid. The actual game shop, account wallet and inventory are separate.

This implementation follows the supplied Spin To Flex specification. Review began at `oonalang/SHAIII`, branch `OPTIMIZED`, commit `52709ce4e6c2a26068e9b4b7d6e00032abadc824`.

## Use

1. Open Memory → Lucky Draw and enable Spin To Flex.
2. Select Open local preview.
3. Enter simulated Cod Points and select Apply preview CP. On touch screens, tapping the amount field opens the numeric keypad; select Apply to commit it.
4. Choose a local demo draw, review its next cost, and select Spin preview.
5. The preview debits CP once, advances that draw's price schedule, records one unclaimed reward and starts a 1.4-second reveal. Skip reveal completes presentation without another debit or award.
6. Scroll within the existing menu to see the simulated reward grid and obtained indicators.

Closing the preview, closing/minimizing the menu, switching tabs or disabling the feature preserves the process session. A hidden preview or disabled feature pauses its reveal. Reopening/resuming continues it. Applying a new balance preserves obtained rewards and price progression. Completely restarting the application creates a new session with zero CP, no rewards/progression and no reveal state.

An updated native library takes effect after restarting the application. A running process with an older library still contains that older implementation.

## Why the previous implementation could silently fail

The old feature intercepted native payment entry points, matched a game controller/context, read game-owned catalogs, allocated managed reward models and invoked native presentation methods. Its switch indicated that native hooks/helpers were installed; it did not establish that a particular live draw satisfied all those conditions. Invalid/stale context, unsupported model types, missing helper readiness, pending results, animation state, exhausted catalog, failed allocations/copies or insufficient local CP each caused an early return without an actionable UI error.

An earlier source bug confused discount flags with payment currency and had already been corrected at the starting revision. That correction did not remove the broader dependence on native contexts and reward lifetimes. No device trace established which remaining early-return condition caused the last reported live failure. The old fixture tests substituted native functions and therefore could pass while a live draw still did nothing.

The replacement removes that entire path. It does not weaken native validation or attempt another native payment/reward hook. The old CP label-substitution feature and its tests are also removed; simulated CP is displayed only inside the local preview.

## Catalogs and prices

The repository did not provide a suitable standalone preview catalog with explicit local prices. Two demonstration catalogs are defined in `SpinToFlex.cpp`:

| Draw ID | Title | Rewards | Explicit fictional price schedule |
| --- | --- | --- | --- |
| 1 | Aurora - demo | 6 demo badges, charms, effects and showcase labels | 30, 80, 150, 240, 350, 480 |
| 2 | Orbit - demo | 4 demo badges, charms, emblems and showcase labels | 20, 50, 100, 180 |

These are fictional preview names and prices, not CODM prices, entitlements or official probabilities. Cards and reveal graphics use ImGui vector primitives and text. No game assets, imported textures, remote downloads or live catalogs are required. All demo weights are zero, which explicitly selects uniformly among remaining unclaimed rewards.

To replace a catalog with explicitly supplied local data, edit its `RewardDefinition` array and price schedule, then register a `DrawDefinition` with a stable nonzero draw ID. Reward IDs must be unique within each draw; the same reward ID may occur in different draw IDs. Specify a nonempty display name, positive quantity and optional unsigned integer weight. No runtime import, network fetch or save format is added.

The core copies definitions and labels into its own fixed storage. Definition source strings/arrays can then go out of scope. It validates nonempty labels, control characters, ID uniqueness, quantities, pointers, counts, price coverage and checked weight sums. Limits are eight draws, 32 rewards per draw, 32 price entries per draw and 79 bytes per label. Price schedules must cover every reward; incomplete or oversized definitions produce Invalid draw definition instead of a partial draw. Zero-cost steps and the full unsigned 64-bit price range are supported.

## State and transactions

`spin_flex::Current()` owns the one runtime `PreviewSession`. Mutation occurs on the UI thread. No worker publishes, resets or replenishes the preview. The preview's enable flag is also session-owned rather than a saved feature configuration field.

The session holds the simulated balance, selected draw, per-draw claim masks/progression/last reward, local RNG state, status and reveal state. Definitions are immutable after construction. There are no game-owned pointers, managed objects, wallet getters, hooks, server responses, files or network interfaces in this module.

A spin validates the following before changing balance, claims, progression or reveal state:

1. The selected catalog is valid and the preview is enabled.
2. No reveal is active, rewards remain and a price is available.
3. The submitted quote matches the displayed draw ID, progression step and exact cost.
4. The simulated balance covers that exact cost.
5. An unclaimed reward can be selected within the validated bounds.

Selection first sums remaining weights using checked unsigned arithmetic. If all remaining weights are zero, it samples uniformly among remaining rewards. Otherwise zero-weight rewards are excluded until positive weights are exhausted. The default PRNG uses bounded rejection sampling with at most 16 attempts. Tests can inject a deterministic, nonthrowing bounded random source; failures and out-of-range samples are rejected.

Only after validation and selection does the core commit one debit, one claim bit, one progress increment and one reveal. There are no allocating or native calls inside this commit. Failed spins change only the reported status. Internal RNG state is advanced only for committed results. Exact-price spending reaches zero without underflow; single-spin pricing does not require an overflowing accumulated total. Multi-spin is not implemented.

The quote used for the displayed next cost is passed directly to the spin operation. Stale or altered quotes are rejected. Failed spins, render ticks, balance edits, menu reopening and skipped reveals do not advance prices. Claimed masks prevent duplicate rewards within a draw. Draw IDs have independent progress and share one simulated balance. Completion disables further spins.

## Amount input, animation and status

Balances accept whole decimal integers from 0 through 18,446,744,073,709,551,615. Negative, fractional, signed, malformed, empty and overflowing inputs leave the applied balance unchanged and display Invalid amount with the accepted range. Zero is a valid applied balance. Editing text alone does not change CP; Apply explicitly replaces it.

The ImGui layer reuses the existing theme, fonts, cards, dropdown implementation, touch scrolling and DPI scaling. Amount fields, numeric keys, Apply/Cancel, preview/open/close, spin and skip buttons have minimum 48-pixel heights. The keypad is constrained to the usable display, including Android bottom insets, and scrolls on short displays.

Reveals use finite positive ImGui DeltaTime, capped to 0.25 seconds per update, and a 1.4-second bounded phase. The ring and grid highlight are local draw-list primitives; obtained names and quantities remain in the local grid. Hidden/disabled previews do not advance animation. Draw switching and duplicate spin taps are blocked while revealing. Skipping never performs another transaction.

Statuses include Ready, Preview disabled, Invalid amount, Insufficient preview CP, Reveal in progress, Draw completed, Invalid draw definition, Unknown local draw, Price schedule exhausted, Price changed and Reward selection unavailable. Errors explain the next action. There is no per-frame logging or account-data output.

## Modified and removed files

| Files | Change |
| --- | --- |
| `System/Hooks/SpinToFlex.h`, `System/Hooks/SpinToFlex.cpp` under `src/main/jni` | Replace native hooks and managed reward construction with the pure, bounded simulator and two local demo definitions. The existing module path is retained to avoid an unrelated source-tree move. |
| `src/main/jni/UI/SpinToFlexControls.h` | Add the cohesive ImGui preview/editor/reveal/grid presentation layer. |
| `src/main/jni/UI/ApplicationUI.h` | Bind Memory → Lucky Draw to the local preview; remove the separate native Cod Points card and readiness gate. |
| `src/main/jni/Migration/FeatureRuntime.h` | Remove CP/Spin native installation, cross-thread publication and repeated installation retries. Other feature installation and access checks remain. |
| `src/main/jni/Hacks/Feature/Init_Hacks.h`, `src/main/jni/Main.cpp` | Remove obsolete CP/Spin configuration fields and the native CP default initializer. |
| `src/main/jni/Trigger/NativeProfile.cpp`, `tests/native_profile_tests.cpp` | Remove four encoded-helper exceptions and their Spin-only readiness fixture. Shared native profile checks remain. |
| `src/main/jni/Android-game.mk`, `src/main/jni/Android-preview.mk`, `tools/capture-ui.sh` | Remove the native CP formatter build entry and compile the pure simulator into production, standalone preview and host UI tests. |
| `tests/spin_flex_test.cpp`, `tests/run-spin-flex-tests.sh` | Replace native stubs with deterministic core acceptance tests, host process-reset verification and isolation checks. |
| `tests/compact_ui_capture.cpp` | Exercise the actual local preview controls, animation, lifecycle, errors and responsive layouts. |
| `tests/migration_access_test.cpp`, `tests/run-migrated-feature-tests.sh` | Verify normal/expired authorization ticks preserve local balance, claims and reveal state while existing feature access behavior stays intact. |
| `README.md`, `docs/SPIN_TO_FLEX.md` | Update entry points, behavior, validation and this implementation report. |
| Removed `src/main/jni/System/Hooks/CurrencyDisplay.h`, `CurrencyDisplay.cpp`, `src/main/jni/UI/CurrencyDisplayControls.h`, `tests/currency_display_test.cpp`, `tests/run-currency-display-tests.sh`, `docs/UNLIMITED_CP_DISPLAY.md` | Retire the obsolete native wallet-label override and its unused controls, tests and documentation. |

No runtime code comments, unused dependencies, generated binaries or test captures are added to the repository. Authentication, login, shared rendering backends and unrelated feature implementations are preserved.

## Regression and build verification

Baseline checks at the starting revision passed: the native Spin fixture, old CP formatter fixture, migrated feature suite, trigger/native-profile suite and ImGui/EGL capture suite. Those baseline passes were host checks, not proof of live game behavior.

The replacement is checked with:

```sh
tests/run-spin-flex-tests.sh
tests/run-migrated-feature-tests.sh
tests/run-trigger-tests.sh
JNI_INCLUDE_DIR=/path/to/jni/includes EGL_INCLUDE_DIR=/path/to/egl/includes \
  tools/capture-ui.sh /path/outside/repository/captures
```

The Spin runner uses C++17 with `-Wall -Wextra -Werror -pedantic`, AddressSanitizer and UndefinedBehaviorSanitizer. It links only the pure core and standard C++ runtime, without game, authentication, network or hook libraries. Its final output includes:

```text
Amount: exact uint64 range, zero, malformed/signed/fractional/overflow input and unchanged output passed
Transactions: 500000 -> 499970 -> 499890, atomic failures, double tap, pause/resume, skip, independent catalogs, progression and completion passed
Bounds: exact/full-width/free prices, forged quotes, unavailable RNG and out-of-range RNG leave no partial debit or award
Catalogs: empty/oversize/duplicate/invalid definitions, checked weight overflow, weighted selection and zero-weight uniform fallback passed
Lifetime/RNG: copied catalog names survive source destruction; 100 seeded sessions select without duplicates deterministically
Isolated Spin To Flex core acceptance matrix passed
Fresh host process: zero balance, no rewards/progression and no reveal state; Android restart remains unverified
Isolation: core links without game/auth/network libraries; no legacy hook, wallet, managed-object or worker bridge in preview sources
```

| Specification case | Verification |
| --- | --- |
| Fresh session and exact 500,000 CP | Core constructor/input tests; new host process starts empty. |
| Costs 30 then 80 | Core and actual UI tests verify 499,970 then 499,890 CP and distinct claims. |
| Exact funds, insufficient funds, malformed/overflowing input | Core state snapshots and UI errors verify no partial mutation. |
| Repeated frames and rapid double taps | Core and UI tests preserve balance/progression and commit one reveal. |
| Empty/invalid catalogs, duplicate IDs, weight overflow | Definition tests reject spins with unchanged session state. |
| Final reward and schedule coverage | Completion rejects additional spins; insufficient price schedules are rejected during validation. |
| Multiple draw IDs | Core and dropdown UI tests preserve independent ledgers with shared CP. |
| Hide/reopen, disable/re-enable, balance replacement | Actual UI tests and core lifecycle tests preserve claims and prices; hidden reveals pause. |
| Skip reveal | Core and UI tests confirm no second debit or reward. |
| Reset on restart | A second host process verifies fresh global state; physical Android restart remains unverified. |
| No real transaction | Standalone link plus source guards exclude game/hook/network/managed-object dependencies and the old worker bridge. |

The real ImGui/EGL suite passes at 1280×720, 1280×576, 640×360 and 360×720, including touch targets, bottom inset, keypad bounds, local draw selection, reveal/skip, insufficient-funds/input errors, menu reopening and balanced ImGui/GL state. Existing login, navigation, swipe handle, crosshair, dropdown and frosted-glass checks also pass.

The migrated suite passes, including the access bridge's preview-state preservation check. The trigger suite passes 1,053 native profile checks and four permanent-rejection checks; removing the 12 Spin-only decode assertions explains the count change from the baseline 1,065 checks.

Both ARM64 production and standalone-preview targets build with Android NDK 22.0.7026061 using the README build command; the preview uses `WC_BUILD_PREVIEW=1`. Android API 28 import audits pass with `tools/check-android-compatibility.py` for each library: production has 375 strong imports and preview has 161, with no missing libraries/symbols or text relocations. The compiled simulator objects also contain no native Spin/CP/game dependencies; production shared-library symbols are stripped by the existing build configuration, so this symbol check uses the object files. Outputs, logs and captures stay outside the repository.

During development, strict test compilation exposed a local constexpr-address declaration and a nullable test lookup; both were corrected. A core test also caught a stale disabled-status result after re-enabling the preview. The enable transition now clears that transient status while retaining balance, rewards, prices and animation. Final checks pass after those corrections.

## Crash-risk review and remaining checks

| Area | Estimate and evidence |
| --- | --- |
| Pure core | Low: fixed storage, validated counts/IDs/labels, checked amounts and weight sums, bounded selection, no game pointers, no allocation in commit, no I/O or worker threads. Sanitizer tests cover invalid inputs and failed transactions. |
| ImGui presentation | Low–medium: existing backend/theme retained, vector graphics only, no retained texture or ImGui-window pointers. Four viewport tests check scope balance, touch layout, scrolling and GL state. Device-specific surface/lifecycle behavior remains a device check. |
| Migration | Medium: native registrations, CP substitution and obsolete helpers are removed. Source ownership checks found the removed hooks/profile exceptions were feature-specific. Production/preview builds and existing suites check the remaining integration. A full restart is required to load the new implementation. |
| Native purchase/reward lifetime handling | Excluded from this simulator: no native payment/reward entry points, managed models, wallet/inventory access or server replies remain in its call path. |

These are design estimates supported by host verification, not measured device crash rates. No physical Android device or live game session was attached. Live Android rendering, minimizing/resuming across actual surface recreation, and a real application process restart are unverified. A fresh core instance or host process is not proof of those Android lifecycle behaviors.

Use **Spin preview inside LOCAL PREVIEW**. Real game shop controls retain their real purchase behavior. Preview rewards are text/vector demo items; they are not equippable game inventory, official assets or live draw results. There is no multi-spin or runtime catalog import. Those are explicit scope limits, not incomplete native transaction paths.
