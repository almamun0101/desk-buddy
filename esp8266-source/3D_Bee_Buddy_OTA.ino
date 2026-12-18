#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include <WiFiClientSecureBearSSL.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

#include "config.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET   -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long lastUpdateCheck = 0;
bool oledReady = false;
bool updateInProgress = false;

String manifestURL() {
  return String("https://raw.githubusercontent.com/") +
         GITHUB_OWNER + "/" + GITHUB_REPO + "/" +
         GITHUB_BRANCH + "/firmware/version.json";
}

void showScreen(String line1, String line2 = "", String line3 = "", String line4 = "") {
  if (!oledReady) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("3D BEE BUDDY");
  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setCursor(0, 19);
  display.println(line1);
  if (line2.length()) display.println(line2);
  if (line3.length()) display.println(line3);
  if (line4.length()) display.println(line4);

  display.display();
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  showScreen("Connecting WiFi...");
  Serial.print("Connecting to WiFi");

  unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 25000UL) {
    delay(350);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected: " + WiFi.localIP().toString());
    showScreen("WiFi connected", WiFi.localIP().toString(), "Firmware " FW_VERSION);
  } else {
    Serial.println("\nWiFi connection failed");
    showScreen("WiFi connection", "failed", "Retrying later...");
  }
}

bool isNewerVersion(const String &remote, const String &local) {
  // Simple numeric x.y.z comparison, suitable for versions such as 1.2.3.
  int r1=0, r2=0, r3=0, l1=0, l2=0, l3=0;
  if (sscanf(remote.c_str(), "%d.%d.%d", &r1, &r2, &r3) != 3) return false;
  if (sscanf(local.c_str(), "%d.%d.%d", &l1, &l2, &l3) != 3) return false;

  if (r1 != l1) return r1 > l1;
  if (r2 != l2) return r2 > l2;
  return r3 > l3;
}

void startOTA(const String &newVersion, const String &firmwareURL) {
  updateInProgress = true;

  showScreen("Update found!", "Version " + newVersion, "Starting in...");
  for (int i = UPDATE_COUNTDOWN_SECONDS; i > 0; --i) {
    showScreen("Update found!", "Version " + newVersion, "Starting in " + String(i) + " sec");
    delay(1000);
    yield();
  }

  showScreen("Downloading update", "Please wait...", "Do not unplug power");

  BearSSL::WiFiClientSecure client;
  // Demo convenience only. Production firmware should validate TLS certificates
  // and verify a cryptographic signature before installation.
  client.setInsecure();

  ESPhttpUpdate.rebootOnUpdate(true);
  ESPhttpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);

  ESPhttpUpdate.onStart([]() {
    Serial.println("OTA update started");
    showScreen("Installing update", "Please wait...", "Keep power connected");
  });

  ESPhttpUpdate.onEnd([]() {
    Serial.println("OTA update finished");
    showScreen("Update complete", "Restarting...");
  });

  ESPhttpUpdate.onProgress([](int current, int total) {
    int percent = (total > 0) ? (current * 100 / total) : 0;
    Serial.printf("OTA progress: %d%%\n", percent);
    showScreen("Installing update", String(percent) + "% complete",
               "Please keep power", "connected");
  });

  ESPhttpUpdate.onError([](int error) {
    Serial.printf("OTA error (%d): %s\n", error, ESPhttpUpdate.getLastErrorString().c_str());
    showScreen("Update failed", ESPhttpUpdate.getLastErrorString(), "Retry next check");
  });

  t_httpUpdate_return result = ESPhttpUpdate.update(client, firmwareURL);

  if (result == HTTP_UPDATE_FAILED) {
    Serial.printf("HTTP_UPDATE_FAILED Error (%d): %s\n",
                  ESPhttpUpdate.getLastError(),
                  ESPhttpUpdate.getLastErrorString().c_str());
    showScreen("Update failed", "See Serial Monitor", "Will retry later");
    updateInProgress = false;
    delay(3000);
  } else if (result == HTTP_UPDATE_NO_UPDATES) {
    showScreen("No update found", "Firmware " FW_VERSION);
    updateInProgress = false;
  }
  // On success, ESPhttpUpdate reboots automatically.
}

void checkForUpdate() {
  if (WiFi.status() != WL_CONNECTED || updateInProgress) return;

  Serial.println("Checking GitHub manifest...");
  showScreen("Checking update...", "Current " FW_VERSION);

  BearSSL::WiFiClientSecure client;
  // Demo only; use certificate validation in production.
  client.setInsecure();

  HTTPClient https;
  String url = manifestURL();

  if (!https.begin(client, url)) {
    Serial.println("HTTPS begin failed");
    showScreen("Update check failed", "Could not connect");
    return;
  }

  int httpCode = https.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("Manifest HTTP error: %d\n", httpCode);
    https.end();
    showScreen("Update check failed", "HTTP " + String(httpCode));
    return;
  }

  String payload = https.getString();
  https.end();

  StaticJsonDocument<768> doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Serial.println("Manifest JSON parse failed");
    showScreen("Invalid version file", "Check version.json");
    return;
  }

  String remoteVersion = doc["version"] | "";
  String firmwareURL = doc["firmware_url"] | "";

  Serial.println("Local version: " FW_VERSION);
  Serial.println("Remote version: " + remoteVersion);

  if (remoteVersion.length() == 0 || firmwareURL.length() == 0) {
    showScreen("Invalid manifest", "Missing version/URL");
    return;
  }

  if (isNewerVersion(remoteVersion, String(FW_VERSION))) {
    startOTA(remoteVersion, firmwareURL);
  } else {
    showScreen("Buddy is up to date", "Version " FW_VERSION, "Next check in 60 sec");
  }
}

void setup() {
  Serial.begin(115200);
  delay(150);

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS);

  if (oledReady) {
    showScreen("Booting...");
  } else {
    Serial.println("OLED init failed. Check SSD1306 controller, address and wiring.");
  }

  connectWiFi();
  checkForUpdate();
  lastUpdateCheck = millis();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long lastReconnect = 0;
    if (millis() - lastReconnect > 10000UL) {
      lastReconnect = millis();
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      showScreen("WiFi disconnected", "Reconnecting...");
    }
  }

  if (millis() - lastUpdateCheck >= UPDATE_CHECK_INTERVAL_MS) {
    lastUpdateCheck = millis();
    checkForUpdate();
  }

  delay(20);
}
