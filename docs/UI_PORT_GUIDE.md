# How the SHAI UI was ported

This guide explains the UI in SHAIII at `0644640` and gives you a repeatable process for another source archive and UI ZIP. The two attachments are enough to start. The target source supplies the app, controls, and build. The UI ZIP supplies the visual reference.

## What to send next time

Attach your current source and the UI ZIP. If the source is already on GitHub, you can give the repo and branch instead of uploading it again. A screenshot is useful when the ZIP contains several themes or screens. Include the app name, the pages to keep, and the target branch only if you want them changed.

Use this request with your two attachments.

```text
The first attachment is my target app source. The second is the UI reference.

Inspect both. Port the reference layout into my app's existing renderer and input system.
Cover the login, loading, main menu, popups, and collapsed states that apply to my app.
Match the visual structure, spacing, typography, and widgets as closely as the source rights allow.
Use my app's branding and existing assets by default. If the reference uses restricted fonts or
artwork, use original or licensed replacements and tell me what changed.

Keep the current app and library names, working controls, settings, and panel connection unless
I explicitly ask to change them. Bind the restyled controls to the real app settings. Keep the
existing authentication and permission checks. Use temporary fixtures for previews and tests.

Test touch, scrolling, sliders, popups, and phone layouts. Build the normal target and provide a
preview. Report which checks ran on the host and which ran on Android. Keep implementation
comments out of your changes and preserve existing copyright notices and licenses.

Write a Markdown guide explaining how the port works. If I named a repo and branch and asked you
to push, commit there and verify the remote revision. Otherwise, give me the edited source.
```

## Where SHAI started

| Input | How it was used |
| --- | --- |
| `JAYHAXX REBRAND (1).zip` | Target Android project imported as editable source in SHAIII. The original archive remains in Git history. The duplicate ZIP was removed during the ZEON cleanup. |
| `velocity-cs2.zip` | Visual reference for the compact side rail, one-line header, grouped controls, thin sliders, and close spacing. The archive used Windows `xui` and DirectX drawing. |
| `NPC/LITE` at `898c42d` | Worked example of separating a ZIP's drawing geometry from its desktop renderer and binding the result to another app. |
| SHAIII at `0b8496e` | Starting point for the final layout pass. It already had SHAI branding, a compact frosted login, the correct panel connection, and the remote video tile. |
| SHAIII at `0644640` | Final layout checkpoint with denser cards, stacked narrow layouts, verified control interactions, and the comment cleanup. |

Lite was close to its reference because it adapted Celerity's actual frame, controls, and layout measurements. It rebuilt input for Android and translated the sidebar blur into OpenGL ES. Its notes also record which fonts came from the archive and how its Android blur differs from the desktop version. [Lite UI source notes](https://github.com/oonalang/NPC/blob/898c42d7a68b7ea49171b0fccfca3191cfef156c/src/main/jni/Assets/LITE_UI_SOURCES.md)

The first SHAI pass captured several style choices but spread the controls across a large panel. The final pass used Lite's approach more directly. I defined the frame, the column layout, the card geometry, and the widgets as separate parts. Velocity supplied the layout reference. SHAI used its own fonts, icons, and frosted treatment because the Velocity ZIP contained no project license granting permission for a pixel-identical reproduction.

The commit sequence shows the import, initial UI, panel and branding fixes, and final card layout. [SHAIII history at the layout checkpoint](https://github.com/oonalang/SHAIII/commits/06446401e5ef1ed047da9efc854052efeeaccc03) · [Files and verification record](../REDESIGN_FILES.json)

## How the SHAI implementation fits together

| Part | File and role |
| --- | --- |
| Entry point | [Main.cpp](../src/main/jni/Main.cpp) updates input, captures the scene for blur, polls assets, and calls `StudioUI::Draw()` before the ImGui draw data is rendered. |
| Screen selection and bindings | [ApplicationUI.h](../src/main/jni/UI/ApplicationUI.h) chooses sign-in or the menu. Each page passes the existing settings to shared widgets. |
| Menu frame | [CompactPanel.h](../src/main/jni/UI/CompactPanel.h) positions the rail, title, video tile, page area, close action, restore handle, and vertical label. |
| Cards and controls | [StudioComponents.h](../src/main/jni/UI/StudioComponents.h) defines `ControlColumns`, `ControlCard`, toggles, sliders, choices, colors, and shared styling. |
| Login view | [AccessPanel.h](../src/main/jni/UI/AccessPanel.h) draws the license field, paste and remember options, sign-in button, pending state, and errors. |
| Frosted surface | [FrostedGlass.h](../src/main/jni/ImGui/FrostedGlass.h) captures, blurs, and composites the scene while preserving the renderer's GL state. [GlassTiming.h](../src/main/jni/ImGui/GlassTiming.h) limits the capture cadence. |
| Touch | [TouchScroll.h](../src/main/jni/ImGui/TouchScroll.h) tracks press, drag direction, release, and cancellation across child windows and popups. |
| Branding and media | [Branding.h](../src/main/jni/UI/Branding.h), [UiAssets.cpp](../src/main/jni/UI/UiAssets.cpp), and [AssetTextures.h](../src/main/jni/UI/AssetTextures.h) implement the logo, manifest, background media decode, and texture drawing. |
| Preview | [PreviewNative.cpp](../src/main/jni/Preview/PreviewNative.cpp) and [compact_ui_capture.cpp](../tests/compact_ui_capture.cpp) exercise the same layout and widgets with fixture data. |

### Frame, groups, and controls

The frame starts at 704 × 440 logical units, with a 44-unit side rail and a 34-unit header. The UI scale comes from the usable display size and is clamped between `0.85` and `1.35`. The panel fits inside the viewport, starts centered, and stays within bounds when dragged. The video tile is the drag handle. The close button collapses the panel and the bottom SHAI handle reopens it.

The seven rail routes are Home, Visuals, Movement, Aim, Memory, Skins, and Settings. The header shows the current page title. Settings links to About and Build. This leaves one consistent navigation route for the main pages.

`ControlColumns` gives each side its own stack of cards. For example, Movement groups movement controls on the left and Pickup and Travel on the right. Aim groups its mode and crosshair controls together. Settings puts Blueprint tiers in one card and Workspace, Performance, and Rendering in their own cards. When the available content width represents fewer than 490 logical units at the current scale, the layout draws both stacks in one column.

A card measures its content with an ImGui table. Its draw-list channels let the rounded surface and border render behind the widgets after the final bounds are known. The card uses a dark translucent fill to keep labels legible over the blurred panel. This also lets a card grow when a toggle reveals a slider without calculating a second fixed height.

The controls are real ImGui items with custom drawing. Checkboxes use the existing boolean values. Sliders use the current values and ranges. Dropdowns keep their existing selections and popup behavior. The skin page continues to use the existing skin view, and availability checks still decide when a control is disabled. A layout change should leave you able to trace a widget to the same value or callback that the original screen used.

### Frosted glass and touch

The renderer captures the scene before drawing the UI. It downsamples the capture to at most 384 pixels on its longest edge and feeds that texture into a blur pass. For a multisampled framebuffer, it resolves the image at full size before downsampling. The panel draws the blurred scene with a dark tint and rounded edges. The card fills then add contrast on top of that glass. The capture restores GL state afterward so the rest of the app can keep drawing.

To verify that an implementation is actually frosted, render it over a checkerboard or other high-contrast scene. Edges behind the panel should soften while edges outside stay sharp. Test this with the actual shader. A flat background is insufficient for judging blur quality.

Touch handling begins when the pointer is pressed. A release with little movement can activate a control. A vertical drag pans the scrollable area and cancels the pending activation. Horizontal slider movement changes the value. A canceled touch clears the active item. The preview exercises the same widgets with taps and drags through ImGui, so moving a card does not require remapping its setting.

### Login and branding

The earlier login screen still used the legacy panel address and response format. The corrected client uses the deployed SHAI signed-session service. The centered login view starts authentication on a worker, disables duplicate submissions while waiting, and displays the returned error. The runtime verifies the signed response and controls whether the main menu opens. An expired session returns to sign-in. Those are the behaviors to preserve when restyling the login. [Panel and build details](../README.md#panel-connection)

The visible name and icon are SHAI, including the login, Home, app resources, and collapsed handle. I aligned the NDK module name in `Android-game.mk` with the existing `System.loadLibrary("whitecrowns")` call so the output is `libwhitecrowns.so`. Treat the user-facing name, package ID, and library filename as separate values during a rebrand.

The upper rail tile prefers the configured video, then a configured fallback image, then the built-in SHAI mark. The bottom uses a small mark and a vertical label that defaults to `SHAI`. The label is drawn before rotating its glyph vertices so it remains inside the panel's text clip. That fixed a clipped first letter in earlier renders.

The app reads the optional branding manifest while the menu is visible. Its default is to inherit the launcher video from the existing catalog. The Android media worker samples frames into a 64 × 64 thumbnail atlas, and the renderer selects and loops frames from the cached texture. This keeps download and decode away from the draw loop. The logo and label settings have a separate PHP add-on. Existing app keys and the license panel continue to use their own session flow. [Branding add-on and media limits](../server/license/README.md)

The three services serve separate parts of the UI. `connect.php` handles sign-in. `online-release.php?action=catalog` supplies the existing launcher video. `ui-assets.php` supplies optional branding settings. Check which service produced an error before editing the client. For example, a rejected key comes from the sign-in service, while an unavailable logo can fall back to the built-in mark.

## How to port the next ZIP

### 1. Establish the target and the baseline

Find the project root and the build files in your source. Check the selected Git branch, any pending edits, the normal app entry point, and which renderer draws the login and main UI. If the source is archived, extract it separately, then import the actual project into the selected repo. Keep the archive and experiment files outside the build inputs. For a Git project, record the starting commit and capture the old screens before editing.

A good baseline tells you which build already works, the exact artifact the launcher loads, and where the current settings and permissions live. This prevents fixing a demo screen while the real app still shows a previous interface.

### 2. Inventory the reference before changing the renderer

Find the outer frame, navigation structure, card bounds, widgets, typography, colors, imagery, and interactive states in the ZIP. Inspect the reference source where it is available. A screenshot can help measure proportions and identify the intended theme. Check the rights for the code, graphics, and fonts individually. For a reference you own or have permission to reproduce, compare screenshots at the same viewport and scale. Use a distinct visual treatment when the reference rights are unclear.

List the visual details you are carrying across. For this project those details were a slim rail, a short header, clustered cards, small controls, and restrained spacing. Write down which behaviors belong to the target app, such as login, media URLs, preferences, disabled states, and navigation. That is the boundary between the UI reference and your app.

### 3. Build the frame, then reconnect each page

Start with the window, padding, sidebar, header, spacing, typography, and a representative card. Keep one layout path that can also adapt to narrow screens. Implement a reusable toggle, slider, dropdown, and button before lifting whole pages into the layout.

For each page, map the visible label to the existing setting or action and carry over its valid range, default, and enabled condition. Reuse the target's input lifecycle and permission checks. Port a desktop effect by translating its draw geometry and shader to the target renderer. Cover the signed-out view, pending and denied states, popups, and the close and restore actions as part of the same product flow.

### 4. Compare the normal app against the reference

| Check | Pass condition |
| --- | --- |
| Layout and proportions | The rail, header, groups, fonts, and control sizes line up with the intended design at the chosen test viewport. Narrow screens can reach every setting. |
| Touch and navigation | Taps select the right page. A swipe scrolls without committing a tap. Slider drags remain bounded and touch cancellation leaves values alone. Close and restore both work. |
| Real bindings | Toggling and sliding change the intended existing setting. Unavailable controls and permission states behave as before. |
| Login and errors | Startup, pending sign-in, rejection, the authenticated menu, and session expiry follow the intended screens and branding. Verify the intended service if login changed. |
| Video and images | The tile draws with the configured media and falls back cleanly when it is unavailable. Check both rendered frames and the actual platform decoding path if a device is available. |
| Branding | Inspect the app label, launcher icon, login, errors, Home, rail, restore handle, and asset defaults for the intended name. |

Use the same app entry point and real renderer during verification. Compare at normal landscape, small landscape, and portrait sizes. SHAI's host runs used 1280 × 720, 640 × 360, and 360 × 720. Review before and after screenshots side by side at matching sizes. Use the same font files, backdrop, and expected states during a visual match so those variables do not hide layout differences.

### 5. Build, record the checks, and hand over the right artifact

For SHAIII, the production build uses NDK `22.0.7026061`, SDK 29, ARM64, C++17, and OpenGL ES 3. From the repo root, use the project entry point with `ANDROID_NDK_HOME` set.

```sh
"$ANDROID_NDK_HOME/ndk-build" \
  NDK_PROJECT_PATH="$PWD/src/main" \
  APP_BUILD_SCRIPT="$PWD/src/main/jni/Android.mk" \
  NDK_APPLICATION_MK="$PWD/src/main/jni/Application.mk" -j2
```

The output is `src/main/libs/arm64-v8a/libwhitecrowns.so`. Passing `WC_BUILD_PREVIEW=1` builds the separate `libstudio_preview.so` preview target. Label the build you deliver so the user can tell a UI preview, native library, and APK apart.

For a local capture on Linux, use C++17, a JDK JNI header, Mesa EGL and GLES development headers, and Python Pillow. Set `EGL_INCLUDE_DIR` separately if EGL and GLES headers are outside the default include path.

```sh
JNI_INCLUDE_DIR="$JAVA_HOME/include" tools/capture-ui.sh /tmp/shaiii-ui
```

The capture runs layout and interaction checks in the production UI code with fixture data. SHAI used an optional `VIDEO_ATLAS` fixture to capture the configured logo video. The existing fixture expects 132 frames in a 1024 × 576 raw RGBA atlas with 16 columns of 64 × 64 tiles. For another clip, update the fixture's frame count, duration, and dimensions together. The host fixture verifies frame drawing and looping. An Android build with the actual decoder is needed to verify media playback on a device.

Run the suites that cover changed code. The capture exercises the menu and sign-in states, navigation, scrolling, touches, sliders, and GL state restoration. When changing the panel client or branding manifest, run the corresponding checks with PHP available.

```sh
tests/run-ui-assets-tests.sh
PHP=/path/to/php tests/run-panel-tests.sh
python3 tests/ui_assets_panel_test.py --php /path/to/php
git diff --check
```

At `0644640`, the production and preview ARM64 builds passed. The host UI and panel suites passed, including card stacking, touch interaction, and framebuffer handling. The host preview used the configured video atlas. Physical ARM64 sign-in with a real key, gameplay, and on-device playback remained unverified at that checkpoint.

Review the source diff for new implementation comments before committing. Keep the rationale in Markdown and preserve original license notices. For SHAI, the audit compared the current source to the unpacked baseline at `78d22a1`, with third-party notices and the certificate bundle preserved. The earlier implementation comments had already been removed at `0644640`.

Commit the edited source and documentation to the intended branch. If a push was requested, confirm the remote points to the expected commit. Hand over the screen captures, matching artifact if built, and the checks that actually passed. Record source ZIP provenance and any differences from the reference in the guide so the next port can start from a verified baseline.

[Movement preview](previews/movement.png) · [Small landscape preview](previews/landscape.png) · [Portrait preview](previews/portrait.png) · [Login preview](previews/login.png)
