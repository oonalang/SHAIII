# UI asset panel add-on

Upload only these files to the directory containing the current `config.php` and `online-release.php`:

- `ui-assets-admin.php` — authenticated settings page
- `ui-assets-lib.php` — validation and separate asset-settings storage
- `ui-assets.php` — public, read-only app manifest

Open `https://ethnir.x10.mx/ui-assets-admin.php`. It uses the existing `licencepanel` session and the `admin_user` / `admin_hash` entries in `config.php`; the hash must be compatible with PHP's `password_verify()`. It does not require or replace the existing `lib.php`, library page, configuration, signing keys or license store. PHP 7.4+ is required; PHP 8 is recommended.

The page provides:

1. **Menu logo video** — inherit the launcher clip from the library panel, or use a separate direct HTTPS MP4 / WebM link.
2. **Fallback logo** — direct HTTPS PNG / JPEG link, displayed when no usable video is available.
3. **Brand mark and vertical label** — separate PNG / JPEG logo and a label such as `EXTREME`.

Keep **Use the current launcher video from the library panel** selected to reuse the clip already configured there. Saving an empty separate video link with inheritance off disables the video. Image links may be empty to use the built-in mark.

Save the form once. The server creates `data/ui-assets.json` under the same directory, using a lock and atomic replacement. PHP needs write access to that directory. The app refreshes the manifest while its menu is visible, at most once per minute, then downloads and decodes changed media in the background. No application rebuild is needed when changing the links.

Videos must be direct HTTPS `.mp4` / `.webm` links, at most 32 MiB and 60 seconds. Images must be direct HTTPS `.png`, `.jpg` or `.jpeg` links, at most 4 MiB and 2048×2048 pixels. Video is a silent, center-cropped 64×64 thumbnail loop sampled at up to 8 fps, capped at 256 frames. Change the URL or add a version query when replacing a file at the same address.

After upload, `ui-assets.php` should return JSON with `schema: 1` and the saved fields. These three files do not deploy themselves when the GitHub source is pushed.
