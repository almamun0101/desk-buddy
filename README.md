# 3D Bee Buddy — GitHub OTA Demo (Wemos D1 mini)

Hardware assumed:
- Wemos D1 mini (ESP8266)
- 1.3-inch 128x64 I2C OLED using SSD1306 controller
- OLED address: 0x3C
- SDA = D2 (GPIO4), SCL = D1 (GPIO5)

> Important: Some 1.3-inch OLED modules use SH1106, not SSD1306. If the display stays blank or shows incorrect columns, check the controller marking/listing. This demo uses Adafruit SSD1306.

## 1. Arduino IDE setup

1. Install Arduino IDE.
2. Add this ESP8266 board package URL in Preferences → Additional Boards Manager URLs:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Open Tools → Board → Boards Manager, search `esp8266`, install the ESP8266 platform.
4. Select Tools → Board → ESP8266 Boards → `LOLIN(WEMOS) D1 R2 & mini`.
5. Install these libraries from Library Manager:
   - Adafruit GFX Library
   - Adafruit SSD1306
   - ArduinoJson (version 6.x or 7.x)
6. Open `esp8266-source/3D_Bee_Buddy_OTA.ino`.
7. Open `esp8266-source/config.h` and enter your Wi-Fi name/password and GitHub details.
8. Upload the sketch over USB once.

## 2. Create the GitHub repository

1. Sign in at https://github.com
2. Click the `+` button (top-right) → `New repository`.
3. Repository name: `3D-Bee-Buddy-OTA`
4. Choose `Public` for this first demo (the version manifest must be readable without authentication).
5. Click `Create repository`.
6. Upload the contents of this ZIP while keeping the folder structure:
   - `README.md`
   - `firmware/version.json`
   - `esp8266-source/`
7. Commit the files.

## 3. Set GitHub details in config.h

In `config.h`, set:
- `GITHUB_OWNER` to your GitHub username
- `GITHUB_REPO` to the repository name
- `GITHUB_BRANCH` to `main`

The firmware manifest is read from:
`https://raw.githubusercontent.com/OWNER/REPO/main/firmware/version.json`

## 4. First upload and test

The included `version.json` starts at `1.0.0`. Upload the sketch by USB. The OLED should show Wi-Fi status and the current version.

For a real OTA test:
1. Build version 1.0.1 by changing `FW_VERSION` in `config.h` to `1.0.1`.
2. Compile it using Arduino IDE.
3. In Arduino IDE, enable verbose output during compilation, then find the generated `.bin` file. Common location is under your Arduino build/temp folder. You can also use Sketch → Export Compiled Binary.
4. Create a GitHub Release:
   - Open your repository → Releases → Draft a new release.
   - Tag: `v1.0.1`
   - Upload the compiled `.bin` as an asset named exactly `buddy-firmware.bin`.
   - Publish the release.
5. Edit `firmware/version.json` on GitHub:
   - Set `"version"` to `"1.0.1"`
   - Set `"firmware_url"` to the browser-download URL for the release asset, e.g.
     `https://github.com/OWNER/REPO/releases/download/v1.0.1/buddy-firmware.bin`
6. Wait for the device's next check (default 60 seconds), or restart it. It will show the update notice and start the update automatically after the short countdown.

**Important:** The firmware URL in `version.json` must match the actual GitHub Release tag and asset filename exactly.

## 5. Important ESP8266 limitations and safety

- ESP8266 does not provide the same dual-slot OTA rollback experience as ESP32 with a suitable partition layout. Do not claim automatic rollback in this demo.
- Keep stable power during an update. A power interruption during flashing can make the device require USB recovery.
- This demo uses HTTPS with certificate verification disabled (`setInsecure`) to make the first GitHub test simpler. Before selling devices, replace this with proper TLS certificate validation and signed firmware verification.
- This public-repository demo is not a production security design. Anyone who can change the manifest/release can influence what devices install. Protect the GitHub account with 2FA and move to signed manifests/firmware before commercial deployment.
- Test on a spare device first.

## 6. If OLED does not work

Your 1.3-inch display may be SH1106 instead of SSD1306. This sketch is specifically for SSD1306. If it is SH1106, the display library and initialization need to be changed (for example, use an SH1106-compatible library).

## Folder structure

```text
3D-Bee-Buddy-OTA/
├── firmware/
│   └── version.json
├── esp8266-source/
│   ├── 3D_Bee_Buddy_OTA.ino
│   └── config.h
└── README.md
```
