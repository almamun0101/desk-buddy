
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
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT,
  &Wire, OLED_RESET
);

unsigned long lastUpdateCheck = 0;
bool oledReady = false;
bool updateInProgress = false;

String manifestURL() {
  return String("https://raw.githubusercontent.com/") +
    GITHUB_OWNER + "/" + GITHUB_REPO + "/" +
    GITHUB_BRANCH + "/firmware/version.json";
}

void logMessage(String tag, String message) {
  Serial.print("[");
  Serial.print(tag);
  Serial.print("] ");
  Serial.println(message);
}

void showScreen(String a, String b = "",
                String c = "", String d = "") {
  if (!oledReady) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("3D BEE BUDDY");
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  display.setCursor(0, 18);
  display.println(a);
  if (b.length()) display.println(b);
  if (c.length()) display.println(c);
  if (d.length()) display.println(d);

  display.display();
}

void connectWiFi() {
  logMessage("WIFI", "Connecting...");
  showScreen("Connecting WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 25000UL) {
    delay(350);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    logMessage("WIFI", "Connected successfully");
    logMessage("WIFI", WiFi.localIP().toString());

    showScreen("WiFi Connected",
               WiFi.localIP().toString(),
               String("Version ") + FW_VERSION);
  } else {
    logMessage("ERROR", "WiFi connection failed");
    showScreen("WiFi Failed", "Retrying later");
  }
}

bool isNewerVersion(String remote, String local) {
  int r1, r2, r3;
  int l1, l2, l3;

  if (sscanf(remote.c_str(), "%d.%d.%d",
             &r1, &r2, &r3) != 3) return false;

  if (sscanf(local.c_str(), "%d.%d.%d",
             &l1, &l2, &l3) != 3) return false;

  if (r1 != l1) return r1 > l1;
  if (r2 != l2) return r2 > l2;
  return r3 > l3;
}

void startOTA(String version, String firmwareURL) {
  updateInProgress = true;

  logMessage("OTA", "NEW UPDATE AVAILABLE!");
  logMessage("OTA", "Target version: " + version);
  logMessage("OTA", "Starting countdown...");

  for (int i = UPDATE_COUNTDOWN_SECONDS; i > 0; i--) {
    showScreen("UPDATE AVAILABLE",
               "Version " + version,
               "Starting in " + String(i));
    delay(1000);
    yield();
  }

  showScreen("Downloading...",
             "Do not unplug power");

  BearSSL::WiFiClientSecure client;

  // DEMO ONLY. Replace with certificate validation
  // and signed firmware verification before selling.
  client.setInsecure();

  ESPhttpUpdate.rebootOnUpdate(true);
  ESPhttpUpdate.setFollowRedirects(
    HTTPC_FORCE_FOLLOW_REDIRECTS
  );

  ESPhttpUpdate.onStart([]() {
    logMessage("OTA", "Download started");
    showScreen("Installing update",
               "Please wait...");
  });

  ESPhttpUpdate.onEnd([]() {
    logMessage("OTA", "Update complete");
    showScreen("Update complete",
               "Restarting...");
  });

  ESPhttpUpdate.onProgress([](int current, int total) {
    int percent = total > 0 ?
      (current * 100 / total) : 0;

    Serial.printf("[OTA] Progress: %d%%\n", percent);

    showScreen("Installing...",
               String(percent) + "% complete",
               "Keep power connected");
  });

  ESPhttpUpdate.onError([](int error) {
    logMessage("ERROR",
      ESPhttpUpdate.getLastErrorString());

    showScreen("Update failed",
               "Check Serial Monitor");
  });

  t_httpUpdate_return result =
    ESPhttpUpdate.update(client, firmwareURL);

  if (result == HTTP_UPDATE_FAILED) {
    logMessage("ERROR",
      ESPhttpUpdate.getLastErrorString());

    showScreen("Update failed",
               "Retrying later");

    updateInProgress = false;
    delay(3000);
  }
  else if (result == HTTP_UPDATE_NO_UPDATES) {
    logMessage("OTA", "No update installed");
    updateInProgress = false;
  }
}

void checkForUpdate() {
  if (WiFi.status() != WL_CONNECTED ||
      updateInProgress) {
    return;
  }

  logMessage("OTA", "Checking GitHub...");
  logMessage("OTA", manifestURL());

  showScreen("Checking GitHub...",
             String("Current ") + FW_VERSION);

  BearSSL::WiFiClientSecure client;

  // DEMO ONLY: certificate verification disabled.
  client.setInsecure();

  HTTPClient https;

  if (!https.begin(client, manifestURL())) {
    logMessage("ERROR", "HTTPS begin failed");
    showScreen("GitHub connection failed");
    return;
  }

  int httpCode = https.GET();

  Serial.printf("[OTA] HTTP Response: %d\n",
                httpCode);

  if (httpCode != HTTP_CODE_OK) {
    logMessage("ERROR", "Manifest request failed");
    https.end();
    showScreen("Manifest failed",
               "HTTP " + String(httpCode));
    return;
  }

  String payload = https.getString();
  https.end();

  StaticJsonDocument<768> doc;

  DeserializationError error =
    deserializeJson(doc, payload);

  if (error) {
    logMessage("ERROR", "Invalid JSON");
    showScreen("Invalid version.json");
    return;
  }

  String remoteVersion = doc["version"] | "";
  String firmwareURL = doc["firmware_url"] | "";

  logMessage("OTA",
    "Current version: " + String(FW_VERSION));

  logMessage("OTA",
    "Latest version: " + remoteVersion);

  if (!remoteVersion.length() ||
      !firmwareURL.length()) {
    logMessage("ERROR", "Missing manifest fields");
    showScreen("Invalid manifest");
    return;
  }

  if (isNewerVersion(remoteVersion,
                     String(FW_VERSION))) {
    startOTA(remoteVersion, firmwareURL);
  } else {
    logMessage("OTA", "Buddy is up to date");

    showScreen("Buddy is up to date",
               String("Version ") + FW_VERSION,
               "Next check in 60 sec");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("================================");
  Serial.println("       3D BEE BUDDY OTA");
  Serial.println("================================");

  logMessage("BOOT",
    String("Firmware Version: ") + FW_VERSION);

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);

  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC,
    OLED_I2C_ADDRESS
  );

  logMessage("OLED",
    oledReady ? "Display initialized" : "Display FAILED");

  showScreen("Booting...");

  connectWiFi();

  checkForUpdate();

  lastUpdateCheck = millis();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long lastReconnect = 0;

    if (millis() - lastReconnect > 10000UL) {
      lastReconnect = millis();

      logMessage("WIFI", "Reconnecting...");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

      showScreen("WiFi disconnected",
                 "Reconnecting...");
    }
  }

  if (millis() - lastUpdateCheck >=
      UPDATE_CHECK_INTERVAL_MS) {

    lastUpdateCheck = millis();
    checkForUpdate();
  }

  delay(20);
}
