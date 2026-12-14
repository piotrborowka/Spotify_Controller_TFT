<?php
require_once 'config.php';

$accessToken = '';
$headers = function_exists('getallheaders') ? getallheaders() : [];
$authHeader = $headers['Authorization'] ?? ($headers['authorization'] ?? ($_SERVER['HTTP_AUTHORIZATION'] ?? ''));

if (stripos($authHeader, 'Bearer ') === 0) {
    $accessToken = trim(substr($authHeader, 7));
} elseif (!empty($_GET['access_token'])) {
    $accessToken = trim($_GET['access_token']);
} elseif (!empty($_POST['access_token'])) {
    $accessToken = trim($_POST['access_token']);
} elseif (function_exists('getAccessToken')) {
    $accessToken = (string)getAccessToken();
}

if (empty($accessToken)) {
    http_response_code(401);
    header('Content-Type: application/json');
    echo json_encode(['error' => 'Missing access_token']);
    exit;
}

$ch = curl_init();
curl_setopt($ch, CURLOPT_URL, 'https://api.spotify.com/v1/me/player/currently-playing');
curl_setopt($ch, CURLOPT_RETURNTRANSFER, true);
curl_setopt($ch, CURLOPT_HTTPHEADER, [
    'Authorization: Bearer ' . $accessToken,
]);

$response = curl_exec($ch);
$httpCode = curl_getinfo($ch, CURLINFO_HTTP_CODE);
curl_close($ch);

header('Content-Type: application/json');

if ($httpCode === 204 || $response === false || $response === '') {
    http_response_code(200);
    echo json_encode([
        'is_playing'  => false,
        'title'       => 'Paused / Idle',
        'artist'      => '',
        'progress_ms' => 0,
        'duration_ms' => 1,
        'album_id'    => '',
        'cover_url'   => '',
    ]);
    exit;
}

if ($httpCode !== 200) {
    http_response_code($httpCode ?: 502);
    echo $response;
    exit;
}

$spotifyData = json_decode($response, true);
$item        = $spotifyData['item'] ?? null;
$albumImages = $item['album']['images'] ?? [];
$coverUrl    = $albumImages[1]['url'] ?? ($albumImages[0]['url'] ?? '');
$albumId     = $item['album']['id'] ?? '';

$artists = $item['artists'] ?? [];
$artistName = $artists[0]['name'] ?? '';

http_response_code(200);
echo json_encode([
    'is_playing'  => (bool)($spotifyData['is_playing'] ?? false),
    'title'       => $item['name'] ?? '',
    'artist'      => $artistName,
    'progress_ms' => (int)($spotifyData['progress_ms'] ?? 0),
    'duration_ms' => (int)($item['duration_ms'] ?? 1),
    'album_id'    => $albumId,
    'cover_url'   => $coverUrl,
]);
