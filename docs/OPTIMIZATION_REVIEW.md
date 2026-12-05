# OPTIMIZED branch review

The branch starts from `a1b46432519eef9c3677b9e3cfdf7894959d4152`, which contains the ESP stability work, recovery timing changes, side health/armor bars and blueprint dropdown changes published to `main`. Optimization changes are isolated on `OPTIMIZED`.

## Source audit

The audit followed production and preview source lists, compiler dependency files, include references and symbol references through the native integration, features, UI and tests. Headers were removed only after checking both native targets and the host capture path. Dependency SDKs and their notices remain available.

Twenty-three unused headers and two associated source files were removed, totaling 5,602,036 bytes of source:

| Removed group | Reason |
| --- | --- |
| `UI/𝙅𝘼𝙔𝙃𝘼𝙓.h` and its old texture-loader header | The old embedded branding and loader have no include or runtime reference; current branding uses the asset system |
| `FTools/Font.h` and `FTools/Iconcpp.h` | Unused font arrays; the active interface loads its fonts through `StudioFonts.h` |
| Feature/StructGame ImGui forwarding headers, duplicate `imconfig.h` and `Feature/init.h` | Inactive wrappers and configuration duplicates; active code uses the central ImGui files and `Init_Hacks.h` |
| `Chams.h` and `RGB.h` | No production, preview or test include path reaches this legacy renderer |
| Helper vector headers and aggregate include header | Unused copies; the runtime uses its IL2CPP vector types |
| Helper and FTools `ImguiPP` header/source pairs | Neither source set compiles these old helpers, and no caller uses their namespace |
| Three `ctorHook` headers | No active caller or build source uses this separate constructor helper; current collectors use the existing Dobby integration |
| `Includes/MainFeatureIncludes.h` | Unreferenced aggregate containing obsolete include paths |
| Empty `HideProcess/ProcessHide.h` | No content or caller |
| `configs.h` and `Patches.h` | The legacy patch application function had no caller; its registry was only populated, never consumed |

The unused patch initialization, fake ESP drawing examples, duplicate installation on the same FPS method, sleep-only anti-overheat worker and unused binary save/load helpers were also removed. The movement state values used by current callbacks remain in `saved.h`. Nonessential comments were removed from maintained integration code; no new code comments were added.

Removing unreferenced source mainly improves maintenance and build inputs. Linker section collection already removed much of it from the shipped library, so source bytes removed are not a claim about runtime memory or APK size.

## Runtime changes

| Area | Change |
| --- | --- |
| Auto Track and shared native target queries | Bounded, version-checked list snapshots replace a checked system read for each list entry. Large vehicle lists copy in chunks of at most 4096 bytes. A query reads local camp, occupied vehicles and allies once instead of repeating these reads for every candidate. Player life state and head reference are read together; existing ownership, health, FOV and fresh-target checks remain |
| Vehicle eligibility | The already-established target type selects its position getter directly, avoiding a second membership scan |
| ESP | Count-only ESP skips target transforms and projections. Crosshair-only drawing does not enumerate players. Closest-target comparisons use squared distances, screen dimensions are sampled once per FOV scan, and distance labels use stack storage |
| Recovery timing | Disabled or unavailable recovery controls return before class-name inspection. Existing local ownership, duration units, independent toggles and original callback flow remain |
| Pickup and hitbox | Disabled options return before authorization-clock work or unnecessary manager inspection. Active overrides still enforce authorization and restore scoped values |
| Trigger input | One checked read samples all relevant physical-fire bytes instead of nine separate reads. An unreadable input block suppresses synthetic input |
| Skin browser | Immutable catalog views avoid a full catalog copy every frame. Display names, searchable names and rarity counts rebuild when the catalog changes. Filtering rebuilds only when the catalog, query or rarity changes. Visible-row clipping remains active |
| Kill cosmetic UI | Drawing retains a shared catalog view instead of copying every item and weapon-alias vector on every frame |
| Stretch screen | A disabled, unapplied setting avoids camera lookup. An active setting writes the aspect only when the current value differs, while retaining restoration and camera-change handling |
| ImGui glass | Fully frosted materials sample the diffuse texture directly. The translucent liquid path keeps its existing rendering. Blur capture throttling, downsampling, MSAA resolve and game GL-state restoration remain |
| Frame integration | The native DPI getter is skipped while ESP is disabled |

Sprint delay, crouch restoration, slide fatigue, simple weapon/movement getter overrides, blueprint equipment, licensing, remote media and recording-surface behavior were reviewed alongside these paths. Existing constant-time or event-driven paths were retained rather than changing their gameplay semantics for a speculative speed improvement. The library remains an optimized ARM64 release build.

## Measurements

The target-query benchmark uses the actual native query implementation with fixture callbacks: 1000 full scans of a list containing 256 player entries and seven vehicles. The player entries deliberately reuse one fixture object. It runs outside the sanitizer build, with C++17, `-O2` and identical input data. Five alternating before/after runs produced:

| Implementation | Median for 1000 scans |
| --- | ---: |
| `main` baseline | 1300.207 ms |
| `OPTIMIZED` implementation | 536.702 ms |

This is a 58.72% reduction in this host scan benchmark. Host load varies, and these numbers do not measure Android frame rate, battery use or live match performance.

Run the included benchmark with:

```sh
c++ -std=c++17 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections \
  tests/launcher_vehicle_queries_test.cpp src/main/jni/Trigger/NativeQueries.cpp \
  -o /tmp/shai-query-benchmark
/tmp/shai-query-benchmark --benchmark
```

Use the same harness with the baseline implementation in a separate checkout for a comparison. The normal regression runner does not enforce timing thresholds.

## Verification

The production `libwhitecrowns.so` and optional `libstudio_preview.so` build with NDK r22 for ARM64. The migrated-feature suite covers pickup restoration, equipment and tier filtering, kill cosmetics, recovery timing, Auto Track, vehicles, FOV, hitbox geometry, ownership and callback passthrough under AddressSanitizer/UndefinedBehaviorSanitizer. The trigger and slide-fatigue suites also pass.

`optimized_runtime_test.cpp` adds catalog reuse and filter invalidation checks, shared-snapshot lifetime checks, list sizes across the chunk boundary through 4096 entries, inaccessible-memory rejection and all physical-fire input fields. ESP tests verify that count-only rendering performs no target projection, along with side health bars, MP armor suppression, BR armor, crowded drawing and match transitions.

The host UI capture checks touch controls, dropdowns, scrolling, cancellation, swipe opening, crosshair styles, shader execution, MSAA resolve and GL-state restoration. The checked landscape/portrait login, main menu, movement, blueprint and aim captures were pixel-identical to the pre-optimization captures.

Live MP/BR gameplay, device thermals, sustained Android frame pacing and server-controlled recovery behavior remain unverified. Device review should cover several consecutive matches, menu opening during combat, busy BR scenes and MP/BR transitions with the same feature settings used for a baseline run.
