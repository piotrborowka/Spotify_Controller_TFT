#include "Globals.h"
#include "RoundUI.h"
#include "SpotifyManager.h" // To control playback
#include "EncoderHandler.h"

// Config Manager Prototypes
void saveConfig();
void resetConfig();

void setupInputs() {
  Serial.printf("[INP] Encoders Initialized on Pins %d, %d, %d\n", ENC_CLK, ENC_DT,
                ENC_SW);
}

void handleInputs() {
  static int rawButtonState = HIGH;
  static int stableButtonState = HIGH;
  static unsigned long rawButtonChangedAt = 0;
  static unsigned long buttonPressedAt = 0;
  static bool longPressHandled = false;
  bool shortPressTriggered = false;
  bool longPressTriggered = false;
  unsigned long now = millis();
  int16_t steps = EncoderHandler::consumeDetents();

  int buttonState = digitalRead(ENC_SW);
  if (buttonState != rawButtonState) {
    rawButtonState = buttonState;
    rawButtonChangedAt = now;
  }
  if (now - rawButtonChangedAt >= 30 &&
      stableButtonState != rawButtonState) {
    stableButtonState = rawButtonState;
    if (stableButtonState == LOW) {
      buttonPressedAt = now;
      longPressHandled = false;
    } else if (buttonPressedAt != 0) {
      if (!longPressHandled && now - buttonPressedAt >= 800) {
        longPressTriggered = true;
        longPressHandled = true;
      } else {
        shortPressTriggered = !longPressHandled;
      }
      buttonPressedAt = 0;
    }
  }
  if (stableButtonState == LOW && buttonPressedAt != 0 &&
      !longPressHandled && now - buttonPressedAt >= 800) {
    longPressTriggered = true;
    longPressHandled = true;
  }

  // Wake Logic
  if (currentMode == MODE_CLOCK) {
    if (steps != 0 || buttonState == LOW || shortPressTriggered) {
      currentMode = MODE_PLAYING;
      lastInputTime = millis();
      // Consume input to prevent accidental action
      buttonPressedAt = 0;
      shortPressTriggered = false;
      longPressTriggered = false;
      ui.invalidateCache();
      ui.drawStaticNowPlayingFrame();
      return;
    }
  }

  // 1. ROTATION
  if (steps != 0) {
    lastInputTime = millis();
    if (currentMode == MODE_MENU) {
      while (steps > 0) {
        if (++menuIndex >= menuLen)
          menuIndex = 0;
        --steps;
      }
      while (steps < 0) {
        if (--menuIndex < 0)
          menuIndex = menuLen - 1;
        ++steps;
      }
    } else if (currentMode == MODE_PLAYING) {
      if (steps > 0) {
        Serial.println("Skip Next");
        nextTrack();
      } else {
        Serial.println("Skip Prev");
        prevTrack();
      }
      EncoderHandler::reset();
    }
  }

  // ACTIONS
  if (longPressTriggered) {
    Serial.println("LONG PRESS");

    if (currentMode == MODE_MENU || currentMode == MODE_INFO ||
        currentMode == MODE_CONFIG) {
      currentMode = MODE_PLAYING; // Exit
    } else {
      currentMode = MODE_MENU; // Enter Menu
      menuIndex = 0;
    }
  }

  if (shortPressTriggered) {
    Serial.println("SHORT PRESS");
    lastInputTime = millis();

    if (currentMode == MODE_PLAYING) {
      // Toggle Play/Pause
      playPause();
    } else if (currentMode == MODE_MENU) {
      String item = String(menuItems[menuIndex]);

      if (item == "Exit")
        currentMode = MODE_PLAYING;
      else if (item == "Reboot")
        ESP.restart();
      else if (item == "Factory Reset")
#if DUMMY_TEST_MODE
        currentMode = MODE_CONFIG; // Preview QR code screen in dummy mode
#else
        resetConfig();
#endif
      else if (item == "Info")
        currentMode = MODE_INFO;
      else if (item == "Artist Font") {
        if (String(artist_size) == "small")
          strcpy(artist_size, "medium");
        else if (String(artist_size) == "medium")
          strcpy(artist_size, "large");
        else
          strcpy(artist_size, "small");
        saveConfig();
      } else if (item == "Song Font") {
        if (String(song_size) == "small")
          strcpy(song_size, "medium");
        else if (String(song_size) == "medium")
          strcpy(song_size, "large");
        else
          strcpy(song_size, "small");
        saveConfig();
      } else if (item == "Brightness") {
        currentBrightness += 51;
        if (currentBrightness > 255)
          currentBrightness = 51;
        ui.setBrightness(currentBrightness);
        saveConfig();
      } else if (item == "Screensaver") {
        if (screensaverTimeout == 5000)
          screensaverTimeout = 15000;
        else if (screensaverTimeout == 15000)
          screensaverTimeout = 30000;
        else if (screensaverTimeout == 30000)
          screensaverTimeout = 60000;
        else
          screensaverTimeout = 5000;
        saveConfig();
      }
    } else if (currentMode == MODE_INFO || currentMode == MODE_CONFIG) {
      currentMode = MODE_MENU; // Back to Menu
    }
  }
}
