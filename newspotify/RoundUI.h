#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Arduino_GC9B72.h>
#include "qrcode.h"

// RGB565 Palette for 360x360 GC9B72 TFT
#define COLOR_BG            0x0841  // Deep TFT charcoal (#080808)
#define COLOR_TRACK_GREY    0x3186  // Unfilled arc track (#303030)
#define COLOR_SPOTIFY_GREEN 0x1DE8  // Spotify green (#1DB954)
#define COLOR_TEXT_WHITE    0xFFFF
#define COLOR_TEXT_MUTED    0xB596  // Light grey (#B3B3B3)
#define COLOR_CARD_PLACEH   0x2104  // Album placeholder box

class RoundUI {
public:
    void begin(Arduino_GFX *display);
    void setBrightness(uint8_t level); // 0 - 255
    void drawBootSplash();
    void drawStaticNowPlayingFrame();
    void updateNowPlaying(
        const String &title,
        const String &artist,
        bool isPlaying,
        uint32_t progressMs,
        uint32_t durationMs,
        const String &albumId,
        const String &coverUrl
    );
    void drawQRCodeScreen(const char *url, const char *subtitle = "Scan to Link Spotify");
    void drawMenuScreen(const char *items[], uint8_t itemCount, uint8_t selectedIndex, const char *valueText);
    void updateScreensaverClock(const String &timeStr, const String &dateStr);
    void invalidateCache();

private:
    Arduino_GFX *_gfx = nullptr;

    String   _lastTitle      = "";
    String   _lastArtist     = "";
    String   _lastProgressAlbumId = "";
    bool     _lastPlaying    = false;
    bool     _hasPlayState   = false;
    int16_t  _lastArcAngle   = 185;
    String   _lastElapsedStr = "";
    String   _lastTotalStr   = "";

    String   _lastClockTime = "";
    String   _lastClockDate = "";

    void drawSpotifyBadge(int16_t cx, int16_t cy);
    bool drawTopProgressArc(uint32_t progressMs, uint32_t durationMs,
                            bool forceRedraw);
    void drawTimeLabels(uint32_t progressMs, uint32_t durationMs,
                        bool forceRedraw);
    void drawTrackMetadata(const String &title, const String &artist);
    void drawTransportControls(bool isPlaying);
    void streamAlbumCover(const String &coverUrl, int16_t x, int16_t y, int16_t size);
    String formatMillis(uint32_t ms);
    String fitText(const String &text, uint8_t maxChars);
};
