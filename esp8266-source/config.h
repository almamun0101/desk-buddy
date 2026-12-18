#pragma once

// ---------------- Wi-Fi ----------------
#define WIFI_SSID       "YOUR_WIFI_NAME"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

// ---------------- GitHub manifest ----------------
// Replace YOUR_USERNAME with your GitHub username.
// Keep the repository and branch names in sync with your GitHub repository.
#define GITHUB_OWNER    "YOUR_USERNAME"
#define GITHUB_REPO     "3D-Bee-Buddy-OTA"
#define GITHUB_BRANCH   "main"

// Current firmware version installed on this device.
// Increase this value when you build a new firmware release.
#define FW_VERSION      "1.0.0"

// ---------------- OLED ----------------
#define OLED_I2C_ADDRESS 0x3C
#define OLED_SDA_PIN     D2
#define OLED_SCL_PIN     D1

// ---------------- OTA behaviour ----------------
#define UPDATE_CHECK_INTERVAL_MS 60000UL  // Check every 60 seconds for demo
#define UPDATE_COUNTDOWN_SECONDS 8
