<?php
declare(strict_types=1);
$config = require __DIR__.'/config.php';
require __DIR__.'/ui-assets-lib.php';
session_set_cookie_params(['samesite'=>'Lax','httponly'=>true,'secure'=>!empty($_SERVER['HTTPS'])]);
session_name('licencepanel');session_start();
if (empty($_SESSION['csrf'])) $_SESSION['csrf']=bin2hex(random_bytes(16));
$csrf=$_SESSION['csrf'];$error='';$saved=false;
function asset_h(string $value): string {return htmlspecialchars($value,ENT_QUOTES,'UTF-8');}
function asset_login(string $user,string $pass): bool {
    global $config;
    $expected=(string)($config['admin_user']??'');$hash=(string)($config['admin_hash']??'');
    return $expected!=='' && $hash!=='' && hash_equals($expected,$user) && password_verify($pass,$hash);
}
if (($_SERVER['REQUEST_METHOD']??'GET')==='POST') {
    if (!is_string($_POST['csrf']??null) || !hash_equals($csrf,$_POST['csrf'])) {http_response_code(403);exit('Please reload the page and try again.');}
    $action=$_POST['action']??'';
    if ($action==='login') {
        if (asset_login((string)($_POST['user']??''),(string)($_POST['pass']??''))) {
            session_regenerate_id(true);$_SESSION['in']=true;
            header('Location: ui-assets-admin.php',true,303);exit;
        }
        $error='Wrong username or password.';
    } elseif ($action==='save') {
        if (empty($_SESSION['in'])) {http_response_code(401);exit('Sign in first.');}
        try {
            ui_assets_save(['use_launcher_video'=>isset($_POST['use_launcher_video']),
                'logo_video_url'=>$_POST['logo_video_url']??'', 'logo_image_url'=>$_POST['logo_image_url']??'',
                'brand_logo_url'=>$_POST['brand_logo_url']??'', 'brand_label'=>$_POST['brand_label']??'EXTREME']);
            $saved=true;
        } catch (Throwable $exception) {$error=$exception->getMessage();}
    }
}
try {$assets=ui_assets_read();} catch (Throwable $exception) {$assets=ui_assets_defaults();$error=$exception->getMessage();}
?><!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>UI assets · EXTREME</title><style>
:root{font-family:Inter,system-ui,sans-serif;color:#211b32;background:#eee7ff;line-height:1.5}*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at top,#fff 0,transparent 60%),#eee7ff}main{max-width:850px;margin:auto;padding:32px 18px 64px}header{display:flex;align-items:center;justify-content:space-between;margin-bottom:22px}h1{font-size:26px;letter-spacing:-.7px;margin:0}h2{font-size:19px;margin:0 0 8px}p{color:#71667f;margin:8px 0 18px}a{color:#7051c8;text-decoration:none}.card{padding:26px;margin:18px 0;background:#ffffffb8;border:1px solid #fff;border-radius:28px;box-shadow:0 18px 48px #b2a1db26}label{display:block;margin-top:20px;color:#51475d}input[type=url],input[type=text],input[type=password]{font:inherit;width:100%;padding:14px 16px;margin-top:7px;border:1px solid #e6dff2;border-radius:16px;box-shadow:inset 0 3px 10px #b7a4d916;background:#faf7ff;color:#312642}input[type=checkbox]{accent-color:#8c43ed;margin-right:9px}button{font:inherit;font-weight:600;border:0;border-radius:17px;background:linear-gradient(135deg,#ad68ff,#7b31d8);color:white;padding:14px 23px;margin-top:23px;box-shadow:0 7px 22px #8c43ed30;cursor:pointer}.note{padding:13px 17px;border-radius:15px;background:#e2d7fa}.bad{background:#ffe3e9;color:#8e2240}.good{background:#dff5e8;color:#205c38}.preview{display:flex;gap:18px;align-items:center;margin-top:16px;min-height:70px}.preview img,.preview video{width:96px;height:80px;object-fit:cover;border-radius:14px;background:#e7def3}.brand{writing-mode:vertical-rl;transform:rotate(180deg);font-weight:700;letter-spacing:3px;color:#8663bd;font-size:12px;max-height:130px}.hint{font-size:13px;color:#85788f}.footer{position:sticky;bottom:14px;text-align:right}.footer button{margin:0}@media(max-width:550px){main{padding:20px 14px 45px}.card{padding:23px;border-radius:25px}header{align-items:flex-start;gap:12px}h1{font-size:24px}}
</style></head><body><main>
<header><div><h1>UI assets</h1><span class="hint">EXTREME · Menu branding</span></div><a href="online-libraries.php">Library panel ↗</a></header>
<?php if ($error!==''): ?><p class="note bad" role="alert"><?=asset_h($error)?></p><?php endif ?>
<?php if ($saved): ?><p class="note good" role="status">Asset links saved. Open menus check for updates within a minute.</p><?php endif ?>
<?php if (empty($_SESSION['in'])): ?>
<section class="card"><h2>Sign in</h2><p>Use the same admin account as the library panel.</p><form method="post">
<input type="hidden" name="csrf" value="<?=asset_h($csrf)?>"><input type="hidden" name="action" value="login">
<label>Username<input type="text" name="user" autocomplete="username" required></label><label>Password<input type="password" name="pass" autocomplete="current-password" required></label><button>Sign in</button>
</form></section>
<?php else: ?>
<form method="post" id="assets-form"><input type="hidden" name="csrf" value="<?=asset_h($csrf)?>"><input type="hidden" name="action" value="save">
<section class="card"><h2>Menu logo video</h2><p>The small logo tile plays a silent loop. Update its link here without rebuilding the app.</p>
<label><input type="checkbox" name="use_launcher_video" id="use-launcher" <?=$assets['use_launcher_video']?'checked':''?>>Use the current launcher video from the library panel</label>
<label>Separate video link<input type="url" name="logo_video_url" id="logo-video" value="<?=asset_h($assets['logo_video_url'])?>" placeholder="https://…/clip.mp4"></label>
<p class="hint">Direct HTTPS MP4 or WebM, up to 32 MiB and 60 seconds. With launcher video off, leave this blank to use the image below.</p>
<div class="preview"><video id="video-preview" muted loop playsinline controls preload="none"></video><span class="hint" id="video-caption">Video preview</span></div></section>
<section class="card"><h2>Logo image</h2><p>Shown while the video loads, or when video is turned off.</p>
<label>Image link<input type="url" name="logo_image_url" id="logo-image" value="<?=asset_h($assets['logo_image_url'])?>" placeholder="https://…/logo.png"></label>
<div class="preview"><img id="logo-preview" alt="Logo preview" hidden><span class="hint">PNG or JPEG · up to 4 MiB</span></div></section>
<section class="card"><h2>Sidebar brand</h2><p>A mini logo and vertical label appear below the navigation icons.</p>
<label>Brand logo link<input type="url" name="brand_logo_url" id="brand-image" value="<?=asset_h($assets['brand_logo_url'])?>" placeholder="https://…/brand.png"></label>
<label>Vertical label<input type="text" name="brand_label" id="brand-label" maxlength="24" pattern="[A-Z0-9 _-]{1,24}" value="<?=asset_h($assets['brand_label'])?>" required></label>
<p class="hint">Leave the logo link empty to use the built-in X mark.</p><div class="preview"><img id="brand-preview" alt="Brand logo preview" hidden><span class="brand" id="brand-text"><?=asset_h($assets['brand_label'])?></span></div>
</section><div class="footer"><button>Save asset links</button></div></form>
<script>
let launcher='';
const field=id=>document.getElementById(id);
function safe(value){try{const url=new URL(value);return url.protocol==='https:'&&!url.username&&!url.password?url.href:'';}catch{return '';}}
function refresh(){const video=field('video-preview'),url=safe(field('use-launcher').checked?launcher:field('logo-video').value);if(video.getAttribute('src')!==url){video.pause();video.removeAttribute('src');if(url)video.src=url;video.load();}field('logo-video').readOnly=field('use-launcher').checked;field('video-caption').textContent=url?'Silent looping preview':'No video link';for(const pair of [['logo-image','logo-preview'],['brand-image','brand-preview']]){const image=field(pair[1]),src=safe(field(pair[0]).value);image.hidden=!src;if(src)image.src=src;else image.removeAttribute('src');}field('brand-text').textContent=field('brand-label').value;}
field('assets-form').addEventListener('input',refresh);refresh();
fetch('online-release.php?action=catalog',{cache:'no-store'}).then(r=>r.ok?r.json():null).then(data=>{launcher=data?.video?.url||'';refresh();}).catch(()=>{});
</script>
<?php endif ?></main></body></html>
