#include "Globals.h"

WebServer server(80);

// Spotify Config
const char *relay_base_url = "https://example.relay.com";
char device_id[32] = "";

char spotify_refresh_token[512] = "";
char spotify_access_token[512] = "";

// Playback State
String currentArtist = "Spotify";
String currentSong = "Waiting...";
String currentAlbum = "";
String currentAlbumId = "";
String lastAlbumId = "";
String currentCoverUrl = "";
int currentDuration = 0;
int currentProgress = 0;
bool isPlaying = false;

// Interpolation
unsigned long lastServerUpdateMillis = 0;
long lastServerProgress = -1;
int spotifyApiLastStatus = 0;
uint32_t spotifyApiLastLatencyMs = 0;
bool spotifyApiHasResult = false;

// System
bool shouldSaveConfig = false;
int batteryPercent = 100;
AppMode currentMode = MODE_PLAYING;

// Settings Defaults
int screensaverTimeout = 15000; // 15s default
int currentBrightness = 115;    // Safe default for ESP32-C3 3.3V LDO thermal headroom
unsigned long lastInputTime = 0;

// Menu Definition
const char *menuItems[] = {"Brightness", "Screensaver", "Info",
                           "Wi-Fi / NTP", "Spotify API", "Reboot",
                           "Factory Reset", "Exit"};
int menuLen = 8;
int menuIndex = 0;
