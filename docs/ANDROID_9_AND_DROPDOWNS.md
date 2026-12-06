# Android 9 compatibility and larger dropdowns

This update targets the `OPTIMIZED` branch after `46a9ed7`. It changes dropdown sizing and Android runtime compatibility. No code comments were added.

## Dropdowns

All shared dropdowns now have a minimum 48-pixel field and option-row height. Their text is at least 16 pixels, with centered option labels, more padding, a larger arrow and selection mark, and a wider scrollbar. Popup width accommodates its labels and is clamped to the usable display. A popup opens above or below its field according to available space; overflowing options remain scrollable.

The previous popup font applied the UI scale in addition to the scale inherited from its parent window. On smaller displays this made the option text shrink twice. Popup scaling now compensates for the inherited font scale and uses the intended readable size.

The shared component covers ESP presentation, trigger mode, crosshair style, Auto Track targets, aim target/activation and blueprint tiers. Blueprint tiers remain a multi-select dropdown: selecting an option keeps it open, while swiping scrolls without changing selections.

## Android 9

Android 9 is **API 28**. The existing manifest, Gradle configuration and NDK build already use API 21 as their minimum. Those minimums are retained. The native ABI remains **arm64-v8a**, matching the 64-bit game integration and its native profiles.

Runtime calls now account for APIs introduced after Android 9:

| Component | Android 9 behavior |
| --- | --- |
| Main UI and ESP | Use the existing EGL/OpenGL ES 3 rendering path. |
| Maximum frame rate | Request the 99,999 FPS software ceiling through the game/Unity path. Display-mode queries are informational. Skip `Surface.setFrameRate`, which requires API 30. |
| Activity lookup | Try Unity's public `currentActivity` first. The legacy lookup checks each JNI operation, clears failures and bounds iteration. A restricted or missing activity returns safely. |
| Recording exclusion | Disabled below API 29 with an explanation in the UI. A failed separate-layer render falls back to normal overlay drawing rather than making the menu disappear. |
| Preview swipe handle | Use the system-window bottom inset on Android 9. Android 10 gesture-inset calls are isolated in a guarded helper class. |

The activity lookup uses a scoped JNI local-reference frame. It returns one valid local activity reference and releases intermediate references, including on restricted-field and missing-method paths. The Android version is read from the public system property, without adding a dependency on a newer native API.

Android 9 support here means an ARM64 device/process with OpenGL ES 3 and the supported game build. It does not add 32-bit game profiles or change the native game version. Display policy, hardware refresh rate, thermal state and game/GPU load still determine delivered FPS.

## Validation

The production and standalone-preview ARM64 libraries were built with NDK r22. Their required libraries and strong imports were compared with the NDK's API 28 exports; both audits pass with no missing strong symbols or text relocations. The checker was also run against a small API 29 probe and correctly rejected `ASurfaceControl_createFromWindow` for API 28.

Run the native compatibility fixture with JNI headers available:

```sh
JNI_INCLUDE_DIR=/path/to/jni/includes tests/run-android-compatibility-tests.sh
```

The fixture exercises the actual activity helper with simulated JNI results: public Unity lookup, legacy lookup, restricted fields, missing fields, local-frame failure and exception cleanup. It also confirms that API 28/29 never look up API 30 surface methods and that Unity target application/restoration continues to work when the surface path is unavailable. AddressSanitizer and UndefinedBehaviorSanitizer are enabled.

Audit a built production library:

```sh
python3 tools/check-android-compatibility.py /path/to/libwhitecrowns.so \
  --ndk /path/to/android-ndk-r22 --api 28 --output android-api28.json
```

The checker uses `readelf` and the NDK's ARM64 API stubs. It validates native link dependencies; it does not execute a game or inspect every dynamically looked-up Java API.

`tools/capture-ui.sh` exercises the actual ImGui dropdowns at 1280×720, 1280×576, 640×360 and 360×720. It checks minimum touch heights, actual inherited font size, screen/bottom-inset bounds, multi-select persistence and touch scrolling without accidental selection. Existing sidebar, swipe handle, crosshair, login, glass-shader and feature-binding checks remain enabled.

The Java sources compile against the Android 10 SDK, and the host APK is packaged with API 21 as its minimum and API 29 as its target. Packaging/signature checks establish install-format compatibility; no Android 9 phone or emulator was used to verify installation or live gameplay.

## Device check

On an ARM64 Android 9 device, check library loading, login, video assets, swipe-menu input and dropdown tapping/scrolling. Confirm that the bottom handle clears a visible navigation bar. Enable Maximum frame rate and verify that no missing-method exception appears. Exercise ESP through several MP/BR matches. Recording exclusion should remain unavailable on Android 9, with the main UI continuing to render normally.
