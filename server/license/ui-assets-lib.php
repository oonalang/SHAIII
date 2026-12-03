<?php
declare(strict_types=1);

function ui_assets_defaults(): array {
    return ['use_launcher_video'=>true,'logo_video_url'=>'','logo_image_url'=>'',
        'brand_logo_url'=>'','brand_label'=>'EXTREME'];
}
function ui_assets_url(string $url, bool $video): bool {
    if ($url === '') return true;
    if (strlen($url)>2048 || preg_match('/[\x00-\x20\\\\#]/',$url) || !filter_var($url,FILTER_VALIDATE_URL)) return false;
    $p=parse_url($url);
    if (!is_array($p) || ($p['scheme']??'')!=='https' || empty($p['host']) ||
        strpos($p['host'],'.')===false || isset($p['user']) || isset($p['pass']) || isset($p['port'])) return false;
    return (bool)preg_match($video?'/\.(mp4|webm)$/i':'/\.(png|jpe?g)$/i',$p['path']??'');
}
function ui_assets_validate(array $input): array {
    $result=ui_assets_defaults();
    if (!isset($input['use_launcher_video']) || !is_bool($input['use_launcher_video'])) throw new InvalidArgumentException('Invalid launcher-video setting.');
    $result['use_launcher_video']=$input['use_launcher_video'];
    foreach (['logo_video_url','logo_image_url','brand_logo_url','brand_label'] as $key) {
        if (!isset($input[$key]) || !is_string($input[$key])) throw new InvalidArgumentException('Invalid asset setting.');
        $result[$key]=trim($input[$key]);
    }
    if (!ui_assets_url($result['logo_video_url'],true)) throw new InvalidArgumentException('Use a direct HTTPS .mp4 or .webm link.');
    foreach (['logo_image_url','brand_logo_url'] as $key)
        if (!ui_assets_url($result[$key],false)) throw new InvalidArgumentException('Use direct HTTPS .png, .jpg or .jpeg image links.');
    if (!preg_match('/^[A-Z0-9 _-]{1,24}$/D',$result['brand_label'])) throw new InvalidArgumentException('Brand label: 1–24 uppercase letters, numbers, spaces, dashes or underscores.');
    return $result;
}
function ui_assets_path(): string {return __DIR__.'/data/ui-assets.json';}
function ui_assets_read(): array {
    $path=ui_assets_path();
    if (!is_file($path)) return ui_assets_defaults();
    if (filesize($path)>16384) throw new RuntimeException('Asset settings are too large.');
    $raw=file_get_contents($path);
    if ($raw===false) throw new RuntimeException('Could not read asset settings.');
    $data=json_decode($raw,true);
    if (!is_array($data)) throw new RuntimeException('Asset settings could not be read.');
    return ui_assets_validate($data);
}
function ui_assets_save(array $settings): void {
    $settings=ui_assets_validate($settings);$path=ui_assets_path();$dir=dirname($path);
    if (!is_dir($dir) && !mkdir($dir,0770,true) && !is_dir($dir)) throw new RuntimeException('Could not create the asset settings folder.');
    $lock=fopen($path.'.lock','c');
    if (!$lock || !flock($lock,LOCK_EX)) throw new RuntimeException('Asset settings are busy.');
    $temp=null;
    try {
        $json=json_encode($settings,JSON_PRETTY_PRINT|JSON_UNESCAPED_SLASHES|JSON_THROW_ON_ERROR)."\n";
        $temp=tempnam($dir,'.ui-assets-');
        if ($temp===false || file_put_contents($temp,$json)!==strlen($json)) throw new RuntimeException('Could not write asset settings.');
        chmod($temp,0600);
        if (!rename($temp,$path)) throw new RuntimeException('Could not save asset settings.');
        $temp=null;
    } finally {
        if (is_string($temp)) @unlink($temp);
        flock($lock,LOCK_UN);fclose($lock);
    }
}
