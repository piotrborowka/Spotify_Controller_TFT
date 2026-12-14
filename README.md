# ESP32-C3 Spotify Controller with Round TFT

A Spotify controller for the ESP32-C3 Super Mini and a 360x360 GC9B72 round TFT. The firmware uses a PHP relay for secure OAuth2, renders the interface directly on the display, and streams pre-converted album art from the relay server.

> [!NOTE]
> This project is based on [espspotifydisplay](https://github.com/andrei7c4/espspotifydisplay) by **andrei7c4**. The original OLED/ESP32-S3 implementation has been migrated to an ESP32-C3 Super Mini and GC9B72 round TFT, with a server-side album-art pipeline for the memory-constrained C3.

## Highlights

- ESP32-C3 Super Mini firmware with no PSRAM requirement
- 360x360 GC9B72 round SPI TFT
- Circular now-playing UI with progress arc, album art, metadata, and transport controls
- Rotary encoder controls for playback and settings
- QR-code authentication through a PHP relay
- Album covers converted to RGB565 on the PHP server to reduce ESP32 memory use
- Dirty-region drawing instead of a full-screen framebuffer
- Persistent settings stored in LittleFS
- Offline dummy-mode playlist for UI and hardware testing
- Docker image with PHP GD/JPEG support

## Hardware

- ESP32-C3 Super Mini
- 2.1-inch GalaxyCore GC9B72 round TFT, 360x360, 16-bit RGB565
- KY-040 rotary encoder
- USB-C cable and a 5 V power source

### Wiring

| Component | Signal | ESP32-C3 GPIO |
| :--- | :--- | ---: |
| GC9B72 | SCL / SCLK | 4 |
| GC9B72 | SDA / MOSI | 6 |
| GC9B72 | CS | 7 |
| GC9B72 | DC | 5 |
| GC9B72 | RST | 10 |
| GC9B72 | BL | 3 |
| KY-040 | CLK | 0 |
| KY-040 | DT | 1 |
| KY-040 | SW | 20 |

The display uses 4-wire SPI. GPIOs 2, 8, and 9 are intentionally not used because they are associated with ESP32-C3 bootstrapping or the onboard LED.

> [!IMPORTANT]
> The default backlight duty cycle is 115/255. This keeps the display within the ESP32-C3 Super Mini's 3.3 V LDO thermal budget. Adjust it only if your board and power supply can safely handle a higher current.

## Firmware Setup

1. Install [PlatformIO](https://platformio.org/) and open the `newspotify` directory.
2. Set the relay address in `newspotify/Globals.cpp`:

   ```cpp
   const char *relay_base_url = "https://your-relay.example.com";
   ```

3. Choose the operating mode in `newspotify/Globals.h`:

   ```cpp
   #define DUMMY_TEST_MODE 0
   ```

   - `0`: live Wi-Fi, relay, and Spotify operation
   - `1`: offline UI/hardware test mode with generated album art and a dummy playlist

4. Build and upload:

   ```bash
   cd newspotify
   pio run --target upload
   pio device monitor
   ```

The PlatformIO environment targets `esp32-c3-devkitm-1`, enables USB-CDC serial, uses ArduinoJson 7, and includes the GFX and GC9B72 libraries.

## Live Usage

1. Set `DUMMY_TEST_MODE` to `0`.
2. Flash the firmware and connect the device to Wi-Fi through the WiFiManager portal.
3. Scan the QR code displayed on the TFT.
4. Authorize the Spotify application.
5. The device polls the relay and starts showing the active playback.

### Controls

- Rotate the encoder to move through menu items or adjust the selected setting.
- Short-press the encoder to select an item or play/pause playback.
- Long-press the encoder to open or leave the settings menu.
- The screensaver shows a clock after the configured inactivity timeout.

Settings are saved to LittleFS and include brightness, screensaver timeout, and font preferences.

## Relay Server

The PHP relay keeps Spotify's client secret off the ESP32. It provides authentication, token refresh, playback status, and album-art conversion.

### Configuration

1. Copy `backend_php/config.sample.php` to `backend_php/config.php`.
2. Add your Spotify client ID, client secret, and redirect URI.
3. Add the callback URL to your Spotify application:

   ```text
   https://your-relay.example.com/callback.php
   ```

4. Ensure `backend_php/tokens/` is writable by the PHP process.

### Docker

The included Dockerfile installs PHP GD with JPEG support, which is required by `cover.php`.

```bash
cd backend_php
docker compose up -d --build
```

The compose file publishes the relay on port 8787 by default. Update the port and volume mapping as needed for your deployment.

### API Responses

`now_playing.php` returns the playback fields consumed by the firmware, including:

- `is_playing`
- `title`
- `artist`
- `progress_ms`
- `duration_ms`
- `album_id`
- `cover_url`

`cover.php` validates Spotify image URLs, resizes the cover to the requested size, converts it to little-endian RGB565, caches the result, and streams it to the device one scanline at a time. The firmware displays a 140x140 cover without decoding JPEGs on the ESP32-C3.

## Project Layout

- `newspotify/` - PlatformIO firmware
- `newspotify/RoundUI.*` - GC9B72 drawing and RGB565 album-art streaming
- `newspotify/UIManager.*` - application screen state and update loop
- `newspotify/SpotifyManager.*` - Spotify relay requests and playback commands
- `backend_php/` - OAuth relay, playback endpoint, and cover conversion service
- `MIGRATION_SPEC.md` - hardware migration requirements and verification criteria

## Verification

```bash
cd newspotify
pio run

php -l ../backend_php/cover.php
php -l ../backend_php/now_playing.php
```

The firmware target should compile without RAM overflow. The PHP checks should report no syntax errors.

## License

Free to use and modify.

<div align="right">
  <a href="https://www.buymeacoffee.com/belek" target="_blank">
    <img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me A Coffee" style="height: 41px !important;width: 174px !important;">
  </a>
</div>
