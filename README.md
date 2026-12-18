# Desk Buddy — ESP8266 Wemos D1 mini

Clean repository-ready Desk Buddy firmware with GitHub OTA. The first Buddy frame is rendered before the first OTA network request, so the OLED does not remain black while GitHub is checked.

## What happens after you push to GitHub?

1. Push a source change to the `main` branch.
2. GitHub Actions compiles `DeskBuddy/DeskBuddy.ino` for `esp8266:esp8266:d1_mini`.
3. The workflow increments the build number using GitHub's run number.
4. It publishes `firmware/DeskBuddy.bin` and updates `firmware/version.json`.
5. On the next boot (or once Wi-Fi connects), the ESP8266 reads the manifest. If the
   published build number is newer than the build installed on the board, it downloads
   and installs the binary, then reboots.

The firmware renders Buddy first, then checks GitHub as soon as Wi-Fi is connected. If GitHub is
temporarily unavailable, it retries every 5 minutes. OTA requires a working 2.4 GHz
internet connection; it cannot update while only the offline setup AP is active.

## One-time GitHub setup

1. Create/open repository: `almamun0101/desk-buddy`.
2. Upload the contents of this ZIP to the repository root (keep the folders as shown).
3. In GitHub: **Settings → Actions → General → Workflow permissions**.
4. Select **Read and write permissions**, then Save.
5. Open **Actions** and enable workflows if GitHub asks.
6. Push any source change to `main`, or use **Actions → Build and publish ESP8266 OTA → Run workflow**.
7. Wait for the workflow to finish successfully. It will commit the generated binary and
   manifest back into `firmware/`.

## Folder layout

```text
.
├── .github/
│   └── workflows/
│       └── build-ota.yml
├── DeskBuddy/
│   ├── DeskBuddy.ino
│   └── web_pages.h
├── firmware/
│   └── version.json
└── README.md
```

## First installation

The OTA system must be present in the firmware already. Upload `DeskBuddy/DeskBuddy.ino`
once by USB using Arduino IDE (or Arduino CLI). After that, later GitHub source pushes
are delivered automatically on the device's next boot / next Wi-Fi connection.

## Libraries

- Adafruit GFX Library
- Adafruit SH110X
- VL53L0X by Pololu

Board: ESP8266 core 3.x, `LOLIN(WEMOS) D1 R2 & mini`.

## Important

- OTA is not triggered by simply uploading a file manually into GitHub if Actions are
  disabled. The GitHub Actions workflow must finish successfully and publish the new
  `.bin` and manifest.
- A successful manifest HTTP 200 alone is not proof that a firmware binary was installed.
  Check Serial Monitor for `[OTA] New firmware found` and `[OTA] Update complete`.
- Keep enough flash space for OTA. The Wemos D1 mini board menu should use an OTA-capable
  flash layout such as **4MB (FS:2MB OTA:~1019KB)** or a compatible 4MB OTA layout.
  Firmware binary must fit the selected OTA slot.
- The repository name and raw URLs are currently configured as `almamun0101/desk-buddy`.
  If you rename or move the repository, update `OTA_MANIFEST_URL` and `firmware_url`.
