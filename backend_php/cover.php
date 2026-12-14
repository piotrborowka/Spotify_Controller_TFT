<?php
$url  = $_GET['url'] ?? '';
$size = isset($_GET['size']) ? max(64, min(200, (int)$_GET['size'])) : 140;

if (!preg_match('#^https://i\.scdn\.co/image/[a-zA-Z0-9_-]+$#', $url)) {
    http_response_code(400);
    exit('Invalid image URL');
}

$cacheDir = __DIR__ . '/tokens/cover_cache';
if (!is_dir($cacheDir)) {
    mkdir($cacheDir, 0777, true);
}

$cacheFile = $cacheDir . '/' . md5($url . '_' . $size) . '.rgb565';

if (file_exists($cacheFile)) {
    header('Content-Type: application/octet-stream');
    header('Content-Length: ' . filesize($cacheFile));
    readfile($cacheFile);
    exit;
}

$jpegData = @file_get_contents($url);
if ($jpegData === false) {
    http_response_code(502);
    exit('Failed to fetch cover');
}

$srcImg = @imagecreatefromstring($jpegData);
if (!$srcImg) {
    http_response_code(500);
    exit('Invalid JPEG data');
}

$dstImg = imagecreatetruecolor($size, $size);
imagecopyresampled($dstImg, $srcImg, 0, 0, 0, 0, $size, $size, imagesx($srcImg), imagesy($srcImg));
imagedestroy($srcImg);

$rawRgb565 = '';
for ($y = 0; $y < $size; $y++) {
    for ($x = 0; $x < $size; $x++) {
        $rgb = imagecolorat($dstImg, $x, $y);
        $r = ($rgb >> 16) & 0xFF;
        $g = ($rgb >> 8)  & 0xFF;
        $b =  $rgb        & 0xFF;
        $rgb565 = (($r & 0xF8) << 8) | (($g & 0xFC) << 3) | ($b >> 3);
        $rawRgb565 .= pack('v', $rgb565);
    }
}
imagedestroy($dstImg);

file_put_contents($cacheFile, $rawRgb565);

header('Content-Type: application/octet-stream');
header('Content-Length: ' . strlen($rawRgb565));
echo $rawRgb565;
