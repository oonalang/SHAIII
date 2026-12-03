# EXTREME · SHAIII

SHAIII's uploaded `JAYHAXX REBRAND (1).zip` is extracted here as an editable Android project. The original ZIP remains unchanged. The feature migration comes from `oonalang/NPC`, branch `SHAI-REUI-IMPORT`, commit `8a418713e66d1c70b1be66e7d1b287b8b8c16856`, and is adapted to SHAIII's existing configuration, login and SkinHax runtime.

![Frosted movement page](docs/previews/movement.png)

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

`Migration/FeatureRuntime.h` installs and publishes the migrated controls. `Migration/AccessBridge.cpp` uses SHAIII's authenticated session. Blueprint equipment uses `OblivionSkinHax::DatabaseSnapshot()` and `SelectSkin()` so its existing skin pipeline stays in use. The overlapping legacy hitbox hook is removed from installation.

The imported native profiles target the NPC 1.6.59 ARM64 game build. Startup checks the supported binary and entrypoints before installing the migrated hooks. Pickup and fatigue controls remain disabled while their native hooks are unavailable.

## Interface

- Actual downsampled framebuffer blur, dark translucent tint and rounded glass edges, including an MSAA resolve path.
- One sidebar with a page title; the duplicate top navigation is no longer rendered.
- Looping library video in the upper sidebar tile, replacing the letter badge.
- Mini brand mark and a complete vertical **EXTREME** label, replacing the palette dots.
- Compact controls, touch scrolling, canceled-tap protection, horizontal slider gestures, draggable video tile and collapse / restore.
- Existing Visuals, Movement, Aim, Memory, Skins, Home, About and Build content remains reachable.

The layout adapts Velocity's spacing, accent and compact rail to the project's ImGui / OpenGL ES renderer. Velocity's Windows DirectX renderer is not linked.

[Small landscape preview](docs/previews/landscape.png) · [Aim](docs/previews/trigger.png) · [Blueprint settings](docs/previews/blueprints.png)

## Remote video, logos and label

Upload the three PHP files in [server/license](server/license/README.md) alongside your existing panel configuration, then open `ui-assets-admin.php`. This adds link settings for the menu video, fallback logo, brand mark and vertical label. It saves a separate `data/ui-assets.json` file.

The app reads `https://ethnir.x10.mx/ui-assets.php` once per minute while the menu is visible. By default it inherits the launcher video from `https://ethnir.x10.mx/online-release.php?action=catalog`, including when the new endpoint has not yet been uploaded. The existing catalog supplied `https://i.imgur.com/mlqmE7H.mp4` during verification. Clearing a valid launcher video setting turns video playback off; a failed catalog request retains the previous clip.

The tiny video tile uses a background-decoded 64×64 frame atlas over the entire clip duration, sampled at up to 8 fps and capped at 256 frames. It loops silently, center-crops the source and uploads its atlas once, with no video decoding in the render loop. Supported video links are direct HTTPS `.mp4` / `.webm`, up to 32 MiB and 60 seconds. Logos use direct HTTPS PNG / JPEG links, up to 4 MiB and 2048×2048 source dimensions. Unsupported media falls back to the image or built-in mark.

New links take effect after the next successful refresh and media decode. Existing pixels are reused when their URL is unchanged; use a new URL or version query when replacing content at the same address. Publishing this repository does not upload PHP files to the hosting account.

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
tests/run-ui-assets-tests.sh
python3 tests/ui_assets_panel_test.py --php /path/to/php
```

These suites cover trigger decisions and native profile rejection; pickup / fatigue restoration; hitbox geometry, ownership and callback passthrough; tier filtering and the SkinHax equipment adapter; authorization expiry and sprint metadata; media manifests and loop timing; and PHP authentication, CSRF, atomic saves and preservation of existing license data. Feature and media host tests use AddressSanitizer / UndefinedBehaviorSanitizer. Native game methods in the callback tests are fixtures, so passing them does not establish live gameplay behavior.

On Linux with Mesa EGL / GLES development headers, a JDK JNI header, C++17 and Python Pillow:

```sh
JNI_INCLUDE_DIR="$JAVA_HOME/include" tools/capture-ui.sh /tmp/shaiii-ui
```

This renders five layouts and tests all seven sidebar routes, migrated control bindings, slider gestures, scrolling, canceled taps, drag, collapse / restore, balanced ImGui stacks, shader execution and multisample framebuffer restoration. For the configured clip, the review run supplied `VIDEO_ATLAS` as a raw 1024×576 RGBA atlas of 132 center-cropped 64×64 frames over 16.466667 seconds. Without that optional fixture, captures show the built-in logo.

## Source notices

Existing source and vendor notices from the uploaded ZIP are retained. The adapted glass material includes its [MIT license](third_party/liquid-glass/LICENSE). `ImGui/stb_image.h` is updated to upstream stb_image v2.34 to provide the image metadata API used by the asset loader; its dual public-domain / MIT notice is retained in that header. Public CA certificates embedded in `UI/UiAssetCa.h` are used for HTTPS validation. No hosting configuration, license database, private signing key, media download or build output is committed.
