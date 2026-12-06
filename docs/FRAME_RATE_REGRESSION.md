# Display-report FPS regression

The frame-rate changes in `46a9ed7`, retained by `3e3cc92`, introduced a software limit that was absent from the earlier `OPTIMIZED` build.

## Cause

`migration::Tick` copied `frame_rate::displayMaximum` into both regular and Ultra FPS requests. That value came from Android's display-mode query, which can return the current 60 Hz rate when higher modes are not exposed for the active resolution or a mode query is unavailable. An enabled Maximum frame rate toggle therefore requested **60 FPS** from the game and Unity in that case. The Android surface path also sent a 60 FPS preference. The earlier build's FPS getter requested **360 FPS**.

The display report was being treated as the unlock limit. This was a regression in the integration; it was not evidence that affected devices lacked 120 Hz capability.

## Correction

- `MaximumOptions` supplies the requested engine ceiling independently of reported display modes. The repair restored 360 FPS; the later runtime update raises the engine request to 99,999 FPS with a separate 360 FPS presentation hint.
- The game FPS callbacks, MP/BR device fields and Unity target setter receive that request when Maximum frame rate is enabled.
- The Android surface preference requests 360 FPS rather than substituting the reported display Hz. Disabling the feature clears that preference and restores the latest native game target.
- The display value is named `reportedDisplayMaximum` and is used for reporting only. Unknown, 60, 90, 120, 144, 165 and 240 Hz reports do not reduce the maximum-FPS request.
- The UI labels the requested ceiling and Android's refresh report separately. Its measured FPS counter continues to show actual frame timing.
- Android 9 keeps the game/Unity path and skips the unavailable API 30 surface method.

The original repair restored the older build's software ceiling. The subsequent higher request and scheduling changes are documented in [the runtime review](SMOOTH_RUNTIME_REVIEW.md). Neither change asserts that a device delivers the requested ceiling or that live gameplay has been measured.

## Validation

Run the focused sanitizer fixtures:

```sh
JNI_INCLUDE_DIR=/path/to/jni/includes tests/run-frame-rate-tests.sh
```

The fixtures cover actual settings publication, both FPS getters, MP/BR fields, Unity setter interception, preservation of explicit custom targets, disable/license restoration and metadata forwarding. Simulated 60 Hz and failed Android display queries exercise the actual pacing controller: the engine retains its configured ceiling and the API 30 surface requests 360, repeated calls remain throttled and disabling sends a zero surface preference. The API 28 fixture confirms that Android 9 retains the engine request without calling the newer surface API.

Production and preview ARM64 builds, the EGL/GLES UI interaction suite and the API 28 native-import audit are also checked. These are host fixtures and cross-compilation checks; no physical phone or live MP/BR session was measured.
