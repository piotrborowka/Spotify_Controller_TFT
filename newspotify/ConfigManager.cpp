#include "ConfigManager.h"
#include "Globals.h"
#include "RoundUI.h"
#include "UIManager.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiManager.h>

#define FILESYSTEM LittleFS

void saveConfigCallback() {
  Serial.println("Should save config");
  shouldSaveConfig = true;
}

void loadConfig() {
  if (FILESYSTEM.begin(true)) {
    Serial.println("mounted file system");
    if (FILESYSTEM.exists("/config.json")) {
      Serial.println("reading config file");
      File configFile = FILESYSTEM.open("/config.json", "r");
      if (configFile) {
        JsonDocument json;
        DeserializationError error = deserializeJson(json, configFile);
        configFile.close();

        if (!error) {
          Serial.println("\nparsed json");
          if (!json["spotify_refresh_token"].isNull()) {
            strncpy(spotify_refresh_token, json["spotify_refresh_token"], 510);
            spotify_refresh_token[510] = 0;
          }
          if (!json["artist_size"].isNull())
            strlcpy(artist_size, json["artist_size"], sizeof(artist_size));
          if (!json["song_size"].isNull())
            strlcpy(song_size, json["song_size"], sizeof(song_size));
          if (!json["screensaverTimeout"].isNull())
            screensaverTimeout = json["screensaverTimeout"];
          if (!json["currentBrightness"].isNull())
            currentBrightness = json["currentBrightness"];
        } else {
          Serial.println("failed to load json config");
        }
      }
    }
  } else {
    Serial.println("failed to mount FS");
  }
}

void saveConfig() {
  Serial.println("saving config");
  JsonDocument json;
  json["spotify_refresh_token"] =
      (strcmp(spotify_refresh_token, "DUMMY_REFRESH_TOKEN") == 0)
          ? ""
          : spotify_refresh_token;
  json["artist_size"] = artist_size;
  json["song_size"] = song_size;
  json["screensaverTimeout"] = screensaverTimeout;
  json["currentBrightness"] = currentBrightness;

  File configFile = FILESYSTEM.open("/config.json", "w");
  if (!configFile) {
    Serial.println("failed to open config file for writing");
    return;
  }
  serializeJson(json, configFile);
  configFile.close();
}

void resetConfig() {
  Serial.println("!!! Factory Reset Initiated !!!");
  if (FILESYSTEM.begin(true)) {
    if (FILESYSTEM.exists("/config.json")) {
      FILESYSTEM.remove("/config.json");
      Serial.println("Config file deleted.");
    }
  }

  // Clear RAM
  memset(spotify_refresh_token, 0, sizeof(spotify_refresh_token));
  memset(spotify_access_token, 0, sizeof(spotify_access_token));

  // UI Feedback
  drawStatus("FACTORY RESET", "Please Wait...");
  delay(1000);

  ESP.restart();
}

void pollRelayForToken() {
  String pollUrl =
      String(relay_base_url) + "/poll.php?device_id=" + String(device_id);
  String loginUrl =
      String(relay_base_url) + "/login.php?device_id=" + String(device_id);

  // Draw QR code once to avoid full-screen flicker during polling
  drawQR(loginUrl);

  while (true) {
    WiFiClientSecure secureClient;
    HTTPClient http;
    bool begun = false;
    if (pollUrl.startsWith("https://")) {
      secureClient.setInsecure();
      begun = http.begin(secureClient, pollUrl);
    } else {
      begun = http.begin(pollUrl);
    }

    // 2. Poll Server
    if (begun) {
      int httpCode = http.GET();
      if (httpCode == 200) {
        String response = http.getString();
        JsonDocument doc;
        deserializeJson(doc, response);

        if (!doc["refresh_token"].isNull()) {
          // SUCCESS!
          const char *rt = doc["refresh_token"];
          strncpy(spotify_refresh_token, rt, 510);
          spotify_refresh_token[510] = 0;
          saveConfig();

          drawStatus("SUCCESS!", "Rebooting...");
          delay(2000);
          ESP.restart();
        }
      }
      http.end();
    }

    // Poll every 3 seconds
    delay(3000);
  }
}

void setupConfig() {
  // 1. Generate Device ID from MAC Address
  uint64_t chipid = ESP.getEfuseMac();
  snprintf(device_id, 32, "%04X%08lX", (unsigned int)(chipid >> 32),
           (unsigned long)chipid);
  Serial.print("Device ID: ");
  Serial.println(device_id);

  loadConfig();

  // Apply loaded brightness immediately
  ui.setBrightness(currentBrightness);
  lastInputTime = millis();

#if DUMMY_TEST_MODE
  Serial.println("[DUMMY] Offline test mode enabled - skipping WiFi & Relay.");
  if (strlen(spotify_refresh_token) < 10) {
    strcpy(spotify_refresh_token, "DUMMY_REFRESH_TOKEN");
  }
  return;
#endif

  // 2. Connect WiFi
  WiFiManager wifiManager;
  drawStatus("CONNECTING...", "Please Wait");
  bool connected = wifiManager.autoConnect("ESP32-Spotify", "password");

  if (!connected) {
    Serial.println("Failed to connect to WiFi. Restarting...");
    ESP.restart();
  }

  // 3. Check Protocol
  if (strlen(spotify_refresh_token) < 10) {
    // No Token -> Enter Pairing Mode
    pollRelayForToken();
  }

  Serial.println("Config Valid. Proceeding...");
}
