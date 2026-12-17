# ZEON visual changes

The app label, project display name, sign-in copy, fallback logo and default sidebar label now use ZEON. The fallback mark is a simple Z. The existing sidebar, cards, navigation, spacing and gestures are retained.

Controls use neutral backgrounds and smaller corner radii. The branding editor uses flat surfaces, thin borders and visible keyboard focus. Its fields and save behavior remain the same.

Existing saved panel branding overrides these defaults. A saved SHAI label or uploaded logo will continue to appear until its owner changes that setting.

The redundant original source ZIP was removed from the working tree. It included generated build files and remains recoverable from Git history. No generated files were found in the tracked editable source. Ignore rules now also cover native build caches, IDE metadata and Python caches. Original contributor and third-party license notices remain intact.

Authentication now uses https://shaii.x10.mx/connect with signed session protocol v2. See [ZEON authentication](ZEON_AUTHENTICATION.md). Media endpoints and verification keys are unchanged. The GitHub repository name and Android package identifier remain unchanged.

The downloadable patch contains only the visual and cleanup changes. It does not contain a full source tree or compiled application.
