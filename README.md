# SHAI

[UI port walkthrough and guide for future uploads](docs/UI_PORT_GUIDE.md)

[OPTIMIZED branch audit, changes and verification](docs/OPTIMIZATION_REVIEW.md)

[Cod Points display controls](docs/UNLIMITED_CP_DISPLAY.md)

SHAIII's uploaded `JAYHAXX REBRAND (1).zip` is extracted here as an editable Android project. The original ZIP remains unchanged. The feature migration comes from `oonalang/NPC`, branch `SHAI-REUI-IMPORT`, commit `8a418713e66d1c70b1be66e7d1b287b8b8c16856`, and is adapted to SHAIII's existing configuration and SkinHax runtime, with the SHAI panel’s signed-session login client.

![SHAI login](docs/previews/login.png)

The preview uses a checkerboard to make background blur visible. It renders the production UI and OpenGL ES shader on Mesa; it is not a gameplay screenshot.

## Migrated features

| Feature | Location | Integration |
| --- | --- | --- |
| Triggerbot | Aim | Native target queries, Both / ADS Only input modes, shot confirmation and optional dot crosshair |
| No sprint-to-fire delay | Movement | Authorized sprint-delay hook with original-call and metadata passthrough |
| No crouch | Movement | Toggleable native patch, restored on disable or invalid session |
| No slide fatigue | Movement | Local-player fatigue reset with original cooldown and metadata preserved |
| Pickup range | Movement | Adjustable 1–3× scan range; original values restored after each call |
| Adjustable hitbox | Memory | Adjustable 1–5× native capsule, sphere and box traces; original hits retain priority |
| Fast pickup | Movement | Faster pickup scan timing through the migrated pickup hook |
| Equippable blueprints with tiers | Settings | Native equip / selection / equipped-state hooks; All, Mythic, Legendary, Epic and Common filters |

`Migration/FeatureRuntime.h` installs and publishes the migrated controls. `Security/LicenseRuntime.cpp` verifies and renews the SHAI panel’s signed sessions; migrated feature hooks check its capabilities. Blueprint equipment uses `OblivionSkinHax::DatabaseSnapshot()` and `SelectSkin()` so its existing skin pipeline stays in use. The overlapping legacy hitbox hook is removed from installation.

The imported native profiles target the NPC 1.6.59 ARM64 game build. Startup checks the supported binary and entrypoints before installing the migrated hooks. Pickup and fatigue controls remain disabled while their native hooks are unavailable.

## Panel connection

The client posts to **`https://ethnir.x10.mx/connect.php`**, using the deployed `protocol=2`, `game=CODMGR`, `build=1` contract. It sends the entered key, the existing Android device UUID and a fresh nonce, then verifies the returned RSA/SHA-256 session against the panel’s pinned public key. The signing key ID is `0852889cfc586045360d90b2576a0e1553419397fa20580eb42d4312de0b419f`; it was verified against all three live published release signatures.

Login runs off the render thread. Sessions renew every 60 seconds, with a maximum lease of 180 seconds; rejection or expiry returns the UI to sign-in and disables migrated feature access. The old legacy token / empty-string comparison is removed. Clipboard access preserves the thread’s JNI attachment and releases Java string references. License inputs support keys up to the panel’s 128-byte limit.

The existing live authentication endpoint already supports this client. The separate PHP add-on supplies the new branding editor. No authentication PHP files are replaced by this update. Tests use a temporary signed PHP fixture for successful sign-in, renewal, replay, expiry and revocation. The production HTTP transport and the Android trust callback compiled on the host (with the Cloud proxy CA trust retained) were also checked against the live endpoint with a deliberately invalid random key, receiving the expected panel rejection; no real user key or device slot was used.

## Interface

- A centered, frosted **SHAI 1.1** login in both orientations, replacing the old full-height purple screen and embedded logo.

- Actual downsampled framebuffer blur, dark translucent tint and rounded glass edges, including an MSAA resolve path.
- One sidebar and a page title. Related controls sit in two columns of compact cards that stack on narrow screens.
- Looping library video in the upper sidebar tile, replacing the letter badge.
- Mini brand mark and a complete vertical **SHAI** label, replacing the palette dots.
- Compact controls, touch scrolling, canceled-tap protection, horizontal slider gestures, draggable video tile and a bottom swipe handle. Close the menu, then swipe upward from the handle and release to bring it back with a slide-in animation.
- Existing Visuals, Movement, Aim, Memory, Skins, Home, About and Build content remains reachable.

The layout uses the same separation of panel geometry, widget rendering, and touch input found in NPC’s Lite port. SHAI uses its own frosted surfaces, fonts, and icons. [Lite UI source notes](https://github.com/oonalang/NPC/blob/898c42d7a68b7ea49171b0fccfca3191cfef156c/src/main/jni/Assets/LITE_UI_SOURCES.md)

[Main menu](docs/previews/movement.png) · [Small landscape preview](docs/previews/landscape.png) · [Portrait](docs/previews/portrait.png) · [Aim](docs/previews/trigger.png) · [Blueprint settings](docs/previews/blueprints.png)

## Remote video, logos and label

Upload the three PHP files in [server/license](server/license/README.md) alongside your existing panel configuration, then open `ui-assets-admin.php`. This adds link settings for the menu video, fallback logo, brand mark and vertical label. It saves a separate `data/ui-assets.json` file.

The app reads `https://ethnir.x10.mx/ui-assets.php` once per minute while the menu is visible. By default it inherits the launcher video from `https://ethnir.x10.mx/online-release.php?action=catalog`, including when the new endpoint has not yet been uploaded. The existing catalog supplied `https://i.imgur.com/mlqmE7H.mp4` during verification. Clearing a valid launcher video setting turns video playback off; a failed catalog request retains the previous clip.

The tiny video tile uses a background-decoded 64×64 frame atlas over the entire clip duration, sampled at up to 8 fps and capped at 256 frames. It loops silently, center-crops the source and uploads its atlas once, with no video decoding in the render loop. Supported video links are direct HTTPS `.mp4` / `.webm`, up to 32 MiB and 60 seconds. Logos use direct HTTPS PNG / JPEG links, up to 4 MiB and 2048×2048 source dimensions. Unsupported media falls back to the image or built-in mark.

New links take effect after the next successful refresh and media decode. Existing pixels are reused when their URL is unchanged; use a new URL or version query when replacing content at the same address. Publishing this repository does not upload PHP files to the hosting account.

## Pixel ImGui preview

The Pixel dashboard uses the project's Dear ImGui renderer and Android touch bridge. The compact landscape menu uses the source tree's Home, Visuals, Movement, Aim, Memory, Skins, and Settings pages with their original control groups. In portrait, the panels stack in a scrollable area. Minimize the panel to leave a small **Menu** button in the upper-right corner. The illustrated header and status footer appear on sign-in.

[Dashboard capture](docs/previews/pixel-landscape.png) · [Sign-in capture](docs/previews/pixel-sign-in.png)

Choose **Use demo key** and then **Sign in** to open the offline preview. The **Reduce motion** switch skips the sign-in, dashboard, tab, and dialog transitions. Adjust the preference or sign out from Settings.

The preview keeps control values in memory for its app session. Skins shows an empty catalog, and Recording controls are disabled in this build.

Use SDK 29 and NDK 22.0.7026061 to build the standalone ARM64 preview APK.

```sh
gradle -PpixelPreview=true assembleDebug
```

On Linux, build and capture the same ImGui dashboard with Mesa EGL/GLES headers, JDK JNI headers, a C++17 compiler, and Python Pillow.

```sh
JNI_INCLUDE_DIR="$JAVA_HOME/include" tools/capture-pixel-ui.sh /tmp/shai-pixel
```

The capture compares the source page names, control labels, and slider ranges. It also checks sign-in, retry, dashboard transitions, reduced motion, clear screen margins, navigation, and touch scrolling. It saves landscape and portrait PNGs.

## Build

Use Android NDK **22.0.7026061**, SDK 29, ARM64, C++17 and OpenGL ES 3. Set `ANDROID_NDK_HOME` to the NDK directory, then run:

```sh
"$ANDROID_NDK_HOME/ndk-build" \
  NDK_PROJECT_PATH="$PWD/src/main" \
  APP_BUILD_SCRIPT="$PWD/src/main/jni/Android.mk" \
  NDK_APPLICATION_MK="$PWD/src/main/jni/Application.mk" -j2
```

The default output is `src/main/libs/arm64-v8a/libwhitecrowns.so`, matching `MainActivity`'s library name. The native library contains the game integration. The supplied activity only reports that the library loaded; it is not a game injector. Optional `WC_BUILD_PREVIEW=1` builds `libstudio_preview.so` and the standalone `ImGuiView` JNI bridge instead. That preview is an isolated UI fixture with game data and remote media disabled.

Both native targets were compiled successfully with NDK r22. A complete APK and on-device gameplay / Android media playback were not tested.

## Checks

```sh
tests/run-trigger-tests.sh
tests/run-slide-fatigue-tests.sh
tests/run-migrated-feature-tests.sh
tests/run-currency-display-tests.sh
tests/run-esp-stability-tests.sh
tests/run-ui-assets-tests.sh
PHP=/path/to/php tests/run-panel-tests.sh
python3 tests/ui_assets_panel_test.py --php /path/to/php
```

The panel suite includes signed PHP/C++ round trips, renewal and replay rejection, revocation, device-seat limits, concurrent login, response parsing and authorization expiry. `tests/run-panel-tests.sh --live-invalid-key` additionally checks the deployed HTTPS transport with a deliberately invalid random key.

These suites cover trigger decisions and native profile rejection; pickup / fatigue restoration; hitbox geometry, ownership and callback passthrough; tier filtering and the SkinHax equipment adapter; authorization expiry and sprint metadata; media manifests and loop timing; and PHP authentication, CSRF, atomic saves and preservation of existing license data. Feature and media host tests use AddressSanitizer / UndefinedBehaviorSanitizer. Native game methods in the callback tests are fixtures, so passing them does not establish live gameplay behavior.

ESP checks exercise health layout, Unicode string lifetime, bounded player snapshots, inaccessible memory, crowded-scene vertex limits and match transitions under AddressSanitizer / UndefinedBehaviorSanitizer. See [ESP stability notes](docs/ESP_STABILITY.md) for the fixes and device retest steps.

On Linux with Mesa EGL / GLES development headers, a JDK JNI header, C++17 and Python Pillow:

```sh
JNI_INCLUDE_DIR="$JAVA_HOME/include" tools/capture-ui.sh /tmp/shaiii-ui
```

This renders six menu layouts plus landscape / portrait login, pending and rejected states, and tests all seven sidebar routes, migrated control bindings, slider gestures, scrolling, canceled taps, drag, collapse and upward-swipe restore, pending-login lockout, balanced ImGui stacks, shader execution and multisample framebuffer restoration. Swipe checks cover ignored taps, short and wrong-direction drags, cancellation, rotation, opening animation and Android bottom insets. For the configured clip, the review run supplied `VIDEO_ATLAS` as a raw 1024×576 RGBA atlas of 132 center-cropped 64×64 frames over 16.466667 seconds. Without that optional fixture, captures show the built-in logo.

## Source notices

Existing source and vendor notices from the uploaded ZIP are retained. The adapted glass material includes its [MIT license](third_party/liquid-glass/LICENSE). `ImGui/stb_image.h` is updated to upstream stb_image v2.34 to provide the image metadata API used by the asset loader; its dual public-domain / MIT notice is retained in that header. Public CA certificates embedded in `UI/UiAssetCa.h` are used for HTTPS validation. No hosting configuration, license database, private signing key, media download or build output is committed.
