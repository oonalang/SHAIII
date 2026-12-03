<?php
declare(strict_types=1);
require __DIR__.'/ui-assets-lib.php';
header('Content-Type: application/json; charset=utf-8');
header('Cache-Control: no-store');
header('X-Content-Type-Options: nosniff');
if (($_SERVER['REQUEST_METHOD']??'GET')!=='GET') {
    http_response_code(405);header('Allow: GET');echo '{"error":"Method not allowed"}';exit;
}
try {
    $settings=ui_assets_read();
    echo json_encode(['schema'=>1,'revision'=>hash('sha256',json_encode($settings))]+$settings,JSON_UNESCAPED_SLASHES|JSON_THROW_ON_ERROR);
} catch (Throwable $error) {
    http_response_code(503);echo '{"error":"Assets are temporarily unavailable"}';
}
