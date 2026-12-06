# Weapon cosmetics, speed, frame rate and ESP

This update is based on `OPTIMIZED` commit `5ea82f5`. It changes the production native overlay and its host preview. No code comments were added. It does not change panel authentication.

## Automatic weapon cosmetics

The three kill-cosmetic dropdowns were removed. Applying a mythic skin now records that weapon separately, so selecting a second gun preserves the first gun's configuration.

Each weapon binding contains the base weapon, selected blueprint, weapon icon, native weapon aliases and default broadcast. Captured `SPKillIconItemConfConfig`, `SPKillBoardItemConfConfig` and `SPKillBroadcastItemConfConfig` records supply their actual IDs and `WeaponCanEquip` lists. The resolver prefers an exact selected-blueprint match, then an exact icon match, then a native weapon alias. A compatible default broadcast takes priority for that category. Empty/global compatibility lists and ambiguous equally ranked matches leave the game's value in place.

The held weapon's `InventoryInfo` is checked each frame. Matching uses weapon item IDs; a number that happens to be a blueprint ID does not make a knife eligible. A nonzero inventory blueprint must match the registered base or selected blueprint. Switching weapons selects the matching binding. Disabling an injection or losing feature access restores observed native values. If an inventory object is reused for a different actor/item, stale injected values are cleared rather than copied into the new item.

Catalog refresh runs on the existing worker. It reads IDs and compatibility arrays without invoking native localized-name getters. Late-populated config rows can therefore become available after selection. There is no manual dropdown fallback.

The attachment system also keeps registrations for multiple guns. Context-free attachment callbacks use a recorded owning weapon, and unknown owners retain native behavior. The last selected gun is no longer a global attachment fallback. Replacing a gun's skin removes its previous attachment aliases; other guns remain registered. Attachment arrays are bounds-checked for the body-plus-attachment indexing used by the integration.

## Loadout model repair

The supplied 1.6.59 dump defines `ItemResourceConfig` differently from the previous C++ structure:

| Object offset | Field |
| --- | --- |
| `0x10`–`0x16` | Four 16-bit sprite-name indexes |
| `0x18` | FX asset ID |
| `0x1C` | Resource ID |
| `0x20` | Inventory model ID |
| `0x24` | Raw model asset ID |
| `0x28` | Avatar model ID |

The old structure used pointers for the sprite indexes, causing subsequent model writes to address the wrong fields. `SkinModels.h` now defines the exact 32-byte resource payload, with compile-time size/offset checks. `WeaponConfFields` also includes `IsDouble` and the correct pointer sequence.

Resource updates use checked memory copies, preserve the destination resource ID and object header, and retain existing model/FX values when the selected record has no corresponding value. The native resource-model getter redirects mapped base resources to the selected config object, so a cached base-model result does not override the injected loadout model. The getter is installed only after the native build/entrypoint checks pass. Missing resources retain native behavior; this does not download unavailable game assets.

## Speed control

The speed toggle and slider now publish one atomic value used by both the movement hook and Unity time-scale application. The previous UI and movement hook read different variables.

The slider spans **0.5x–50x** and initializes to 1x. Nonfinite, zero and negative inputs become 1x. Values are clamped before publication. Disabling the toggle or losing access publishes/restores 1x. Unity's setter runs only when the value changes. The movement callback forwards its metadata and uses the native result when inactive.

The supplied `Speedhack.h` was used as integration guidance; its example's 3x slider limit and disconnected legacy globals were not retained.

## Frame-rate controls

The old hooks mixed frame-rate levels, FPS values and a boolean lobby-policy method. They have been removed, along with startup-only graphics patches that read dormant checkbox keys.

The Maximum frame rate control now:

1. Requests a 99,999 FPS software ceiling independently of Android's reported display refresh rate.
2. Publishes that ceiling to the verified game frame-rate callbacks. Display-mode queries are informational.
3. Applies Unity `Application.set_targetFrameRate` immediately and intercepts later game requests while enabled.
4. Uses a separate 360 FPS presentation hint through `Surface.setFrameRate` on supported Android versions. A 60 Hz report cannot become a 60 FPS surface preference.
5. Restores the latest native game request and clears the surface preference when disabled or access expires.

Level-returning callbacks return a level; FPS-returning callbacks return FPS. Native metadata/static placeholders are preserved. Installation validates the six game callbacks and Unity getter/setter, retries missing hooks without reinstalling successful ones, and rejects a different library base after installation. Android JNI work is throttled to once every two seconds, with bounded traversal and local-reference cleanup. Missing Android APIs fall back to the Unity/game path.

The settings page distinguishes the requested FPS ceiling, Android's refresh report and measured game-swap timing. The display query does not cap the engine or surface request. Android per-app policy, hardware, battery/thermal limits, game pacing or GPU load can still constrain delivered FPS. No phone was attached for live FPS measurement. See [the display-report regression repair](FRAME_RATE_REGRESSION.md) and [the later runtime work reductions](SMOOTH_RUNTIME_REVIEW.md).

## ESP and crosshair

Boxes now use shared integer-aligned bounds, head padding, a narrower silhouette and a thin colored edge over a dark outline. Names are centered above the box and distance labels below. Side health bars use those same bounds, with a 4–7 logical-pixel gap before the bar. MP shows health; BR additionally shows valid armor.

Player-name strings are owned by a bounded cache. Normal mode refreshes names at most twice per second; Anti FPS drop refreshes at most once per second and reduces menu blur captures from 30 to 20 per second. Text widths are reused until a name, font or size changes. Match/local-player changes, time rollback and mode changes reset the cache; unseen entries expire. UTF-8 truncation preserves codepoint boundaries. Health, positions, alive state and armor remain live per frame. Fully offscreen boxes skip text/bar geometry. Colors are converted once per player/bot palette each frame, and offscreen markers use fewer vertices.

The customizable crosshair is centered at `(displayWidth / 2, displayHeight / 2)` plus its explicit user offsets. It no longer borrows a cached trigger viewport center. Line shapes also compensate for ImGui's half-pixel line offset. Zero offsets therefore mean the overlay's screen center, regardless of the weapon HUD or trigger state.

## Validation

The native entrypoints were checked against the 1.6.59 dump and the pinned dataset revision `60f0056cd45d4efdf161f11e40fe03ad6ab943d0`. The reference dump SHA-256 is `f370b52ac099770074b888a745e0d255407c6ea6d5314f10561a10e2927954b6` and native build ID is `056d6390cc712865`. Executable-segment file offsets were translated from RVAs before checking byte prefixes.

Run the automated suites from the repository root:

```sh
tests/run-migrated-feature-tests.sh
tests/run-esp-stability-tests.sh
tests/run-trigger-tests.sh
```

The sanitizer fixtures cover automatic cosmetic resolution, two injected weapons, knife/blueprint ID collisions, late catalogs, ambiguous records, reused inventories, native-value restoration, attachment ownership, concurrent registration, exact model layout, guarded writes, model cache redirection, the 50x endpoint, frame-rate units, partial hook installation, static-call ABI and target restoration. Renderer checks cover health/armor mode transitions, finite vertices, long names, bounded lists and repeated match changes. The crosshair is checked using actual ImGui geometry at 1280×576, 2340×1080 and 576×1280 with zero and custom offsets.

Build the production ARM64 library using NDK r22:

```sh
"$ANDROID_NDK_HOME/ndk-build" \
  NDK_PROJECT_PATH="$PWD/src/main" \
  APP_BUILD_SCRIPT="$PWD/src/main/jni/Android.mk" \
  NDK_APPLICATION_MK="$PWD/src/main/jni/Application.mk" \
  NDK_OUT=/tmp/shai-native-obj NDK_LIBS_OUT=/tmp/shai-native-libs -j2
```

Use separate output directories and add `WC_BUILD_PREVIEW=1` for the standalone Android UI preview. `tools/capture-ui.sh` renders the actual ImGui UI through EGL/GLES and checks touch gestures and feature bindings, including the 50x slider and both performance toggles. The preview build does not load a live game skin catalog.

Automated tests and cross-compilation validate implementation behavior. They do not establish that a particular game build has every asset downloaded, that effects are replicated to other clients, that high movement/time values are accepted by the game, or that MP/BR gameplay remains crash-free across real matches.

## CPU benchmark

A host benchmark compared the final renderer with `5ea82f5`, using 100 distinct pawn objects, a 640×480 display and line, box, health, name, distance and count enabled together. Both versions used actual ImGui draw-list generation with native game getters stubbed to the same fixture. Each run warmed 120 frames and timed 1,000 frames, compiled with `-O2`. Four pairs alternated execution order.

Median CPU time fell from **0.4475 ms/frame** to **0.3145 ms/frame**, a **29.7% reduction** in this fixture. Baseline runs ranged from 0.419 to 0.464 ms/frame; updated runs ranged from 0.305 to 0.361 ms/frame. This measures host overlay work without game simulation or GPU submission. It is not an Android gameplay FPS measurement.

## Device verification

Apply different mythics to two guns, inspect both loadout models, then switch between those guns and a knife during MP and BR. Confirm that each gun's cosmetics follow it and the knife retains its native effects. Replace one injected skin with a nonmythic selection and repeat. If a cosmetic has no unambiguous compatibility row, inspect its actual config values instead of guessing an ID.

Check speed at 1x, a modest increment and the desired upper value, then disable it and verify normal movement/time. Enable Maximum frame rate with the phone set to its high-refresh mode; compare the game's FPS with the reported supported display Hz. Test ESP with box, health, armor, names, distance and lines together across several matches. Confirm a visible gap beside the box, live health changes and centered crosshair with both offsets reset to zero.
