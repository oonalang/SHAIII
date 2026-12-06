# Auto Track MP repair and runtime work reduction

This update starts from `OPTIMIZED` commit `f6ee165`. It raises the requested engine ceiling to 99,999 FPS, repairs MP ownership/spawn checks, and reduces repeated query and overlay work. No code comments were added.

## Auto Track in MP

The previous local-pawn helper preferred the BR-specific getter whenever it returned a nonzero pointer. That could select an unrelated or stale BR pawn instead of the current MP pawn. It now uses the general current-pawn getter first, with the BR getter as a fallback when no general pawn is available.

Flight steering also required `WeaponProjectileSimulator.mIsLocalSpawn` at `0x98`. This is a spawn-origin flag, not the projectile's ownership identity. A network-spawned MP rocket can have a local owner without satisfying that flag. Steering now checks the projectile's `SpawnOwner` against the current pawn and verifies that its simulator back-reference points to the callback's simulator. Remote owners and detached simulators retain native behavior.

The implementation still validates the supported game build and existing entrypoints. It checks the RPG projectile class, destroyed/exploded state, owner and creation identity around the native update. It retains the player/vehicle target modes, friendly-vehicle exclusions and FOV rules. The fix addresses Players and Both, the modes reported as failing.

Projectile state is read in a bounded snapshot. Motion position/velocity are read together. Class-name checks reuse a confirmed metadata match; unsuccessful checks are retried. Temporary homing overrides and velocity updates use checked writes, including graceful failure for read-only memory. Records are bounded and reset for changed ownership or projectile identity. Steering retains its turn-rate and speed behavior while avoiding an unnecessary inverse-trigonometric calculation.

Player eligibility and point queries now check the enemy list before considering vehicles. Player-only checks no longer create a vehicle-list snapshot. The common Both/player path also avoids repeatedly copying the large vehicle snapshot. Positions, health, target membership and FOV eligibility continue to be read during queries.

## 99,999 FPS request

The engine ceiling is now **99,999 FPS** when Maximum frame rate is enabled. The old packed setting reserved only nine bits for each FPS value, so changing the visible number alone would truncate/corrupt the stored request. Storage now uses an atomic 64-bit word with two independent 17-bit rate fields and the existing flags.

The game FPS callbacks, MP/BR limit fields and Unity target setter receive the full engine request. Disabling the setting or losing access restores the native game request. Explicit custom values remain independent. Android's reported display Hz does not cap the engine request.

The Android presentation hint remains a separate **360 FPS** request on supported APIs. It is not set to 99,999 Hz and does not derive a 60 FPS limit from a 60 Hz report. Android 9 continues to use the game/Unity path and skip the unavailable surface API.

The UI displays the requested ceiling separately from measured FPS. A larger ceiling does not create that number of delivered frames or guarantee smoother performance; the work reductions below address CPU overhead.

## ImGui and shared runtime

The swap hook now separates drawing from rebuilding the overlay. It can redraw the previous valid ImGui draw data on every game swap while rebuilding layout and the overlay's draw lists up to 360 times per second. Anti FPS drop uses a 240 Hz work budget. At game swap rates up to those budgets, every swap still receives a rebuild.

Touch position/phase changes wake the UI immediately. Rotation, surface changes, context changes, mode changes and clock resets force an update. There is no sleep or frame limiter in the game swap path. Cached draw data is still drawn over each newly rendered game frame, and the existing glass capture cadence remains separate. Feature hooks continue to run through their native callbacks.

The FPS counter is sampled from game swap timing independently of ImGui's layout cadence, so reusing a layout does not make the UI report its own update budget as game FPS. The renderer fixture verifies that repeated drawing without a layout rebuild stays pixel-identical, including glass callbacks and GL state restoration.

The standalone crosshair no longer causes the trigger driver to sample camera rays/viewports when no trigger target query is needed. It already draws from screen center. Native rays remain available when the trigger's decision logic needs them.

The skin page no longer computes a catalog fingerprint on every rendered frame once its database is ready. Fingerprinting uses a synchronized config count instead of copying the entire captured weapon-config vector to obtain its size.

## Measurements

These are desktop fixtures, not Android gameplay measurements.

| Fixture | Before | After |
| --- | --- | --- |
| Player eligibility + point pair, Both mode with seven vehicles present | Median 9.728 microseconds | Median 5.590 microseconds |
| ImGui layouts during 600 simulated 1,000 Hz swaps | 600 | 200 |
| ImGui layout CPU time in that pressure fixture | Median 55.202 ms | Median 17.653 ms |

The query fixture ran 20,000 pairs per sample and alternated four runs per version against `f6ee165`: the median time decreased **42.5%**. It uses real checked memory reads with identical stubbed game getters.

The UI fixture uses actual ImGui and Mesa EGL/GLES rendering at 1280×720. Two runs per mode give **66.7% fewer layout rebuilds** and about **68.0% less layout CPU time** under simulated high swap pressure. It continues to draw every swap. These timings include host/driver variance and do not predict a phone's FPS gain. At ordinary 60–240 Hz swap rates, the normal overlay budget preserves every frame's layout update.

Reproduce the UI pressure fixture with:

```sh
JNI_INCLUDE_DIR=/path/to/jni/includes EGL_INCLUDE_DIR=/path/to/egl/includes \
  tools/benchmark-runtime-ui.sh
```

## Validation

```sh
tests/run-runtime-optimization-tests.sh
JNI_INCLUDE_DIR=/path/to/jni/includes tests/run-frame-rate-tests.sh
tests/run-migrated-feature-tests.sh
tests/run-trigger-tests.sh
tests/run-esp-stability-tests.sh
```

The focused fixtures cover current-pawn precedence, network-spawned locally owned rockets, remote ownership passthrough, simulator identity, FOV/target modes, speed/turn behavior, creation/lifetime changes, read-only memory, full-width FPS packing, explicit custom rates, disable/access restoration and Android 9 fallback. Overlay scheduling checks cover rates from 60 to 99,999, immediate input, context/rotation changes, clock reset and measured swap timing. The EGL/GLES suite retains its dropdown, swipe, login, crosshair, glass and feature-binding checks, and adds repeated-draw image equality.

Production and preview ARM64 builds and API 28 import audits are checked. No physical phone or live MP/BR session was available. Verify SMRS/FHJ behavior in Players and Both on the supported game build, including after BR-to-MP transitions and respawns, and compare actual frame timing with multiple ESP options enabled.
