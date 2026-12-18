#pragma once

// ---------------- Wi-Fi ----------------
#define WIFI_SSID       "SweetHome 2"
#define WIFI_PASSWORD   "01112026"

// ---------------- GitHub manifest ----------------
// Replace YOUR_USERNAME with your GitHub username.
// Keep the repository and branch names in sync with your GitHub repository.
#define GITHUB_OWNER    "almamun0101"
#define GITHUB_REPO     "desk-buddy"
#define GITHUB_BRANCH   "main"

// Current firmware version installed on this device.
// Increase this value when you build a new firmware release.
#define FW_VERSION      "1.0.2"

// ---------------- OLED ----------------
#define OLED_I2C_ADDRESS 0x3C
#define OLED_SDA_PIN     D2
#define OLED_SCL_PIN     D1

// ---------------- OTA behaviour ----------------
#define UPDATE_CHECK_INTERVAL_MS 60000UL  // Check every 60 seconds for demo
#define UPDATE_COUNTDOWN_SECONDS 8
