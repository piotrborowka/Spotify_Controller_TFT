# 1 "C:\\Users\\Piotr\\AppData\\Local\\Temp\\tmp6y76zoz3"
#include <Arduino.h>
# 1 "C:/Git/Spotify_Controller_TFT/newspotify/newspotify.ino"
#include "ConfigManager.h"
#include "EncoderHandler.h"
#include "Globals.h"
#include "RoundUI.h"
#include "SpotifyManager.h"
#include "UIManager.h"
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Arduino_GC9B72.h>

Arduino_DataBus *bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCLK, TFT_MOSI, GFX_NOT_DEFINED);
Arduino_GFX *gfx = new Arduino_GC9B72(bus, TFT_RST, 0 , false , 360, 360);
RoundUI ui;
void setup();
void loop();
#line 15 "C:/Git/Spotify_Controller_TFT/newspotify/newspotify.ino"
void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP32-C3 Spotify Display...");


  setupUI();


  setupConfig();

#if !DUMMY_TEST_MODE

  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org",
               "time.nist.gov");
#endif


  EncoderHandler::begin();
  setupInputs();


  setupSpotify();

  Serial.println("Setup Complete.");
}

void loop() {
  static unsigned long lastAlive = 0;
  if (millis() - lastAlive > 2000) {
    Serial.println("[System] Loop is running...");
    lastAlive = millis();
  }


  handleInputs();


  if (currentMode == MODE_PLAYING && !isPlaying) {
    if (millis() - lastInputTime > (unsigned long)screensaverTimeout) {
      currentMode = MODE_CLOCK;
    }
  }


  if (currentMode == MODE_CLOCK && isPlaying) {
    currentMode = MODE_PLAYING;
    lastInputTime = millis();
  }


  loopUI();


  loopSpotify();


  if (shouldSaveConfig) {
    saveConfig();
    shouldSaveConfig = false;
  }
}