#include "UIManager.h"
#include "Globals.h"
#include "RoundUI.h"
#include <WiFi.h>
#include <time.h>

namespace {
AppMode lastRenderedMode = MODE_CONFIG;
bool wasQrDisplayed = false;
int lastMenuIndex = -1;
String lastMenuValue = "";
unsigned long lastClockFrame = 0;
unsigned long lastPlayingFrame = 0;

String getCurrentMenuValue() {
  String label = String(menuItems[menuIndex]);
  if (label == "Brightness")
    return String(map(currentBrightness, 0, 255, 0, 100)) + "%";
  if (label == "Artist Font")
    return String(artist_size);
  if (label == "Song Font")
    return String(song_size);
  if (label == "Screensaver")
    return String(screensaverTimeout / 1000) + "s";
  return "";
}
} // namespace

void drawQR(String url) {
  ui.drawQRCodeScreen(url.c_str());
}

void drawStatus(String line1, String line2) {
  if (!gfx)
    return;

  gfx->fillScreen(COLOR_BG);
  gfx->drawCircle(180, 180, 168, COLOR_SPOTIFY_GREEN);

  gfx->setTextSize(2);
  gfx->setTextColor(COLOR_TEXT_WHITE, COLOR_BG);
  int16_t x1 = 180 - (line1.length() * 12) / 2;
  if (x1 < 24)
    x1 = 24;
  gfx->setCursor(x1, line2.length() ? 156 : 172);
  gfx->print(line1);

  if (line2.length() > 0) {
    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
    int16_t x2 = 180 - (line2.length() * 6) / 2;
    if (x2 < 24)
      x2 = 24;
    gfx->setCursor(x2, 192);
    gfx->print(line2);
  }
}

void drawInfo() {
  if (!gfx)
    return;

  gfx->fillScreen(COLOR_BG);
  gfx->drawCircle(180, 180, 168, COLOR_SPOTIFY_GREEN);

  gfx->setTextSize(2);
  gfx->setTextColor(COLOR_SPOTIFY_GREEN, COLOR_BG);
  gfx->setCursor(114, 62);
  gfx->print("SYS INFO");

  gfx->setTextSize(1);
  gfx->setTextColor(COLOR_TEXT_WHITE, COLOR_BG);

  gfx->setCursor(76, 118);
  gfx->print("IP: ");
#if DUMMY_TEST_MODE
  gfx->print("Offline (Dummy)");
#else
  gfx->print(WiFi.localIP());
#endif

  gfx->setCursor(76, 146);
  gfx->print("Device ID: ");
  gfx->print(device_id);

  gfx->setCursor(76, 174);
  gfx->print("Free Heap: ");
  gfx->print(ESP.getFreeHeap());
  gfx->print(" B");

  gfx->setCursor(76, 202);
  gfx->print("Display: GC9B72 360x360");

  gfx->setCursor(76, 230);
  gfx->print("Firmware: 2.0 (Relay)");

  gfx->setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  gfx->setCursor(102, 280);
  gfx->print("Press button to return");
}

void setupUI() {
  ui.begin(gfx);
  ui.drawStaticNowPlayingFrame();
  lastRenderedMode = MODE_PLAYING;
  wasQrDisplayed = false;
}

void loopUI() {
  if (strlen(spotify_refresh_token) < 5) {
    if (!wasQrDisplayed) {
      String qrUrl =
          String(relay_base_url) + "/login.php?device_id=" + String(device_id);
      ui.drawQRCodeScreen(qrUrl.c_str());
      wasQrDisplayed = true;
    }
    return;
  }

  switch (currentMode) {
  case MODE_MENU: {
    String val = getCurrentMenuValue();
    if (lastRenderedMode != MODE_MENU || wasQrDisplayed ||
        menuIndex != lastMenuIndex || val != lastMenuValue) {
      ui.drawMenuScreen(menuItems, (uint8_t)menuLen, (uint8_t)menuIndex,
                        val.c_str());
      lastMenuIndex = menuIndex;
      lastMenuValue = val;
      lastRenderedMode = MODE_MENU;
      wasQrDisplayed = false;
    }
    break;
  }

  case MODE_INFO: {
    if (lastRenderedMode != MODE_INFO || wasQrDisplayed) {
      drawInfo();
      lastRenderedMode = MODE_INFO;
      wasQrDisplayed = false;
    }
    break;
  }

  case MODE_CONFIG: {
    if (lastRenderedMode != MODE_CONFIG || wasQrDisplayed) {
      String qrUrl =
          String(relay_base_url) + "/login.php?device_id=" + String(device_id);
      ui.drawQRCodeScreen(qrUrl.c_str(), "Dummy QR (Press Btn)");
      lastRenderedMode = MODE_CONFIG;
      wasQrDisplayed = false;
    }
    break;
  }

  case MODE_CLOCK: {
    if (lastRenderedMode != MODE_CLOCK || wasQrDisplayed) {
      ui.invalidateCache();
      gfx->fillScreen(0x0000);
      lastRenderedMode = MODE_CLOCK;
      wasQrDisplayed = false;
      lastClockFrame = 0;
    }
    if (millis() - lastClockFrame >= 120) {
      lastClockFrame = millis();
      struct tm timeinfo;
      String timeStr = "--:--";
      String dateStr = "Syncing NTP";
      if (getLocalTime(&timeinfo, 0)) {
        char tBuf[10];
        char dBuf[16];
        strftime(tBuf, sizeof(tBuf), "%H:%M", &timeinfo);
        strftime(dBuf, sizeof(dBuf), "%a %b %d", &timeinfo);
        timeStr = String(tBuf);
        dateStr = String(dBuf);
      } else {
#if DUMMY_TEST_MODE
        uint32_t totalSec = millis() / 1000;
        uint32_t hh = (12 + (totalSec / 3600)) % 24;
        uint32_t mm = (totalSec / 60) % 60;
        char tBuf[10];
        snprintf(tBuf, sizeof(tBuf), "%02lu:%02lu", (unsigned long)hh,
                 (unsigned long)mm);
        timeStr = String(tBuf);
        dateStr = "Dummy Clock";
#endif
      }
      ui.updateScreensaverClock(timeStr, dateStr);
    }
    break;
  }

  default: { // MODE_PLAYING
    if (lastRenderedMode != MODE_PLAYING || wasQrDisplayed) {
      ui.invalidateCache();
      ui.drawStaticNowPlayingFrame();
      lastRenderedMode = MODE_PLAYING;
      wasQrDisplayed = false;
      lastPlayingFrame = 0;
    }

    if (millis() - lastPlayingFrame >= 200) {
      lastPlayingFrame = millis();

      long dProg = currentProgress;
      if (isPlaying && lastServerUpdateMillis > 0) {
        dProg = lastServerProgress + (long)(millis() - lastServerUpdateMillis);
      }
      if (dProg < 0)
        dProg = 0;
      if (currentDuration > 0 && dProg > currentDuration)
        dProg = currentDuration;

      uint32_t safeDuration =
          (currentDuration > 0) ? (uint32_t)currentDuration : 1;
      ui.updateNowPlaying(currentSong, currentArtist, isPlaying,
                          (uint32_t)dProg, safeDuration, currentAlbumId,
                          currentCoverUrl);
    }
    break;
  }
  }
}
