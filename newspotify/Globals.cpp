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

// System
bool shouldSaveConfig = false;
int batteryPercent = 100;
AppMode currentMode = MODE_PLAYING;

// Settings Defaults
char artist_size[10] = "medium";
char song_size[10] = "small";
int screensaverTimeout = 15000; // 15s default
int currentBrightness = 115;    // Safe default for ESP32-C3 3.3V LDO thermal headroom
unsigned long lastInputTime = 0;

// Menu Definition
const char *menuItems[] = {"Artist Font",   "Song Font", "Brightness",
                           "Screensaver",   "Info",      "Reboot",
                           "Factory Reset", "Exit"};
int menuLen = 8;
int menuIndex = 0;
