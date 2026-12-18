# ZEON authentication

The app sends license requests to `https://shaii.x10.mx/connect`. This CodeIgniter panel uses `/connect`, without the `.php` suffix used by the previous host.

Requests retain `protocol=2`, `game=CODMGR`, `build=1`, the entered license key, the existing device serial and a fresh nonce. Responses must contain the signed `data.payload` and `data.sig` session. The legacy token-only response is still rejected.

The panel implementation in `oonalang/Panell/app/Libraries/PanelLeaseV2.php` declares the same public key ID already pinned in the app. The client keeps TLS certificate verification, RSA/SHA-256 signature verification, nonce and device binding, renewal and expiry checks. No server credentials or private signing keys are included.

The public `/connect` endpoint responded over HTTPS. A randomly generated invalid key was rejected with the panel's incorrect-key response. A deliberately invalid nonce was rejected as an invalid secure-session request. No real user key or new device slot was used. The signing implementation and authentication controller were inspected in the connected panel repository.

A successful sign-in with a real license key and an Android device session remain unverified. If the panel reports that signed licensing is unavailable, its hosting administrator must configure the existing server-side signing key. The app does not disable verification or fall back to legacy tokens.

Remote video and logo settings use separate endpoints and are unchanged by this authentication update. Existing keys must belong to the panel's `CODMGR` game category. Main.cpp and custom patches are unchanged.

Session and runtime tests passed under AddressSanitizer and UndefinedBehaviorSanitizer. Both the host HTTP transport and the Android trust callback compiled on the host passed their live invalid-key checks against the new endpoint. The transport also passed an ARM64 Android NDK syntax check. The PHP server test suite and a complete APK build were not run for this client-only change.

The generic verification failure now reports the rejected check. Messages distinguish an incompatible signed-session format, a different signing-key ID, a signature failure, a clock difference, expired or invalid session limits, a timeout and a response for another login. Clock errors are reported only after signature verification succeeds. Error messages contain no license key, device serial, nonce, payload or signature. Rejection conditions, the pinned signing key and the 30-second clock tolerance are unchanged.

The ZEON screenshot confirms the updated UI is running. The screenshot's generic error alone does not identify the rejected check. This update improves failure reporting and does not establish that the device login problem is resolved.
