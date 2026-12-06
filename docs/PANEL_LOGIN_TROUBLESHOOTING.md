# Panel login HTTP failures

The `OPTIMIZED` login endpoint remains `https://ethnir.x10.mx/connect.php`. Its URL, signed-session protocol, audience, build identifier and verification key match `main`. The optimization commit did not alter the login transport.

The reported Android screenshot showed an HTML/non-protocol HTTP 404 response. Host checks with a deliberately invalid random key received the expected HTTP 403 JSON rejection, including when compiling the Android trust callback on the host. These checks establish reachability from the test environment; they do not reproduce or resolve the device-specific 404.

## Follow-up changes

JNI startup initializes curl before starting the runtime workers. The login worker and remote-asset worker also share the same thread-safe, one-time `curl_global_init` result before creating any easy handles. The bundled libcurl predates versions with thread-safe global initialization, so relying on simultaneous implicit initialization was unsafe. Initialization failure prevents both workers from making a request.

Login uses HTTP/1.1 explicitly and sends `Accept: application/json` and `Cache-Control: no-cache`. The signed-v2 form fields remain unchanged. TLS peer/host checks and signed-session verification remain enabled. Login requests continue to reject redirects rather than forwarding credentials elsewhere.

A 404 or 410 response without a valid protocol envelope now reports that the login endpoint was not found. An HTTP redirect without a protocol envelope reports the redirect status. These infrastructure failures are transient: an initial failed login grants no access, while a previously verified session can remain valid only until its existing signed expiry. A proper JSON key rejection, including one with HTTP 404, remains an explicit rejection.

On Android, failed requests write a bounded diagnostic under the `SHAI-Panel` logcat tag. It contains the configured endpoint, HTTP status, curl result code, content type and peer IP. It does not log the key, serial/device identifier, nonce, request body, response body or session signature.

## If the device still reports 404

Retry with the updated library. Capture the `SHAI-Panel` diagnostic immediately after an unsuccessful attempt:

```sh
adb logcat -s SHAI-Panel
```

The peer IP and content type help distinguish the intended PHP endpoint from a hosting error page or a different network route. Compare the same attempt on the device's normal connection and another connection if needed. A working host probe alone cannot establish which server response the device received.

## Verification

The panel runner checks concurrent initialization from separate translation units, shared initialization failures, HTTP failure classes, JSON rejection semantics, signed-session expiry and fixture server behavior. Its optional `--live-invalid-key` probe sends no real user key or device binding. The media suite checks asset parsing and fallback behavior. The production ARM64 build checks the actual Android logging and bundled curl headers/libraries.
