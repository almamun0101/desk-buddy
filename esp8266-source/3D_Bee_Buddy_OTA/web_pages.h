/*
  =====================================================================
   DESK BOT  v4.3 LOVE EDITION  -  ESP8266 (Wemos D1 mini)
  =====================================================================
  NEW IN 4.2
    * SOUND BUGS FIXED: an old mood sound no longer plays after the mood/screen
      changes, and the tick-tock only plays on the FOCUS screen (not on weather etc.)
    * smoother sounds: glides + vibrato (sad = shaky, love = sweet, angry = growl ...)
    * sound is SYNCED with animation: mouth opens on every note, face bounces,
      hearts pop on the "I love you" melody, typewriter blips on big text
    * BIG TEXT: messages you send (dashboard / Telegram) fill the whole OLED in the
      biggest size that fits, typewriter style, auto pages for long text
    * speech bubble is bigger too (size 2 for short messages, 2 lines for long ones)
    * NEW EMOTIONS: silly, wink, cry, shy, I-LOVE-YOU   (+ scared from 4.1)
    * funny texts for every mood, jokes, hiccups, sneezes, yawns
    * AUTO MOOD SWING: Buddy changes mood by himself (toggle SWING in Settings)
    * TOUCH: 1 pet | 2 next screen | 3 song | 4 LOVE | 5 joke | 6+ love line
             hold 1 s = persona | hold 2.5 s = sound ON/OFF  (bar shows progress)
        * smoother animation (25 fps) and smoother face movement
    * MPU: if you carry him for a long time he gets used to it ("kinda fun!"),
      tilt him sideways and he complains

  WIRING
    OLED 1.3" (SH1106 or SSD1306) .. SDA -> D2   SCL -> D1   VCC 3V3  GND
    MPU6050 (GY-521) ............... SDA -> D2   SCL -> D1   VCC 3V3  GND
    VL53L0X (GY-530) distance ...... SDA -> D2   SCL -> D1   VCC 3V3  GND
    TTP223 touch ................... OUT -> D5   VCC 3V3     GND
    Buzzer ......................... (+)  -> D6   (-) -> GND   (active buzzer: set BUZZER_ACTIVE 1)
    Servo LEFT  (360 deg) .......... signal -> D7   (power from the 5 V boost, NOT from the D1 mini)
    Servo RIGHT (360 deg) .......... signal -> D8
    Battery voltage (optional) ..... Vbat -> 100k resistor -> A0   (set USE_BATT_ADC 1)
    All grounds (battery, boost, servos, D1 mini) must be connected together.

  BOOT-PIN NOTES (important!)
    D4 = GPIO2 must be HIGH/floating while booting. A stock TTP223 idles LOW.
      If the board will not boot / flash: bridge the "A" (AHLB) pad on the TTP223
      so it idles HIGH, and set TOUCH_ACTIVE_LEVEL to LOW below.
    (D6 is a normal pin, so the buzzer is safe there.)
    D8 = GPIO15 must be LOW while booting (the servo signal line is fine).

  LIBRARIES (Library Manager): "Adafruit GFX Library", "Adafruit SH110X"
    (or "Adafruit SSD1306" if your 1.3" OLED is an SSD1306), "VL53L0X" by Pololu.
    Board package: ESP8266 core 3.x recommended.


  FIRST START: join the WiFi "DeskBuddy-Setup" (pass buddy1234), pick your WiFi.
  Then open http://buddy.local  ->  Home / Settings.

  DRIVE SAFETY
    * Drive is LOCKED after every boot. Unlock: dashboard Drive tab, or hold the
      touch sensor on the DRIVE screen.
    * There is NO cliff sensor: use it on the floor, not on a desk edge.
    * It stops by itself when lifted, tipped, face-down, shaken, battery low,
      or when the phone stops sending joystick commands (0.6 s).
  =====================================================================
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <EEPROM.h>
#include <Wire.h>
#include <Adafruit_GFX.h>

// 1 = SH1106 (most 1.3" modules),  0 = SSD1306 (a few 1.3" / all 0.96" modules)
#define OLED_IS_SH1106 1
#if OLED_IS_SH1106
  #include <Adafruit_SH110X.h>
#else
  #include <Adafruit_SSD1306.h>
  #define SH110X_WHITE SSD1306_WHITE
  #define SH110X_BLACK SSD1306_BLACK
#endif
#include <VL53L0X.h>                 // Pololu VL53L0X
#include <core_esp8266_waveform.h>   // servo pulses without the Servo library (no clash with tone())
#include <time.h>
#include <sys/time.h>
#include <math.h>
#include "web_pages.h"

// ---- function prototypes (so it also builds where the IDE auto-prototype step is unavailable)
void handleBeep();
bool getTime(struct tm &ti);
void drawCentered(const char* s, int y, uint8_t size);
void showMsg(const char* s, unsigned long ms);
void setMood(uint8_t m, unsigned long ms);
void setScreen(uint8_t n);
void tgNotify(const String& s);
void cleanCopy(const String& in, char* out, int maxLen);
void fmtTime(int h, int m, char* b);
void fmtHM(const char* hhmm, char* out);
bool numLike(const String& s);
String urlEncode(const String& s);
void oledContrast(uint8_t v);
void beep(unsigned int f, unsigned int ms);
void eeReadStr(int addr, char* buf, int maxLen);
void eeWriteStr(int addr, const char* s, int maxLen);
void saveMain();
void saveWifi();
void saveLoc();
void saveTg();
void saveZones();
void saveReminders();
void initDefaults();
void loadAll();
int16_t mpuRead16();
bool mpuInit();
void updateMotion();
uint8_t idleStage();
void interact();
void spawnHeart();
void onPet();
void onShake();
void onFreefall();
void setPersona(uint8_t p);
void sayText(const String& t, int moodIdx);
unsigned long timerRemainingMs();
void startTimer(int m);
void pauseTimer();
void resumeTimer();
void resetTimer();
void toggleTimer();
void updateTimer();
void toggleStopwatch();
int addReminder(int h, int m, uint8_t days, const char* text, bool once);
void fireReminder(const char* text);
void dismissReminder();
void snoozeReminder();
void updateReminderAlert();
int nextInMinutes(int i, int wday, int hour, int minute);
void checkReminders(struct tm &ti);
const char* driveModeName();
const char* driveModeNameLow();
void servoPulse(uint8_t pin, int us);
int speedToUs(int sp, bool inv);
void motorsOut(int l, int r);
void driveStop();
bool setDriveMode(uint8_t m);
void setDriveEnabled(bool e);
void cycleDriveMode();
void updateTof();
void updateBattery();
void followLogic(int &l, int &r);
void wanderLogic(int &l, int &r);
void updateDrive();
void updateDance();
void drawDrive();
int jsonArr(const String& s, const char* key, int from, float* out, int n);
float jsonNum(const String& s, const char* key, int from);
void jsonTime(const String& s, const char* key, int from, char* out);
uint8_t wxKind(int c);
const char* wxText(int c);
String fcText(int i);
String wxSummary();
void fetchWeather();
bool tgRequest(const String& path, String& out);
void tgSendTo(const String& chat, const String& text);
String tgExtractText(const String& body);
int findMood(const String& v);
String statusText();
String remindersText();
void tgHandle(const String& chat, String text);
void tgPoll();
void updateBlink();
void updateGaze();
uint8_t desiredMood();
void updateMood();
void updateHearts();
void handleTaps(uint8_t n);
void updateTouch();
void drawHeart(int x, int y, int r);
void drawBlush(int cx, int cy);
void drawEye(int cx, int cy, bool left);
void drawMouth(int mx, int my);
void drawExtras(int ox, int oy, float t);
void drawBuddy();
void drawBuddySelect();
void drawBubble();
void drawBigCard();
void drawOverlayMessage();
void drawHoldBar();
void drawStatusBar();
void drawClock();
void drawFocusTimer();
void drawStopwatch();
void drawCloud(int x, int y);
void drawWeatherIcon(int x, int y, uint8_t kind);
void drawMiniIcon(int cx, int cy, uint8_t kind);
void drawWeather();
void drawForecast();
void drawWorld();
void drawReminders();
void drawReminderAlert();
void drawSensors();
void drawNetwork();
void drawGameHub();
void gameHubTap();
void calibrateMpuFlat();
void renderFrame();
void startupAnimation();
void bootLog(const char* s);
bool connectWiFi();
void checkForUpdate();
bool isNewerVersion(const String& remote, const String& local);
String otaManifestURL();
void otaScreen(const String& a, const String& b = "", const String& c = "");
void scanToCache();
void startSetupAP();
void stopSetupAP();
void handleRoot();
void handleWifiScan();
void handleWifiSave();
void handleWifiStatus();
void handleNotFound();
void handleStatus();
void handleMood();
void handlePersona();
void handleCharacter();
void handleScreen();
void handleStart();
void handleSw();
void handleRandom();
void handleToggle();
void handleWeather();
void handleSay();
void handleDrive();
void handleMode();
void handleSpeed();
void handleSetLoc();
void handleSetZone();
void handleSetTime();
void handleRemList();
void handleRemAdd();
void handleRemDel();
void handleRemToggle();
void handleTgSave();
void handleTgTest();
void handleRestart();
void handleSong();
void handleScene();
void handleGame();
void startGame(int id);
void drawGame();
void drawFunScene(unsigned long e);
void updateScare();
void drawScared();
void drawMini();
void handleShutdown();
void handleFactory();
void drawKidScene(unsigned long e);
void playScene(int id, bool quiet);
void drawScene();
void updateScenes();
bool sceneOn();
void playBanglaCulture(int id);
void handleLove();
void handleJoke();
void handleCulture();
void setupWebServer();
void tick1s();
bool holdForSetup();
void setup();
void loop();
// ---- sound / feelings / text (new in 4.1 / 4.2)
void sndPushRaw(uint16_t f, uint16_t f2, uint16_t ms, uint8_t vib);
void sTone(uint16_t f, uint16_t ms);
void sGlide(uint16_t f1, uint16_t f2, uint16_t ms, uint8_t vib);
void sRest(uint16_t ms);
void toneOff();
void soundStop();
void moodSfx(uint8_t m);
void songStart(int id);
void showNotice(const char* s, unsigned long ms);
void drawAnthemShow();
void drawDanceExtras(int ox, int oy);
bool anthemShowing();
void songStop();
void songFeed();
void updateSound();
void flushSound();
void onLifted();
void onPutDown();
void onBump();
void onImpact();
int wrapText(const char* s, int cpl, char lines[][23], int maxLines);
void showBig(const char* s, unsigned long ms);
void dismissBig();
bool bigActive();
const char* moodMsg(uint8_t m);
void iLoveYou();
void tellJoke();
void doQuirk();
void updateSwing();
void updateDreamMode();


// ======================= CONFIG =======================

// Optional fallback WiFi (leave empty to use the phone setup page)
const char* DEFAULT_SSID = "SweetHome 2";
const char* DEFAULT_PASS = "01112026";

#define HOSTNAME            "buddy"          // -> http://buddy.local
#define AP_NAME             "DeskBuddy-Setup"
#define AP_PASS             "buddy1234"      // min 8 chars
#define OTA_USER            "admin"          // login for http://buddy.local/update
#define OTA_PASS            "buddy1234"      // CHANGE THIS
#define OTA_FOLLOW_REDIRECTS 1               // set 0 if "setFollowRedirects" gives a compile error (old ESP8266 core)
#define TZ_OFFSET_SECONDS   (6 * 3600)       // UTC+6

// ---- GitHub OTA configuration
#define FW_VERSION              "1.0.0"
#define GITHUB_OWNER            "almamun0101"
#define GITHUB_REPO             "desk-buddy"
#define GITHUB_BRANCH           "main"
#define OTA_CHECK_INTERVAL_MS   60000UL
#define OTA_COUNTDOWN_SECONDS   5


#define BRIEFING_HOUR       7                // morning weather briefing time
#define BRIEFING_MIN        30

#define SDA_PIN             D2
#define SCL_PIN             D1
#define TOUCH_PIN           D5               // GPIO14
#define TOUCH_ACTIVE_LEVEL  HIGH             // LOW if you bridged the AHLB pad
#define USE_BUZZER          1
#define BUZZER_PIN          D6
#define BUZZER_ACTIVE       0                // 1 = ACTIVE buzzer (has its own oscillator), 0 = passive
#define TOUCH_CLICK         1                // short beep on every touch (confirms touch + buzzer work)

#define FRAME_MS            40               // 25 frames per second

// ---- face position (nudge if the face is not exactly centred on YOUR panel)
#define FACE_X_SHIFT        0                // + = right
#define FACE_Y_SHIFT        6                // + = down  (6 centres the face on 64 px)

// ---- drive: 2 continuous-rotation servos ----
#define SERVO_L_PIN         D7
#define SERVO_R_PIN         D8
#define SERVO_L_INVERT      0                // flip if the LEFT wheel turns the wrong way
#define SERVO_R_INVERT      1                // right servo is mounted mirrored
#define SERVO_STOP_US       1500             // trim until a stopped wheel stands still
#define SERVO_DEADBAND_US   45               // pulse offset where the wheel just starts to turn
#define SERVO_RANGE_US      380              // pulse offset at 100 % speed
#define FOLLOW_DIST_MM      200              // keep this distance from your hand / body
#define AVOID_DIST_MM       220              // roam mode: turn away below this distance
#define STOP_DIST_MM        90               // never drive forward below this distance
#define SHAKE_THRESHOLD     5.0f
#define SHAKE_THRESHOLD_DRIVING 10.0f        // motor vibration must not look like a shake
// optional battery voltage: Vbat -> 100k -> A0 (the D1 mini already has a 220k/100k divider)
#define USE_BATT_ADC        0
#define BATT_ADC_SCALE      4.2f             // volts when A0 reads 1023 (calibrate with a multimeter)

#define MPU_ADDR            0x68
#define TILT_SWAP_XY        0
#define TILT_SIGN_X         1
#define TILT_SIGN_Y         1
#define MPU_READ_FAIL_LIMIT 5
#define FACE_DOWN_IS_NEGATIVE_Z 1

// ---- "feelings" tuning (MPU6050)
#define LIFT_JITTER         0.020f           // bigger = harder to trigger "I'm being lifted"
#define REST_JITTER         0.009f           // smaller = needs to be stiller to relax
#define LIFT_TIME_MS        350              // how long the movement must last to count as a lift
#define BUMP_G              0.28f            // knock / table bump strength

// ======================= EEPROM MAP =======================

#define EE_SIZE      512
#define EE_MAGIC     0xB8
#define EE_PERSONA   1
#define EE_FLAGS     2      // bit0 cycle, bit1 night, bit2 sound
#define EE_FOCUS     3
#define EE_PETS      4      // 2 bytes
#define EE_SESSIONS  6      // 2 bytes
#define EE_FLAGS2    8      // bit0 24h, bit1 briefing, bit2 health, bit3 tick-tock OFF, bit4 mood swing OFF
#define EE_DEFAULT_ANIM 10   // 0..19 = always-on default animation, 255 = disabled
#define EE_SSID      16     // 33
#define EE_PASS      52     // 65
#define EE_LAT       120    // 12
#define EE_LON       132    // 12
#define EE_CITY      144    // 12
#define EE_TGTOKEN   160    // 48
#define EE_TGCHAT    208    // 16
#define EE_ZONE0     224    // name 11 + int16 minutes
#define EE_ZONE1     240
#define EE_REM       256    // 8 x 25 bytes
#define EE_GF        460    // her name (17 bytes)
#define EE_GFBD      478    // birthday: month, day
#define EE_GFAN      480    // anniversary: month, day
#define EE_CHARACTER 482    // 0 Buddy, 1 Ghost, 2 Cozmo, 3 Female

// ======================= TYPES =======================

enum Mood : uint8_t {
  M_HAPPY, M_SAD, M_LOVE, M_ANGRY, M_SLEEPY,
  M_COOL, M_DANCE, M_DIZZY, M_SURPRISED, M_BORED,
  M_SCARED, M_SILLY, M_WINK, M_CRY, M_SHY, M_ILY, M_COUNT
};

const char* const MOOD_NAMES[M_COUNT] = {
  "happy", "sad", "love", "angry", "sleepy",
  "cool", "dance", "dizzy", "surprised", "bored",
  "scared", "silly", "wink", "cry", "shy", "iloveyou"
};

enum { P_CHEER, P_SASS, P_LAZY, P_NERD, P_FUNNY, P_HERO, P_BABY, P_GHOST, P_OZMO, P_COUNT };
enum { W_CLEAR, W_CLOUD, W_RAIN, W_STORM, W_FOG, W_SNOW, W_MOON };
enum { SCR_BUDDY, SCR_CLOCK, SCR_FOCUS, SCR_WEATHER, SCR_FORECAST, SCR_WORLD,
       SCR_REMIND, SCR_STOPWATCH, SCR_SENSORS, SCR_NETWORK, SCR_DRIVE, SCR_MINI,
       SCR_BUDDY_SELECT, SCR_GRAVITY, SCR_COUNT };

const char* const DAYS3[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char* const PERSONA_NAMES_L[P_COUNT] = {"cheery", "sassy", "lazy", "nerdy", "funny", "hero", "baby", "ghost", "ozmo"};

// ---- persona idle messages (shown now and then on the buddy screen)
const char* const MSG_CHEER[] = {
  "You got this!", "Drink water!", "Smile :)", "Stretch time!", "Proud of you!",
  "Be awesome!", "Hug a human!", "Yay, you're here!"
};
const char* const MSG_SASS[] = {
  "Still coding?", "Nice bug...", "Ugh. Mondays.", "Touch me again.", "Fiverr can wait",
  "Cool story.", "Talk to my hand", "Wow. Original."
};
const char* const MSG_LAZY[] = {
  "Five more min", "Nap time?", "So tired...", "Snack?", "Is it Friday?",
  "Power nap!", "Too much effort", "*yawns* hi"
};
const char* const MSG_NERD[] = {
  "sudo make coffee", "404: sleep", "It works on mine", "git commit -m fix", "while(1) code;",
  "Hello, World!", "Try reboot?", "Ctrl+Z life"
};

// ---- funny texts for every mood (order = enum Mood)
const char* const MM_HAPPY[]  = {"Life is good!", "Hehe :)", "Beep boop yay!", "Best day ever!"};
const char* const MM_SAD[]    = {"Nobody pets me", "I miss my WiFi", "*sniff*", "Sadness at 100%"};
const char* const MM_LOVE[]   = {"You're my fav!", "Aww <3", "Heart at 100%", "Cuddle mode ON"};
const char* const MM_ANGRY[]  = {"I'M NOT ANGRY!", "Grr. Bug found.", "Who ate my byte?", "Hmph!!"};
const char* const MM_SLEEPY[] = {"Zzz... 5 min", "Need coffee...", "Low power mode", "*yaaawn*"};
const char* const MM_COOL[]   = {"Too cool 4 u", "Shades ON", "Cool story bro", "Smooth."};
const char* const MM_DANCE[]  = {"Dance break!", "Boop-bop-beep!", "Watch my moves", "Party robot!"};
const char* const MM_DIZZY[]  = {"Room spinning", "Wheeee... ugh", "Where am I?", "Too many bits!"};
const char* const MM_SURP[]   = {"WHAT?!", "No way!", "Plot twist!", "Omg omg omg"};
const char* const MM_BORED[]  = {"So boooored", "Tell me a joke", "Entertain me", "Is it lunch yet?"};
const char* const MM_SCARED[] = {"Ghosts?!", "Don't leave me", "Monsters!", "I'm not scared"};
const char* const MM_SILLY[]  = {"Blah blah blah", "Bleeehh!", "I'm a potato", "Banana!"};
const char* const MM_WINK[]   = {"Hey there ;)", "Smooth, huh?", "Psst... hi", "You + me ;)"};
const char* const MM_CRY[]    = {"Waaaah :'(", "Who hurt me?", "My pixel hurts", "Need a hug"};
const char* const MM_SHY[]    = {"Oh stop it...", "*blush*", "Don't look!", "Hehe... thanks"};
const char* const MM_ILY[]    = {"I LOVE YOU", "LOVE YOU!!", "You + me = <3", "Love you 3000"};

struct MoodMsgSet { const char* const* msgs; uint8_t n; };
const MoodMsgSet MOOD_MSGS[M_COUNT] = {
  {MM_HAPPY, 4}, {MM_SAD, 4}, {MM_LOVE, 4}, {MM_ANGRY, 4}, {MM_SLEEPY, 4},
  {MM_COOL, 4}, {MM_DANCE, 4}, {MM_DIZZY, 4}, {MM_SURP, 4}, {MM_BORED, 4},
  {MM_SCARED, 4}, {MM_SILLY, 4}, {MM_WINK, 4}, {MM_CRY, 4}, {MM_SHY, 4}, {MM_ILY, 4}
};

const char* const PET_MSGS[] = {
  "Hehe tickles!", "Do it again!", "Purr... beep", "More pats pls", "Best human!", "That's the spot!"
};

#define N_JOKES 9
const char* const JOKES[N_JOKES] = {
  "Why do robots never panic? Nerves of steel!",
  "I told my WiFi a joke. It had no connection.",
  "I'm not lazy. I'm on energy saving mode.",
  "Why was the LED sad? Nobody turned it on.",
  "There are 10 types of people: who get binary and who don't.",
  "Debugging: being the detective in a crime you committed.",
  "My battery is at 1%. So is my motivation.",
  "Why did the robot go to school? To improve his bytes!",
  "I would tell a UDP joke, but you might not get it."
};

struct Personality {
  const char* name;
  float speed;
  uint8_t idle[4];
  const char* const* idleMsg;
  uint8_t idleN;
  const char* greet;
  const char* petMsg;
  const char* shakeMsg;
  const char* wakeMsg;
};

const Personality PERSONAS[P_COUNT] = {
  { "CHEERY", 1.25f, {M_HAPPY, M_LOVE, M_DANCE, M_WINK},     MSG_CHEER, 8,
    "Hi friend!",      "Aww thank you!",   "Wheeee!",             "Good morning!" },
  { "SASSY",  1.0f,  {M_COOL,  M_BORED, M_ANGRY, M_WINK},    MSG_SASS,  8,
    "Oh. You again.",  "...fine. One pat.", "Hey! Rude!!",         "Ugh. Awake." },
  { "LAZY",   0.6f,  {M_BORED, M_SLEEPY, M_SLEEPY, M_HAPPY}, MSG_LAZY,  8,
    "*yawn* hi...",    "mmm... nice...",   "Earthquake?!",        "5 more min..." },
  { "NERDY",  1.0f,  {M_HAPPY, M_SURPRISED, M_COOL, M_SILLY}, MSG_NERD, 8,
    "Booting v4.2...", "Affection++",      "Segfault!!",          "Process resumed" },
  { "FUNNY",  1.3f,  {M_SILLY, M_WINK, M_DANCE, M_HAPPY},     MSG_CHEER, 8,
    "Joke time!",      "Hehe tickles!",    "Washing machine?!",   "Did I snore?" },
  { "HERO",   1.1f,  {M_COOL,  M_HAPPY, M_SURPRISED, M_WINK}, MSG_NERD,  8,
    "Hero is here!",   "For you, always!", "Hold on tight!",      "Ready for duty!" },
  { "BABY",   0.9f,  {M_LOVE,  M_SLEEPY, M_HAPPY, M_SURPRISED}, MSG_CHEER, 8,
    "Goo goo!",        "Hihi more!",       "Waaah!",              "Mumma?" },
  { "GHOST",  1.15f, {M_SCARED, M_SURPRISED, M_SILLY, M_SLEEPY}, MSG_CHEER, 8,
    "Boo! Did I scare you?", "Hehe... spooky hugs!", "Eek! A human!", "Back from the shadows!" },
  { "OZMO",   1.0f,  {M_COOL, M_HAPPY, M_DANCE, M_WINK}, MSG_NERD, 8,
    "Ozmo online!", "Boop! Nice!", "Whoa, reboot!", "Systems awake!" }
};

#define PERSONA (PERSONAS[persona])

struct Reminder {
  uint8_t hour, min, days, flags;   // flags: 0x80 used, 0x01 enabled, 0x02 once
  char text[21];
};

// ======================= GLOBALS =======================

#if OLED_IS_SH1106
Adafruit_SH1106G display(128, 64, &Wire, -1);
#else
Adafruit_SSD1306 display(128, 64, &Wire, -1);
#endif
ESP8266WebServer server(80);
DNSServer dns;

// persisted settings
uint8_t persona = P_CHEER;
uint8_t characterStyle = 0; // independent body style: Buddy/Ghost/Cozmo/Female
bool autoCycle = false, nightEnabled = true, soundOn = true;
bool use24h = true, briefingOn = true, healthOn = true;
int focusMinutes = 25;
unsigned int pets = 0, focusSessions = 0;
char wifiSsid[33] = "", wifiPass[65] = "";
char wxLat[12] = "23.8103", wxLon[12] = "90.4125", wxName[12] = "DHAKA";
char tgToken[48] = "", tgChat[16] = "";
char zoneName[2][11] = {"LONDON", "NEW YORK"};
int16_t zoneOff[2] = {0, -300};
Reminder rems[8];

// runtime
uint8_t mood = M_HAPPY;
unsigned long moodUntil = 0, nextDrift = 0;
uint8_t screenMode = 0;
unsigned long lastCycle = 0;
uint8_t cycleIdx = 0;
// Auto-cycle intentionally excludes Weather, Forecast and World Clock.
const uint8_t CYCLE_LIST[6] = {SCR_BUDDY, SCR_CLOCK, SCR_FOCUS, SCR_REMIND, SCR_SENSORS, SCR_STOPWATCH};
const uint8_t USER_SCREEN_LIST[] = {SCR_BUDDY, SCR_CLOCK, SCR_FOCUS, SCR_REMIND, SCR_STOPWATCH, SCR_SENSORS, SCR_MINI, SCR_BUDDY_SELECT, SCR_GRAVITY};
bool nightNow = false;

unsigned long animationFrame = 0;
unsigned long lastFrame = 0, lastMotion = 0, lastTick = 0, lastWiFiCheck = 0;
unsigned long lastInteraction = 0, nextIdleMsg = 0;

char msgBuf[41] = "";
unsigned long msgUntil = 0;

float eyeOpen = 1.0f;
bool blinking = false;
unsigned long nextBlink = 0, blinkEnd = 0;
float gazeX = 0, gazeY = 0, gazeTX = 0, gazeTY = 0;
unsigned long nextGazeChange = 0;

bool touchDown = false, longHandled = false, holdBeep1 = false, holdBeep2 = false;
unsigned long touchStart = 0, lastTapTime = 0;
uint8_t tapCount = 0, petBurst = 0;
unsigned long lastPetTime = 0;

bool timerRunning = false, timerFinished = false;
unsigned long timerEnd = 0, timerDuration = 25 * 60, timerTotal = 25 * 60;

bool swRunning = false;
unsigned long swStart = 0, swAccum = 0;

bool mpuOk = false;
float ax = 0, ay = 0, az = 1, mpuTemp = 0, tiltX = 0, tiltY = 0, shakeEnergy = 0;
uint8_t freefallCount = 0;
unsigned long lastShakeEvent = 0, lastFreefallEvent = 0, faceDownSince = 0;
bool faceDown = false;
unsigned int shakes = 0;

// weather data
bool wxValid = false;
float wxTemp = 0, wxFeels = 0, wxWind = 0;
int wxHum = 0, wxCode = 0, wxIsDay = 1;
float dMax[3] = {0, 0, 0}, dMin[3] = {0, 0, 0};
int dCode[3] = {0, 0, 0}, dRain[3] = {0, 0, 0};
char sunriseS[6] = "--:--", sunsetS[6] = "--:--";
uint8_t wxPrevKind = 255;
unsigned long nextWeatherFetch = 0;
int lastBriefDay = -1;

// reminders
int remFiredKey[8];
bool remAlertActive = false, snoozeActive = false;
char remText[21] = "", snoozeText[21] = "";
unsigned long remAlertEnd = 0, nextRemBeep = 0, snoozeUntil = 0;

int lastChimeHour = -1, lastReminderKey = -1;

// network / telegram
bool apMode = false, mdnsOn = false;
unsigned long lastOtaCheck = 0;
bool otaUpdateInProgress = false;
bool otaCheckedThisConnection = false;
bool wifiConnectPending = false, wifiConnectFailed = false;
unsigned long wifiConnectStart = 0;
unsigned long restartAt = 0;
uint16_t apOffCount = 0;
String scanJson = "[]";
WiFiClientSecure tgClient;
HTTPClient tgHttp;
bool tgInit = false, tgSynced = false;
long tgOffset = 0;
unsigned long nextTgPoll = 0;
String tgOutQ = "";

uint8_t bootRow = 0;

struct Heart { float x, y; bool on; };
Heart hearts[10];
static const uint8_t HEART7[] PROGMEM = {0x6C, 0xFE, 0xFE, 0x7C, 0x38, 0x10};

// ======================= SOUND / SONG / MOTION / TEXT STATE =======================
#define SND_Q 48
struct SndNote { uint16_t f; uint16_t f2; uint16_t ms; uint8_t vib; };   // f2 = glide target, vib = vibrato depth
SndNote sndQ[SND_Q];
uint8_t sndHead = 0, sndCnt = 0;
bool notePlaying = false, toneIsOn = false;
SndNote curNote;
unsigned long noteStart = 0, noteGapAt = 0, lastToneUpd = 0;
uint16_t lastToneF = 0;
bool tickOn = true;                 // tick-tock sound on the focus timer
bool swingOn = true;                // auto mood swing
bool songActive = false;
uint8_t msgScreen = 0;              // screen a bubble/notice belongs to (0 = buddy)
uint8_t remPage = 0;                // reminders screen page
unsigned long sceneStart = 0, sceneUntil = 0, nextScene = 60000;
uint8_t scene = 0;
// Optional persistent animation that replaces the Buddy face on the default screen.
bool defaultAnimOn = false;
uint8_t defaultAnimScene = 18;
#define TILT_SIGN 1                 // change to -1 if left and right come out swapped
int8_t scareDir = 0;                // -1 left, +1 right, +2 look down, -2 look up
unsigned long scareUntil = 0;
uint8_t gameId = 0;                 // 0 menu, 1 catch star, 2 jump run, 3 tap rush, 4 level balance
uint8_t gameMenuSelected = 0;
bool gameMenuArmed = false;             // retained for menu reset compatibility
unsigned long gameMenuMoveAt = 0;
bool gameMenuTiltLatched = false;
unsigned long gGameStartedAt = 0;
int gTapX = 64, gTapY = 32;
bool gEndChoicePlay = true, gPlayerWon = false;
float gx_ = 64, gItemX = 0, gItemY = 0, gJump = 0, gVel = 0;
int gScore = 0, gLives = 3;
unsigned long gLast = 0, gOverAt = 0;
uint8_t mpuReadFailures = 0;
bool mpuDataValid = false;
unsigned long mpuRetryAt = 0;
uint8_t miniFlip = 0;               // tap swaps the mini screen early
char wxErr[20] = "";               // why the last weather fetch failed
unsigned long offAt = 0;            // shut down time (0 = not shutting down)
bool sensorBig = true;              // open directly on the simple bubble-level view
uint8_t buddyPreview = 0;
int8_t lastTiltNav = 0;
unsigned long tiltNavAt = 0;
// User-verified physical mounting: chip DOWN, MPU pins toward REAR.
// Flat calibration supplied in m/s^2; convert to g for raw accel values.
const float MPU_FLAT_X_G = 0.38f / 9.80665f;
const float MPU_FLAT_Y_G = 0.48f / 9.80665f;
const float MPU_FLAT_Z_G = -9.54f / 9.80665f;
float levelZeroX = MPU_FLAT_Y_G, levelZeroY = MPU_FLAT_X_G;
float mpuZeroX = MPU_FLAT_X_G, mpuZeroY = MPU_FLAT_Y_G, mpuZScale = 1.0f / fabsf(MPU_FLAT_Z_G);
float gravityBallX = 64.0f, gravityBallY = 32.0f, gravityBallVX = 0.0f, gravityBallVY = 0.0f;
unsigned long gravityBallLast = 0;
float levelBallX = 64.0f, levelBallY = 32.0f, levelBallVX = 0.0f, levelBallVY = 0.0f;
uint8_t songId = 0, songPos = 0, songNext = 0;
float noteKick = 0;                 // face bounce on every note
float mouthAmp = 0;                 // mouth opening, driven by the sound
bool heartOnNote = false;           // a heart pops on every note (love melodies)
int8_t pendingMood = -1;
bool sfxTouched = false, quietMood = false;

enum { MS_REST, MS_HELD };
uint8_t motionState = MS_REST;      // MS_HELD = lifted in the air
bool heldComfort = false;           // held for a long time: not scared any more
float jitter = 0, prevMag = 1.0f;
unsigned long busySince = 0, calmSince = 0, heldSince = 0, nextScaredSfx = 0;
unsigned long shiverUntil = 0, bumpAt = 0, lastBump = 0, lastImpact = 0, lastDriveMove = 0;
unsigned long tiltedSince = 0;
bool tiltedNoted = false;

// big text card (messages you send)
char bigBuf[81] = "";
char bigLines[12][23];
uint8_t bigN = 0, bigSize = 1, bigRows = 6, bigPages = 1;
unsigned long bigStart = 0, bigUntil = 0;
int bigLastRev = -1;
#define BIG_PAGE_MS 3400

float faceLift = 0, liftT = 0, liftNext = 0;   // face slides up when a bubble is shown
unsigned long nextSwing = 0;
unsigned long nextDream = 0;  // occasional playful events while Buddy is in idle sleep mode

// ---- her name + love shows (v4.3)
char gfName[17] = "";
uint8_t gfBdMon = 0, gfBdDay = 0, gfAnMon = 0, gfAnDay = 0;
int lastSpecialDay = -1;
enum { NS_NONE, NS_LOVE, NS_BDAY, NS_MISS, NS_KISS, NS_SORRY, NS_NIGHT, NS_MORNING, NS_HUG, NS_ANNIV, NS_COUNT };
uint8_t nsKind = NS_NONE;
unsigned long nsStart = 0, nsUntil = 0;
bool nsMelody = false;
int nsLastLetters = 0;

// ======================= SMALL HELPERS =======================

bool getTime(struct tm &ti) {
  time_t t = time(nullptr);
  if (t < 100000) return false;
  localtime_r(&t, &ti);
  return true;
}

void drawCentered(const char* s, int y, uint8_t size) {
  display.setTextSize(size);
  int w = strlen(s) * 6 * size;
  int x = (128 - w) / 2;
  if (x < 0) x = 0;
  display.setCursor(x, y);
  display.print(s);
}

bool msgActive() { return (long)(msgUntil - millis()) > 0; }

void showMsg(const char* s, unsigned long ms) {
  strncpy(msgBuf, s, sizeof(msgBuf) - 1);
  msgBuf[sizeof(msgBuf) - 1] = 0;
  msgUntil = millis() + ms;
  msgScreen = SCR_BUDDY;            // buddy chatter stays on the buddy screen
}

// a message that answers what the user just did: shown on the current screen
void showNotice(const char* s, unsigned long ms) {
  showMsg(s, ms);
  msgScreen = screenMode;
}

bool anthemShowing() {
  return songActive && songId == 7;
}

void setMood(uint8_t m, unsigned long ms) {
  if (songActive && songId != 7 && m != M_DANCE) return; // national anthem may change emotion
  if (!quietMood && soundOn) pendingMood = m;      // replay emotion sound even when the same mood is selected again
  mood = m;
  moodUntil = ms ? millis() + ms : 0;
}

void poke() { lastInteraction = millis(); nextDream = 0; }

void setScreen(uint8_t n) {
  uint8_t ns = n % SCR_COUNT;
  if (ns == SCR_NETWORK) ns = SCR_BUDDY; // Network is no longer an OLED screen.
  if (ns != screenMode && !songActive && nsKind == NS_NONE) soundStop();   // old sounds must not follow you to another screen
  screenMode = ns;
  if (screenMode == SCR_BUDDY_SELECT) buddyPreview = persona;
  if (screenMode != SCR_BUDDY) { pendingMood = -1; msgUntil = 0; }
  lastCycle = millis();
}

const char* moodMsg(uint8_t m) {
  if (m >= M_COUNT) m = M_HAPPY;
  const MoodMsgSet& s = MOOD_MSGS[m];
  return s.msgs[random(0, s.n)];
}

// word-wrap text into lines of at most cpl characters
int wrapText(const char* s, int cpl, char lines[][23], int maxLines) {
  int n = 0, i = 0, len = strlen(s);
  while (i < len && n < maxLines) {
    while (i < len && s[i] == ' ') i++;
    if (i >= len) break;
    int remain = len - i;
    int take = remain;
    if (remain > cpl) {
      take = cpl;
      for (int k = cpl; k > 0; k--) {
        if (s[i + k] == ' ') { take = k; break; }
      }
    }
    int c = 0;
    for (int k = 0; k < take && c < 22; k++) lines[n][c++] = s[i + k];
    while (c > 0 && lines[n][c - 1] == ' ') c--;
    lines[n][c] = 0;
    n++;
    i += take;
  }
  return n;
}

bool bigActive() { return (long)(bigUntil - millis()) > 0; }

void dismissBig() {
  bigUntil = 0;
  if (nsKind != NS_NONE) { nsKind = NS_NONE; heartOnNote = false; }
}

// Show text on the whole screen in the biggest size that fits (typewriter style).
// ms = 0 -> automatic duration.
void showBig(const char* s, unsigned long ms) {
  cleanCopy(String(s), bigBuf, sizeof(bigBuf));
  int len = strlen(bigBuf);
  if (len == 0) return;
  static const uint8_t cplArr[3] = {6, 10, 20};     // size 3, size 2, size 1
  static const uint8_t rowsArr[3] = {2, 3, 6};
  bigSize = 1; bigRows = 6; bigN = 0;
  for (int k = 0; k < 3; k++) {
    int n = wrapText(bigBuf, cplArr[k], bigLines, 12);
    if (n <= rowsArr[k] || k == 2) {
      bigSize = 3 - k;
      bigRows = rowsArr[k];
      bigN = n;
      break;
    }
  }
  bigPages = (bigN + bigRows - 1) / bigRows;
  if (bigPages < 1) bigPages = 1;
  bigStart = millis();
  if (ms == 0) {
    ms = 2500UL + (unsigned long)len * 45UL + (unsigned long)(bigPages - 1) * BIG_PAGE_MS;
    if (ms < 5000) ms = 5000;
    if (ms > 25000) ms = 25000;
  }
  bigUntil = bigStart + ms;
  bigLastRev = -1;
  poke();
}

void tgNotify(const String& s) {
  (void)s; // Telegram integration removed in this build.
}

// keep text safe for JSON / HTML / OLED
void cleanCopy(const String& in, char* out, int maxLen) {
  int n = 0;
  for (size_t i = 0; i < in.length() && n < maxLen - 1; i++) {
    char c = in[i];
    if (c < 32 || c > 126) c = '?';
    if (c == '"' || c == '\\' || c == '<' || c == '>' || c == '&') c = ' ';
    out[n++] = c;
  }
  out[n] = 0;
}

void fmtTime(int h, int m, char* b) {
  if (use24h) {
    sprintf(b, "%02d:%02d", h, m);
  } else {
    int hh = h % 12;
    if (hh == 0) hh = 12;
    sprintf(b, "%d:%02d%c", hh, m, h < 12 ? 'A' : 'P');
  }
}

void fmtHM(const char* hhmm, char* out) {
  int h = 0, m = 0;
  if (sscanf(hhmm, "%d:%d", &h, &m) == 2) fmtTime(h, m, out);
  else strcpy(out, "--:--");
}

bool numLike(const String& s) {
  if (s.length() < 1 || s.length() > 11) return false;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (!((c >= '0' && c <= '9') || c == '.' || c == '-')) return false;
  }
  return true;
}

String urlEncode(const String& s) {
  String o;
  o.reserve(s.length() * 3);
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
    else { o += '%'; o += hex[c >> 4]; o += hex[c & 15]; }
  }
  return o;
}

// ======================= DRIVE (globals) =======================

enum { DM_STOP, DM_MANUAL, DM_FOLLOW, DM_WANDER };
VL53L0X tof;
bool tofOk = false;
int tofMM = 2000;
unsigned long tofStamp = 0, lastTofPoll = 0;
bool driveEnabled = false;                 // always LOCKED after boot
uint8_t driveMode = DM_STOP;
uint8_t driveMax = 60;                     // speed limit in %
int manualX = 0, manualY = 0;
unsigned long manualStamp = 0, manualHold = 600;
int curL = 0, curR = 0;                    // current wheel speeds (-100..100)
unsigned long lastDriveTick = 0, liftedUntil = 0, lastSeen = 0, wanderUntil = 0, tipSince = 0;
uint8_t wanderState = 0;
int wanderDir = 1;
float battV = 0;
bool lowBatt = false;
int lastUsL = -1, lastUsR = -1;
bool danceActive = false;
uint8_t danceRoutine = 0, danceStep = 0;
unsigned long danceStepAt = 0;

void oledContrast(uint8_t v) {
#if OLED_IS_SH1106
  display.setContrast(v);
#else
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(v);
#endif
}

// ======================= SOUND =======================
// Non-blocking engine: notes (with glide + vibrato) go into a queue and
// updateSound() plays them, so the web page / touch / OLED never freeze.
// Every new "sound event" clears the queue first, so an old sound can never
// play after the mood or screen has changed.

void sndPushRaw(uint16_t f, uint16_t f2, uint16_t ms, uint8_t vib) {
#if USE_BUZZER
  if (sndCnt >= SND_Q) return;
  sndQ[(sndHead + sndCnt) % SND_Q] = SndNote{f, f2, ms, vib};
  sndCnt++;
#endif
}
void sTone(uint16_t f, uint16_t ms)                                   { if (soundOn) sndPushRaw(f, 0, ms, 0); }
void sGlide(uint16_t f1, uint16_t f2, uint16_t ms, uint8_t vib)      { if (soundOn) sndPushRaw(f1, f2, ms, vib); }
void sRest(uint16_t ms)                                               { if (soundOn) sndPushRaw(0, 0, ms, 0); }

void startTone(uint16_t f) {
#if USE_BUZZER
#if BUZZER_ACTIVE
  digitalWrite(BUZZER_PIN, HIGH);
#else
  tone(BUZZER_PIN, f);
#endif
  lastToneF = f;
  toneIsOn = true;
#endif
}

void setToneF(float f) {
#if USE_BUZZER && !BUZZER_ACTIVE
  int nf = (int)f;
  if (nf < 60) nf = 60;
  if (abs(nf - (int)lastToneF) > 2) { tone(BUZZER_PIN, (unsigned int)nf); lastToneF = nf; }
#endif
}

void toneOff() {
#if USE_BUZZER
  if (!toneIsOn) return;
#if BUZZER_ACTIVE
  digitalWrite(BUZZER_PIN, LOW);
#else
  noTone(BUZZER_PIN);
#endif
  toneIsOn = false;
#endif
}

void soundStop() { sndCnt = 0; toneOff(); notePlaying = false; heartOnNote = false; }

// UI beep: just adds to the queue (clicks, small confirmations). beep(0, ms) = silence
void beep(unsigned int f, unsigned int ms) {
  if (!soundOn) return;
  sfxTouched = true;
  sndPushRaw(f, 0, ms, 0);
}

// start a new sound effect: clear old sounds first (false = a song is playing, skip the effect)
bool sfxBegin() {
  sfxTouched = true;
  if (songActive) return false;
  soundStop();
  return true;
}

// ---- sound effects (each one replaces whatever was playing)
void chirpHappy()  { if (!sfxBegin()) return; sGlide(1500, 2300, 90, 0); sTone(2700, 90); }
void chirpAngry()  { if (!sfxBegin()) return; for (int i = 0; i < 3; i++) { sGlide(260, 140, 110, 0); sRest(25); } sGlide(180, 110, 250, 2); }
void chirpScream() { if (!sfxBegin()) return; sGlide(900, 2900, 260, 0); sGlide(2900, 2000, 200, 3); sGlide(2000, 1000, 300, 2); }
void chirpDizzy()  { if (!sfxBegin()) return; for (int i = 0; i < 3; i++) { sGlide(600, 1200, 100, 0); sGlide(1200, 600, 100, 0); } }
void chirpScared() { if (!sfxBegin()) return; sGlide(800, 2200, 110, 0); sGlide(2200, 1900, 120, 3); }
void sfxNervous()  { if (!sfxBegin()) return; for (int i = 0; i < 4; i++) { sGlide(1500, 1650, 45, 0); sRest(35); } }
void sfxRelax()    { if (!sfxBegin()) return; sGlide(1100, 500, 520, 2); sRest(120); sGlide(784, 1047, 140, 0); sTone(1319, 260); }
void sfxOuch()     { if (!sfxBegin()) return; sGlide(700, 300, 120, 0); sGlide(300, 150, 320, 3); }
void sfxBump()     { if (!sfxBegin()) return; sGlide(300, 900, 70, 0); sGlide(900, 500, 90, 0); sGlide(500, 1200, 120, 0); }
void sfxLaugh()    { if (!sfxBegin()) return; for (int i = 0; i < 5; i++) { sGlide(1100 - i * 60, 800 - i * 40, 80, 0); sRest(55); } }
void sfxWake()     { if (!sfxBegin()) return; sGlide(300, 700, 200, 1); sTone(900, 100); }
void sfxHiccup()   { if (!sfxBegin()) return; sGlide(500, 1000, 70, 0); }
void sfxSneeze()   { if (!sfxBegin()) return; sGlide(700, 1000, 160, 0); sRest(120); sGlide(1000, 1600, 120, 0); sRest(240); for (int i = 0; i < 5; i++) sTone(300 + random(0, 500), 25); }
void sfxFanfare()  { if (!sfxBegin()) return; sTone(1047, 100); sTone(1319, 100); sTone(1568, 100); sGlide(1568, 2093, 220, 0); sRest(60); sTone(1568, 90); sGlide(2093, 2349, 400, 1); }
void chime()       { if (!sfxBegin()) return; sTone(1568, 150); sTone(1319, 150); sTone(1175, 150); sTone(784, 320); }
void alarmBeeps()  { if (!sfxBegin()) return; for (int i = 0; i < 4; i++) { sTone(2700, 150); sRest(90); } }

// "I love you": I (short) - lo-ove (glide up) - you (glide down), then sparkles. Hearts pop on every note.
void pushILY() {
  heartOnNote = true;
  sTone(880, 110); sGlide(1175, 1568, 300, 2); sGlide(1568, 1319, 420, 3); sRest(140);
  sTone(1047, 110); sGlide(1397, 1865, 300, 2); sGlide(1865, 1568, 520, 3); sRest(120);
  sTone(2093, 70); sTone(2637, 70); sTone(3136, 70); sGlide(4186, 3136, 320, 3);
}
void sfxILY() { if (!sfxBegin()) return; pushILY(); }

// sound for each mood (played when the mood changes, unless an effect above already took over)
void moodSfx(uint8_t m) {
  if (!soundOn || songActive || nightNow) return;
  soundStop();
  switch (m) {
    case M_HAPPY:  sGlide(1400, 2200, 90, 0); sTone(2600, 110); break;
    case M_SAD:    sGlide(520, 440, 260, 2); sGlide(440, 370, 300, 3); sGlide(370, 260, 600, 3); break;
    case M_LOVE:   heartOnNote = true; sGlide(1047, 1319, 110, 0); sGlide(1319, 1568, 110, 0); sGlide(1568, 2093, 260, 2); break;
    case M_ANGRY:  for (int i = 0; i < 3; i++) { sGlide(240, 130, 120, 0); sRest(30); } sGlide(170, 100, 300, 2); break;
    case M_SLEEPY: sGlide(900, 350, 800, 2); sRest(80); sGlide(500, 300, 500, 1); break;
    case M_COOL:   sGlide(700, 900, 140, 0); sRest(40); sGlide(900, 1400, 280, 1); break;
    case M_DANCE:  sGlide(1047, 1319, 90, 0); sTone(1047, 80); sTone(1568, 80); sGlide(1319, 2093, 160, 0); break;
    case M_DIZZY:  for (int i = 0; i < 3; i++) { sGlide(600, 1200, 100, 0); sGlide(1200, 600, 100, 0); } break;
    case M_SURPRISED: sGlide(400, 2300, 150, 0); sRest(30); sTone(1900, 90); break;
    case M_BORED:  sGlide(420, 330, 350, 1); sRest(100); sGlide(330, 300, 400, 1); break;
    case M_SCARED: for (int i = 0; i < 5; i++) { sGlide(1500, 1750, 40, 0); sRest(35); } break;
    case M_SILLY:  for (int i = 0; i < 6; i++) { sGlide(180, 240, 40, 0); sGlide(240, 180, 40, 0); } sGlide(300, 1400, 150, 0); break;
    case M_WINK:   sTone(1800, 50); sRest(60); sGlide(1200, 2400, 120, 0); break;
    case M_CRY:    sGlide(900, 600, 200, 3); sGlide(600, 450, 250, 3); sGlide(900, 500, 300, 3); break;
    case M_SHY:    sGlide(1200, 1500, 120, 2); sRest(60); sGlide(1500, 1300, 200, 3); break;
    case M_ILY:    pushILY(); break;
  }
}

// ---- songs (traditional tunes). {frequency Hz, length in units}; 0 Hz = rest
#define N_R  0
#define N_C4 262
#define N_D4 294
#define N_E4 330
#define N_F4 349
#define N_G4 392
#define N_A4 440
#define N_B4 494
#define N_C5 523
#define N_D5 587
#define N_E5 659
#define N_F5 698
#define N_G5 784

struct SongNote { uint16_t f; uint8_t u; };
struct SongDef { const char* name; const SongNote* notes; uint8_t n; uint8_t unitMs; };

const SongNote SONG_HB[] = {
  {N_G4,3},{N_G4,1},{N_A4,4},{N_G4,4},{N_C5,4},{N_B4,8},
  {N_G4,3},{N_G4,1},{N_A4,4},{N_G4,4},{N_D5,4},{N_C5,8},
  {N_G4,3},{N_G4,1},{N_G5,4},{N_E5,4},{N_C5,4},{N_B4,4},{N_A4,8},
  {N_F5,3},{N_F5,1},{N_E5,4},{N_C5,4},{N_D5,4},{N_C5,12}
};
const SongNote SONG_TW[] = {
  {N_C4,4},{N_C4,4},{N_G4,4},{N_G4,4},{N_A4,4},{N_A4,4},{N_G4,8},
  {N_F4,4},{N_F4,4},{N_E4,4},{N_E4,4},{N_D4,4},{N_D4,4},{N_C4,8},
  {N_G4,4},{N_G4,4},{N_F4,4},{N_F4,4},{N_E4,4},{N_E4,4},{N_D4,8},
  {N_G4,4},{N_G4,4},{N_F4,4},{N_F4,4},{N_E4,4},{N_E4,4},{N_D4,8},
  {N_C4,4},{N_C4,4},{N_G4,4},{N_G4,4},{N_A4,4},{N_A4,4},{N_G4,8},
  {N_F4,4},{N_F4,4},{N_E4,4},{N_E4,4},{N_D4,4},{N_D4,4},{N_C4,12}
};
const SongNote SONG_JB[] = {
  {N_E4,4},{N_E4,4},{N_E4,8},{N_E4,4},{N_E4,4},{N_E4,8},
  {N_E4,4},{N_G4,4},{N_C4,6},{N_D4,2},{N_E4,12},{N_R,4},
  {N_F4,4},{N_F4,4},{N_F4,6},{N_F4,2},{N_F4,4},{N_E4,4},{N_E4,4},{N_E4,2},{N_E4,2},
  {N_E4,4},{N_D4,4},{N_D4,4},{N_E4,4},{N_D4,8},{N_G4,8}
};
const SongNote SONG_OD[] = {
  {N_E4,4},{N_E4,4},{N_F4,4},{N_G4,4},{N_G4,4},{N_F4,4},{N_E4,4},{N_D4,4},
  {N_C4,4},{N_C4,4},{N_D4,4},{N_E4,4},{N_E4,6},{N_D4,2},{N_D4,8},
  {N_E4,4},{N_E4,4},{N_F4,4},{N_G4,4},{N_G4,4},{N_F4,4},{N_E4,4},{N_D4,4},
  {N_C4,4},{N_C4,4},{N_D4,4},{N_E4,4},{N_D4,6},{N_C4,2},{N_C4,12}
};

// Three original short electronic tunes added for DeskBuddy.
const SongNote SONG_NEON[] = {
  {N_C5,2},{N_E5,2},{N_G5,3},{N_E5,2},{N_C5,2},{N_G4,3},
  {N_A4,2},{N_C5,2},{N_E5,3},{N_D5,2},{N_B4,2},{N_G4,4}
};
const SongNote SONG_ROBOT[] = {
  {N_C4,2},{N_R,1},{N_C4,2},{N_G4,2},{N_R,1},{N_E4,2},
  {N_C5,3},{N_G4,2},{N_E4,2},{N_D4,2},{N_G4,4}
};
const SongNote SONG_BUBBLE[] = {
  {N_G4,2},{N_C5,2},{N_E5,2},{N_G5,4},{N_E5,2},{N_C5,2},
  {N_D5,2},{N_F5,2},{N_A4,2},{N_F5,3},{N_E5,2},{N_C5,4}
};

// Short buzzer-friendly opening motif of Bangladesh's public-domain national anthem.
// This is an abbreviated instrumental melody, not a full-fidelity recording.
const SongNote SONG_SONAR_BANGLA[] = {
  {N_D4,3},{N_E4,2},{N_G4,3},{N_A4,2},{N_G4,3},{N_E4,3},
  {N_D4,4},{N_E4,2},{N_G4,3},{N_A4,2},{N_G4,3},{N_E4,3},
  {N_D4,3},{N_E4,2},{N_G4,3},{N_A4,2},{N_G4,3},{N_E4,3},
  {N_D4,6},{N_R,2}
};

// Original patriotic two-part fanfare for the "Joy Bangla" ringtone option.
const SongNote SONG_JOY_BANGLA[] = {
  {N_G4,2},{N_C5,2},{N_E5,3},{N_G5,4},{N_E5,2},{N_G5,2},
  {N_C5,3},{N_G4,3},{N_C5,5},{N_R,2},
  {N_E5,2},{N_G5,2},{N_C5,3},{N_G5,3},{N_E5,2},{N_C5,5}
};
#define N_SONGS 9
const SongDef SONGS[N_SONGS] = {
  {"Happy Birthday!", SONG_HB, sizeof(SONG_HB) / sizeof(SongNote), 105},
  {"Twinkle Twinkle", SONG_TW, sizeof(SONG_TW) / sizeof(SongNote), 95},
  {"Jingle Bells",    SONG_JB, sizeof(SONG_JB) / sizeof(SongNote), 85},
  {"Ode to Joy",      SONG_OD, sizeof(SONG_OD) / sizeof(SongNote), 95},
  {"Neon Bounce",     SONG_NEON, sizeof(SONG_NEON) / sizeof(SongNote), 95},
  {"Robot March",     SONG_ROBOT, sizeof(SONG_ROBOT) / sizeof(SongNote), 110},
  {"Bubble Pop",      SONG_BUBBLE, sizeof(SONG_BUBBLE) / sizeof(SongNote), 100},
  {"Amar Sonar Bangla", SONG_SONAR_BANGLA, sizeof(SONG_SONAR_BANGLA) / sizeof(SongNote), 145},
  {"Joy Bangla! Fanfare", SONG_JOY_BANGLA, sizeof(SONG_JOY_BANGLA) / sizeof(SongNote), 125}
};

void songStart(int id) {
  if (id < 0 || id >= N_SONGS) id = 0;
  soundStop();
  dismissBig();
  songId = id;
  songPos = 0;
  songActive = true;
  sceneUntil = 0;
  sceneStart = millis();
  poke();
  setScreen(SCR_BUDDY);
  setMood(M_DANCE, 0);
  showMsg(SONGS[id].name, 4000);
}

void songStop() {
  songActive = false;
  soundStop();
  setMood(M_HAPPY, 1500);
  showMsg("Song stopped", 1500);
}

void songFeed() {
  const SongDef& s = SONGS[songId];
  if (songPos >= s.n) {
    songActive = false;
    setMood(M_HAPPY, 3000);
    showMsg("Did you like it?", 3000);
    return;
  }
  uint8_t currentPos = songPos;
  SongNote n = s.notes[songPos++];

  // The national anthem gets a gentle legato transition between notes.
  // Other ringtone arrangements retain their original crisp attack.
  if (songId == 7 && n.f && songPos < s.n) {
    uint16_t nextF = s.notes[songPos].f;
    uint16_t duration = (uint16_t)n.u * s.unitMs;
    sndPushRaw(n.f, nextF ? nextF : n.f, duration, 0);
  } else {
    sndPushRaw(n.f, 0, (uint16_t)n.u * s.unitMs, 0);
  }

  // Emotion follows the musical phrases: affection, joy, pride and dance.
  if (songId == 7) {
    if (currentPos == 0) setMood(M_LOVE, 0);
    else if (currentPos == 6) setMood(M_HAPPY, 0);
    else if (currentPos == 12) setMood(M_DANCE, 0);
    else if (currentPos == 18) setMood(M_ILY, 0);
  }
}

void updateSound() {
#if USE_BUZZER
  unsigned long now = millis();
  if (remAlertActive && songActive) songStop();

  if (pendingMood >= 0) {                 // mood changed: play its sound unless an effect took over
    if (!sfxTouched && !songActive && screenMode == SCR_BUDDY) moodSfx(pendingMood);
    pendingMood = -1;
  }
  sfxTouched = false;

  if (notePlaying) {
    unsigned long el = now - noteStart;
    if (toneIsOn) {
      if (el >= noteGapAt) {
        toneOff();                                          // short gap between notes
      } else if ((curNote.f2 || curNote.vib) && now - lastToneUpd >= 10) {
        lastToneUpd = now;                                  // glide + vibrato
        float p = noteGapAt ? (float)el / (float)noteGapAt : 1.0f;
        if (p > 1.0f) p = 1.0f;
        float f = curNote.f2 ? (float)curNote.f + ((float)curNote.f2 - (float)curNote.f) * p : (float)curNote.f;
        if (curNote.vib) f *= 1.0f + 0.012f * curNote.vib * sinf(el * 0.044f);
        setToneF(f);
      }
    }
    if (el < curNote.ms) return;
    notePlaying = false;
  }

  if (songActive && sndCnt == 0) songFeed();
  if (sndCnt == 0) { heartOnNote = false; return; }

  curNote = sndQ[sndHead];
  sndHead = (sndHead + 1) % SND_Q;
  sndCnt--;
  noteStart = now;
  lastToneUpd = now;
  bool glide = curNote.f2 || curNote.vib;
  noteGapAt = curNote.ms > 40 ? (unsigned long)curNote.ms * (glide ? 97 : 90) / 100 : curNote.ms;
  if (curNote.f && soundOn) startTone(curNote.f);
  if (curNote.f) {
    mouthAmp = 1.0f;                                         // mouth opens with the note
    if (songActive) noteKick = 5;                            // face bounces with the beat
    if (heartOnNote) { spawnHeart(); noteKick = 3; }         // a heart pops on the note
    else if (nsKind != NS_NONE) noteKick = 3;                // her name bounces on every note
  }
  notePlaying = true;
#endif
}

void flushSound() {                         // only used at boot
  unsigned long t = millis();
  while ((sndCnt || notePlaying) && millis() - t < 3500) { updateSound(); delay(1); }
}

void bootBeep() {
  if (!soundOn) return;
  sTone(523, 90); sTone(659, 90); sTone(784, 90); sGlide(1047, 1175, 150, 1);
  sRest(40); sTone(1319, 60); sGlide(1568, 1760, 240, 2);
  flushSound();
}

// ======================= EEPROM =======================

void eeReadStr(int addr, char* buf, int maxLen) {
  for (int i = 0; i < maxLen; i++) buf[i] = EEPROM.read(addr + i);
  buf[maxLen - 1] = 0;
  if ((uint8_t)buf[0] == 0xFF) buf[0] = 0;
}

void eeWriteStr(int addr, const char* s, int maxLen) {
  int n = strlen(s);
  for (int i = 0; i < maxLen; i++) EEPROM.write(addr + i, (i < n && i < maxLen - 1) ? s[i] : 0);
}

int16_t eeRead16(int addr) { return (int16_t)(EEPROM.read(addr) | (EEPROM.read(addr + 1) << 8)); }
void eeWrite16(int addr, int16_t v) { EEPROM.write(addr, v & 0xFF); EEPROM.write(addr + 1, (v >> 8) & 0xFF); }

void saveMain() {
  EEPROM.write(0, EE_MAGIC);
  EEPROM.write(EE_PERSONA, persona);
  EEPROM.write(EE_CHARACTER, characterStyle);
  EEPROM.write(EE_FLAGS, (autoCycle ? 1 : 0) | (nightEnabled ? 2 : 0) | (soundOn ? 4 : 0));
  EEPROM.write(EE_FOCUS, focusMinutes);
  EEPROM.write(9, driveMax);
  EEPROM.write(EE_DEFAULT_ANIM, defaultAnimOn ? defaultAnimScene : 255);
  EEPROM.write(EE_PETS, pets & 0xFF);
  EEPROM.write(EE_PETS + 1, (pets >> 8) & 0xFF);
  EEPROM.write(EE_SESSIONS, focusSessions & 0xFF);
  EEPROM.write(EE_SESSIONS + 1, (focusSessions >> 8) & 0xFF);
  EEPROM.write(EE_FLAGS2, (use24h ? 1 : 0) | (briefingOn ? 2 : 0) | (healthOn ? 4 : 0) |
                          (tickOn ? 0 : 8) | (swingOn ? 0 : 16));
  EEPROM.commit();
}

void saveWifi() {
  eeWriteStr(EE_SSID, wifiSsid, 33);
  eeWriteStr(EE_PASS, wifiPass, 65);
  EEPROM.commit();
}

void saveLoc() {
  eeWriteStr(EE_LAT, wxLat, 12);
  eeWriteStr(EE_LON, wxLon, 12);
  eeWriteStr(EE_CITY, wxName, 12);
  EEPROM.commit();
}

void saveTg() {
  eeWriteStr(EE_TGTOKEN, tgToken, 48);
  eeWriteStr(EE_TGCHAT, tgChat, 16);
  EEPROM.commit();
}

void saveZones() {
  eeWriteStr(EE_ZONE0, zoneName[0], 11);
  eeWrite16(EE_ZONE0 + 11, zoneOff[0]);
  eeWriteStr(EE_ZONE1, zoneName[1], 11);
  eeWrite16(EE_ZONE1 + 11, zoneOff[1]);
  EEPROM.commit();
}

void saveGf() {
  eeWriteStr(EE_GF, gfName, 17);
  EEPROM.write(EE_GFBD, gfBdMon);     EEPROM.write(EE_GFBD + 1, gfBdDay);
  EEPROM.write(EE_GFAN, gfAnMon);     EEPROM.write(EE_GFAN + 1, gfAnDay);
  EEPROM.commit();
}

void saveReminders() {
  for (int i = 0; i < 8; i++) {
    int a = EE_REM + i * 25;
    EEPROM.write(a, rems[i].hour);
    EEPROM.write(a + 1, rems[i].min);
    EEPROM.write(a + 2, rems[i].days);
    EEPROM.write(a + 3, rems[i].flags);
    eeWriteStr(a + 4, rems[i].text, 21);
  }
  EEPROM.commit();
}

void initDefaults() {
  for (int i = 0; i < EE_SIZE; i++) EEPROM.write(i, 0);
  EEPROM.write(0, EE_MAGIC);
  EEPROM.write(EE_FLAGS, 6);
  EEPROM.write(EE_FOCUS, 25);
  EEPROM.write(EE_FLAGS2, 7);
  EEPROM.write(EE_DEFAULT_ANIM, 255);
  eeWriteStr(EE_LAT, "23.8103", 12);
  eeWriteStr(EE_LON, "90.4125", 12);
  eeWriteStr(EE_CITY, "DHAKA", 12);
  eeWriteStr(EE_ZONE0, "LONDON", 11);
  eeWrite16(EE_ZONE0 + 11, 0);
  eeWriteStr(EE_ZONE1, "NEW YORK", 11);
  eeWrite16(EE_ZONE1 + 11, -300);
  EEPROM.commit();
}

void loadAll() {
  EEPROM.begin(EE_SIZE);
  if (EEPROM.read(0) != EE_MAGIC) initDefaults();

  persona = EEPROM.read(EE_PERSONA) % P_COUNT;
  characterStyle = EEPROM.read(EE_CHARACTER); if (characterStyle > 3) characterStyle = 0;
  { int dm = EEPROM.read(9); if (dm >= 20 && dm <= 100) driveMax = dm; }
  uint8_t f = EEPROM.read(EE_FLAGS);
  autoCycle = f & 1; nightEnabled = f & 2; soundOn = f & 4;
  int fm = EEPROM.read(EE_FOCUS);
  if (fm >= 1 && fm <= 120) focusMinutes = fm;
  pets = EEPROM.read(EE_PETS) | (EEPROM.read(EE_PETS + 1) << 8);
  focusSessions = EEPROM.read(EE_SESSIONS) | (EEPROM.read(EE_SESSIONS + 1) << 8);
  uint8_t f2 = EEPROM.read(EE_FLAGS2);
  use24h = f2 & 1; briefingOn = f2 & 2; healthOn = f2 & 4;
  tickOn = !(f2 & 8);
  swingOn = !(f2 & 16);
  { uint8_t da = EEPROM.read(EE_DEFAULT_ANIM);
    defaultAnimOn = (da < 20);
    if (defaultAnimOn) defaultAnimScene = da;
  }

  eeReadStr(EE_SSID, wifiSsid, 33);
  eeReadStr(EE_PASS, wifiPass, 65);
  eeReadStr(EE_LAT, wxLat, 12);
  eeReadStr(EE_LON, wxLon, 12);
  eeReadStr(EE_CITY, wxName, 12);
  if (!wxLat[0]) strcpy(wxLat, "23.8103");
  if (!wxLon[0]) strcpy(wxLon, "90.4125");
  if (!wxName[0]) strcpy(wxName, "HOME");
  eeReadStr(EE_TGTOKEN, tgToken, 48);
  eeReadStr(EE_TGCHAT, tgChat, 16);
  eeReadStr(EE_ZONE0, zoneName[0], 11);
  zoneOff[0] = eeRead16(EE_ZONE0 + 11);
  eeReadStr(EE_ZONE1, zoneName[1], 11);
  zoneOff[1] = eeRead16(EE_ZONE1 + 11);

  eeReadStr(EE_GF, gfName, 17);
  gfBdMon = EEPROM.read(EE_GFBD);  gfBdDay = EEPROM.read(EE_GFBD + 1);
  gfAnMon = EEPROM.read(EE_GFAN);  gfAnDay = EEPROM.read(EE_GFAN + 1);
  if (gfBdMon < 1 || gfBdMon > 12 || gfBdDay < 1 || gfBdDay > 31) gfBdMon = gfBdDay = 0;
  if (gfAnMon < 1 || gfAnMon > 12 || gfAnDay < 1 || gfAnDay > 31) gfAnMon = gfAnDay = 0;

  for (int i = 0; i < 8; i++) {
    int a = EE_REM + i * 25;
    rems[i].hour = EEPROM.read(a);
    rems[i].min = EEPROM.read(a + 1);
    rems[i].days = EEPROM.read(a + 2);
    rems[i].flags = EEPROM.read(a + 3);
    eeReadStr(a + 4, rems[i].text, 21);
    if (rems[i].hour > 23 || rems[i].min > 59) rems[i].flags = 0;
    remFiredKey[i] = -1;
  }

  timerTotal = (unsigned long)focusMinutes * 60UL;
  timerDuration = timerTotal;
}

// ======================= MPU6050 =======================

int16_t mpuRead16() {
  int16_t hi = Wire.read();
  int16_t lo = Wire.read();
  return (int16_t)((hi << 8) | lo);
}

bool mpuInit() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75); // WHO_AM_I
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)1, (uint8_t)true) != 1) return false;
  uint8_t who = Wire.read();
  if (who != 0x68 && who != 0x69) return false;
  // Wake, use the gyro PLL clock, enable a modest low-pass filter and +/-2g range.
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x6B); Wire.write(0x01);
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x1A); Wire.write(0x04);
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(MPU_ADDR); Wire.write(0x1C); Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  delay(30);
  mpuReadFailures = 0; mpuDataValid = false;
  return true;
}

// Wait for the mounted sensor to settle, then average a flat-position sample.
// Keep the known factory/user offsets as fallback if the sample is invalid.
void calibrateMpuFlat() {
  if (!mpuOk) return;
  delay(1300);
  float sx = 0.0f, sy = 0.0f, sz = 0.0f;
  uint8_t good = 0;
  for (uint8_t i = 0; i < 45; ++i) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)6, (uint8_t)true) == 6) {
      float x = mpuRead16() / 16384.0f;
      float y = mpuRead16() / 16384.0f;
      float z = mpuRead16() / 16384.0f;
      if (isfinite(x) && isfinite(y) && isfinite(z) && fabsf(z) > 0.45f) {
        sx += x; sy += y; sz += z; ++good;
      }
    }
    delay(8);
    yield();
  }
  if (good >= 30) {
    mpuZeroX = sx / good;
    mpuZeroY = sy / good;
    float avgZ = sz / good;
    mpuZScale = 1.0f / max(0.45f, fabsf(avgZ));
  }
  ax = mpuZeroX; ay = mpuZeroY; az = (mpuZScale > 0.0f ? -1.0f / mpuZScale : -1.0f);
  tiltX = tiltY = 0.0f;
  prevMag = 1.0f; jitter = shakeEnergy = 0.0f;
  mpuDataValid = good >= 30;
}

void onShake();
void onFreefall();

// ---- feelings: lifted / put down / bumped / dropped
void onLifted() {
  motionState = MS_HELD;
  heldComfort = false;
  heldSince = millis();
  nextScaredSfx = heldSince + 900;
  bumpAt = 0;
  poke();
  driveStop();
  dismissBig();
  setMood(M_SCARED, 0);
  showMsg("Eek! I'm flying!", 3000);
  if (screenMode != SCR_FOCUS) setScreen(SCR_BUDDY);
  chirpScared();
}

void onPutDown() {
  motionState = MS_REST;
  heldComfort = false;
  poke();
  setMood(M_LOVE, 3500);
  showMsg("Phew... safe now", 3500);
  spawnHeart(); spawnHeart();
  sfxRelax();
}

void onBump() {
  shiverUntil = millis() + 900;
  poke();
  setMood(M_SURPRISED, 1500);
  showMsg("Whoa! Who moved me?", 2500);
  sfxBump();
}

void onImpact() {
  poke();
  driveStop();
  setMood(M_SAD, 4000);
  showMsg("Ouch! That hurt...", 3500);
  sfxOuch();
}

void updateMotion() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)8, (uint8_t)true) != 8) {
    if (++mpuReadFailures >= MPU_READ_FAIL_LIMIT) { mpuOk = false; mpuDataValid = false; }
    return; // keep last stable values; never inject zeroes into the motion filter
  }
  mpuReadFailures = 0;
  int16_t rax = mpuRead16(), ray = mpuRead16(), raz = mpuRead16(), rt = mpuRead16();
  ax = rax / 16384.0f; ay = ray / 16384.0f; az = raz / 16384.0f;
  mpuTemp = rt / 340.0f + 36.53f;
  mpuDataValid = true;

  // FIXED physical mapping (do not swap): screen X = sensor Y; screen Y = -sensor X.
  // Flat offsets are converted from the user's m/s^2 calibration to g.
  // Divide by |Z| so the gravity vector remains useful at moderate tilt angles.
  // Fixed user mounting: chip faces DOWN, pins face REAR.
  // Screen X = Sensor Y; Screen Y = -Sensor X. Startup flat calibration
  // updates only offsets; it never changes this physical axis mapping.
  float screenX = ((ay - mpuZeroY) * mpuZScale) * TILT_SIGN_X;
  float screenY = (-(ax - mpuZeroX) * mpuZScale) * TILT_SIGN_Y;
  screenX = constrain(screenX, -1.0f, 1.0f);
  screenY = constrain(screenY, -1.0f, 1.0f);
  tiltX += (screenX - tiltX) * 0.22f;
  tiltY += (screenY - tiltY) * 0.22f;
  unsigned long now = millis();

  // Tilt is still sampled on every screen, but Buddy reactions are isolated below.
  if (screenMode == SCR_BUDDY_SELECT) {
    int8_t dir = (tiltX > 0.22f) ? 1 : ((tiltX < -0.22f) ? -1 : 0);
    if (dir && dir != lastTiltNav && now - tiltNavAt > 250) {
      buddyPreview = (buddyPreview + P_COUNT + dir) % P_COUNT;
      lastTiltNav = dir; tiltNavAt = now;
    } else if (!dir) lastTiltNav = 0;
  } else if (screenMode == SCR_FOCUS && !timerRunning && now - tiltNavAt > 450) {
    if (tiltX > 0.28f) { timerDuration = min((unsigned long)599 * 60UL, timerDuration + 60UL); timerTotal = timerDuration; tiltNavAt = now; }
    else if (tiltX < -0.28f) { timerDuration = max(60UL, timerDuration - 60UL); timerTotal = timerDuration; tiltNavAt = now; }
    else if (tiltY < -0.28f) { timerDuration = min((unsigned long)599 * 60UL, timerDuration + 300UL); timerTotal = timerDuration; tiltNavAt = now; }
    else if (tiltY > 0.28f) { timerDuration = max(60UL, timerDuration - 300UL); timerTotal = timerDuration; tiltNavAt = now; }
  } else if (screenMode == SCR_REMIND && fabsf(tiltX) > 0.28f && now - tiltNavAt > 450) {
    remPage = (remPage + (tiltX > 0 ? 1 : 7)) % 8; tiltNavAt = now;
  }
  if (screenMode != SCR_BUDDY) return;
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  float dm = fabsf(mag - prevMag);
  prevMag = mag;
  jitter = jitter * 0.9f + dm * 0.1f;          // how much the buddy is moving right now

  if (curL != 0 || curR != 0) lastDriveMove = now;
  bool motorsRecent = (now - lastDriveMove < 1500);   // motor vibration must not look like lifting

  // ---- shake
  shakeEnergy = shakeEnergy * 0.93f + fabsf(mag - 1.0f);
  float shakeThr = (curL != 0 || curR != 0) ? SHAKE_THRESHOLD_DRIVING : SHAKE_THRESHOLD;
  if (shakeEnergy > shakeThr && now - lastShakeEvent > 3000) {
    lastShakeEvent = now;
    shakeEnergy = 0;
    onShake();
  }

  // ---- free fall, then the hit on the floor
  if (mag < 0.35f) {
    if (freefallCount < 255) freefallCount++;
    if (freefallCount >= 4 && now - lastFreefallEvent > 4000) {
      lastFreefallEvent = now;
      onFreefall();
    }
  } else {
    freefallCount = 0;
  }
  if (lastFreefallEvent && now - lastFreefallEvent < 1500 && mag > 1.8f && now - lastImpact > 2000) {
    lastImpact = now;
    onImpact();
  }

  // ---- lifted / put down / bumped
  if (now > 3000 && !motorsRecent) {
    if (jitter > LIFT_JITTER) { if (!busySince) busySince = now; calmSince = 0; }
    else if (jitter < REST_JITTER) { if (!calmSince) calmSince = now; busySince = 0; }

    if (motionState == MS_REST) {
      if (busySince && now - busySince > LIFT_TIME_MS && !faceDown && now - lastShakeEvent > 1500) {
        onLifted();
      } else {
        if (fabsf(mag - 1.0f) > BUMP_G && bumpAt == 0 && now - lastBump > 3000) bumpAt = now + 600;
        if (bumpAt && now >= bumpAt) {         // still on the table after the knock -> it was a bump
          bumpAt = 0;
          lastBump = now;
          onBump();
        }
        // lying on its side for a while -> complains once
        bool sideways = fabsf(tiltX) > 0.6f || fabsf(tiltY) > 0.6f;
        if (sideways && !faceDown) {
          if (!tiltedSince) tiltedSince = now;
          else if (!tiltedNoted && now - tiltedSince > 2000) {
            tiltedNoted = true;
            setMood(M_DIZZY, 3500);
            showMsg("I'm sideways!", 3000);
          }
        } else {
          tiltedSince = 0;
          tiltedNoted = false;
        }
      }
    } else {                                   // MS_HELD
      liftedUntil = now + 600;                 // keeps the motors off
      poke();
      bool flat = fabsf(ax) < 0.3f && fabsf(ay) < 0.3f && fabsf(az) > 0.8f;
      if (calmSince && now - calmSince > (flat ? 900UL : 3500UL)) {
        onPutDown();
      } else if (!heldComfort && now - heldSince > 9000) {     // carried for long: gets used to it
        heldComfort = true;
        setMood(M_COOL, 0);
        showMsg("Okay... kinda fun!", 3500);
      } else if (!heldComfort && now >= nextScaredSfx) {
        static const char* const SC[] = {"Don't drop me!", "Too high!!", "I'm scared...", "Put me down!", "Hold tight!"};
        nextScaredSfx = now + 1800 + random(0, 900);
        sfxNervous();
        showMsg(SC[random(0, 5)], 2500);
      }
    }
  }

  // ---- face down
  float fz = FACE_DOWN_IS_NEGATIVE_Z ? -az : az;
  if (fz > 0.8f) {
    if (faceDownSince == 0) faceDownSince = now;
    if (!faceDown && now - faceDownSince > 1500) {
      faceDown = true;
      showMsg("Lights out...", 2500);
    }
  } else {
    faceDownSince = 0;
    if (faceDown) {
      faceDown = false;
      poke();
      setMood(M_SURPRISED, 2000);
      showMsg("I'm back!", 2000);
    }
  }
}

// ======================= EVENTS =======================

uint8_t idleStage() {
  if (timerRunning || nightNow || remAlertActive || driveMode != DM_STOP) return 0;
  unsigned long d = millis() - lastInteraction;
  if (d > 300000UL) return 2;
  if (d > 120000UL) return 1;
  return 0;
}

void interact() {
  bool wasAsleep = (mood == M_SLEEPY && moodUntil == 0);
  poke();
  if (wasAsleep && screenMode == SCR_BUDDY) {
    setMood(M_SURPRISED, 1500);
    showMsg(PERSONA.wakeMsg, 2500);
  }
}

void spawnHeart() {
  for (int i = 0; i < 10; i++) {
    if (!hearts[i].on) {
      hearts[i].on = true;
      hearts[i].x = random(24, 98);
      hearts[i].y = 46 + FACE_Y_SHIFT;
      return;
    }
  }
}

void onPet() {
  unsigned long now = millis();
  pets++;
  if (pets % 10 == 0) saveMain();
  if (now - lastPetTime > 5000) petBurst = 0;
  petBurst++;
  lastPetTime = now;

  if (persona == P_SASS && petBurst >= 5) {
    setMood(M_ANGRY, 4000);
    showMsg("STOP POKING ME!", 3000);
    chirpAngry();
    return;
  }
  if (persona == P_LAZY && petBurst >= 4) {
    setMood(M_SLEEPY, 5000);
    showMsg("zzz... so cozy", 3500);
    spawnHeart(); spawnHeart();
    return;
  }
  if (persona == P_NERD && petBurst >= 6) {
    setMood(M_DIZZY, 3000);
    showMsg("Stack overflow!", 3000);
    chirpDizzy();
    return;
  }
  if (petBurst >= 8) {                              // too many pats -> shy
    setMood(M_SHY, 4000);
    showMsg(moodMsg(M_SHY), 3000);
    spawnHeart(); spawnHeart();
    return;
  }
  setMood(M_LOVE, 3500);
  showMsg((random(0, 3) == 0) ? PERSONA.petMsg : PET_MSGS[random(0, 6)], 2500);
  spawnHeart(); spawnHeart(); spawnHeart();
  chirpHappy();
}

void iLoveYou() {
  if (songActive) { songActive = false; soundStop(); }
  poke();
  dismissBig();
  setScreen(SCR_BUDDY);
  setMood(M_ILY, 7000);
  showMsg(moodMsg(M_ILY), 6000);
  for (int i = 0; i < 4; i++) spawnHeart();
  sfxILY();
}

void tellJoke() {
  if (songActive) { songActive = false; soundStop(); }
  poke();
  setMood(M_WINK, 6000);
  showBig(JOKES[random(0, N_JOKES)], 0);
  sfxLaugh();
}

void doQuirk() {
  int r = random(0, 3);
  unsigned long now = millis();
  if (r == 0) {                                     // hiccup
    showMsg("Hic!", 1200);
    shiverUntil = now + 500;
    sfxHiccup();
  } else if (r == 1) {                              // sneeze
    showMsg("Ah.. ah.. CHOO!", 2500);
    setMood(M_SURPRISED, 1800);
    shiverUntil = now + 1200;
    sfxSneeze();
  } else {                                          // yawn
    setMood(M_SLEEPY, 3500);
    showMsg("*yaaawn*", 3000);
  }
}

// ======================= HER NAME + LOVE SHOWS (v4.3) =======================
// Her name (typed in the app) fills the OLED letter by letter - one note per letter -
// then a melody plays and the name bounces / hearts pop on EVERY note.

struct NsDef { const char* top; const char* bot; uint8_t mood; uint16_t ms; };
const NsDef NS_DEFS[NS_COUNT] = {
  {"", "", M_HAPPY, 0},
  {"I LOVE YOU",         "forever & ever",      M_ILY,   10000},
  {"HAPPY BIRTHDAY",     "make a wish!",        M_DANCE, 13500},
  {"I MISS YOU",         "come back soon",      M_SAD,    9000},
  {"MWAH! KISS",         "1000 kisses for you", M_LOVE,   7500},
  {"I AM SORRY",         "forgive me pls",      M_CRY,    8500},
  {"GOOD NIGHT",         "sweet dreams",        M_SLEEPY, 9500},
  {"GOOD MORNING",       "have a lovely day",   M_HAPPY,  7500},
  {"BIG HUG",            "squeeeeze",           M_SHY,    7500},
  {"HAPPY ANNIVERSARY",  "you + me forever",    M_ILY,   10000}
};

#define N_GF_IDLE 8
const char* const GF_IDLE[N_GF_IDLE] = {
  "%s, I love you!", "Hi cutie %s!", "I miss you %s", "%s = my fav human",
  "%s, drink water!", "Smile %s :)", "Hug for %s!", "%s, you're cute!"
};
#define N_GF_BIG 8
const char* const GF_BIG[N_GF_BIG] = {
  "%s, you are cuter than my RGB LEDs!",
  "%s, my love for you has zero bugs!",
  "Without you %s, I lose connection :(",
  "%s, you are my favorite notification!",
  "Hey %s! I charge up when you smile",
  "%s + me = best commit ever!",
  "Beep boop! %s is the best girl ever!",
  "I would never skip a hug from %s!"
};

void setGfName(const String& n) {
  char tmp[17];
  cleanCopy(n, tmp, sizeof(tmp));
  String t = String(tmp);
  t.trim();
  strncpy(gfName, t.c_str(), 16);
  gfName[16] = 0;
}

void parseMD(const String& s, uint8_t& m, uint8_t& d) {
  int mm = 0, dd = 0;
  if (sscanf(s.c_str(), "%d-%d", &mm, &dd) == 2 && mm >= 1 && mm <= 12 && dd >= 1 && dd <= 31) { m = mm; d = dd; }
  else { m = 0; d = 0; }
}

uint8_t nsKindFromName(String v) {
  v.toLowerCase();
  if (v == "love" || v == "ily") return NS_LOVE;
  if (v == "bday" || v == "birthday") return NS_BDAY;
  if (v == "miss") return NS_MISS;
  if (v == "kiss") return NS_KISS;
  if (v == "sorry") return NS_SORRY;
  if (v == "night" || v == "goodnight") return NS_NIGHT;
  if (v == "morning" || v == "goodmorning") return NS_MORNING;
  if (v == "hug") return NS_HUG;
  if (v == "anniv" || v == "anniversary") return NS_ANNIV;
  return NS_NONE;
}

void sfxSweet() {
  if (!sfxBegin()) return;
  heartOnNote = true;
  sGlide(1047, 1319, 100, 0); sGlide(1319, 1568, 100, 0); sGlide(1568, 2093, 260, 2);
  sRest(80); sTone(2093, 60); sTone(2637, 100);
}

void nsPlayMelody(uint8_t k) {
  switch (k) {
    case NS_LOVE: case NS_ANNIV:
      pushILY(); break;
    case NS_MISS:
      sGlide(784, 659, 320, 2); sGlide(659, 523, 320, 3); sRest(120);
      sGlide(523, 392, 700, 3); sRest(260); sGlide(659, 880, 500, 2); break;
    case NS_KISS:
      heartOnNote = true;
      sGlide(2200, 900, 70, 0); sRest(140); sGlide(2400, 1000, 70, 0); sRest(140);
      sGlide(1800, 2900, 260, 2); sRest(80); sTone(3100, 80); break;
    case NS_SORRY:                                   // sad trombone
      sGlide(392, 370, 380, 1); sGlide(370, 349, 380, 1); sGlide(349, 330, 380, 1); sGlide(330, 220, 900, 3); break;
    case NS_NIGHT:                                   // lullaby
      heartOnNote = true;
      sTone(N_C4, 420); sTone(N_C4, 420); sTone(N_G4, 420); sTone(N_G4, 420);
      sTone(N_A4, 420); sTone(N_A4, 420); sTone(N_G4, 900); break;
    case NS_MORNING:
      heartOnNote = true;
      sTone(784, 110); sTone(988, 110); sTone(1175, 110); sGlide(1568, 2093, 320, 1);
      sRest(60); sTone(1568, 100); sGlide(2093, 2637, 420, 2); break;
    case NS_HUG:
      heartOnNote = true;
      sGlide(600, 900, 260, 2); sGlide(900, 700, 260, 2); sGlide(700, 1200, 420, 3); break;
    default: break;
  }
}

void nsEnd(bool quiet) {
  if (nsKind == NS_NONE) return;
  nsKind = NS_NONE;
  heartOnNote = false;
  if (!quiet) {
    char b[41];
    snprintf(b, sizeof(b), "%s <3", gfName);
    showMsg(b, 4000);
  }
}

void nsBegin(uint8_t k) {
  if (k <= NS_NONE || k >= NS_COUNT) return;
  if (!gfName[0]) {                                  // no name saved yet
    if (k == NS_LOVE) iLoveYou();
    else if (k == NS_BDAY) songStart(0);
    else showMsg("Set her name in the app", 3500);
    return;
  }
  poke();
  dismissBig();
  songActive = false;
  soundStop();
  setScreen(SCR_BUDDY);
  const NsDef& d = NS_DEFS[k];
  quietMood = true;
  setMood(d.mood, (unsigned long)d.ms + 3000UL);
  quietMood = false;
  if (k == NS_BDAY) songStart(0);                    // Happy Birthday: the name bounces on every note
  nsKind = k;
  nsStart = millis();
  nsUntil = nsStart + d.ms;
  nsMelody = (k == NS_BDAY);
  nsLastLetters = 0;
  for (int i = 0; i < 4; i++) spawnHeart();
}

void updateNameShow() {
  if (nsKind == NS_NONE) return;
  unsigned long now = millis();
  if ((long)(now - nsUntil) >= 0) { nsEnd(false); return; }
  int len = strlen(gfName);
  unsigned long typeMs = (nsKind == NS_BDAY || nsKind == NS_ANNIV) ? 0 : (unsigned long)len * 130UL + 250UL;
  unsigned long el = now - nsStart;
  if (el < typeMs) {                                 // typewriter: one rising note per letter
    int shown = (int)(el / 130UL);
    if (shown > len) shown = len;
    if (shown > nsLastLetters) {
      nsLastLetters = shown;
      static const uint16_t sc[8] = {523, 587, 659, 784, 880, 1047, 1175, 1319};
      sTone(sc[(shown - 1) % 8], 60);
      noteKick = 4;
      spawnHeart();
    }
  } else if (!nsMelody) {
    nsMelody = true;
    nsPlayMelody(nsKind);
  }
}

void gfLine() {                                      // funny / loving sentence with her name, BIG
  if (!gfName[0]) { tellJoke(); return; }
  if (songActive) { songActive = false; soundStop(); }
  poke();
  char b[81];
  snprintf(b, sizeof(b), GF_BIG[random(0, N_GF_BIG)], gfName);
  static const uint8_t mp[] = {M_LOVE, M_WINK, M_SHY, M_SILLY, M_ILY};
  setMood(mp[random(0, 5)], 8000);
  showBig(b, 0);
  sfxSweet();
}

void gfIdleMsg() {                                   // small bubble with her name now and then
  char b[41];
  snprintf(b, sizeof(b), GF_IDLE[random(0, N_GF_IDLE)], gfName);
  static const uint8_t mp[] = {M_LOVE, M_WINK, M_SHY, M_HAPPY};
  setMood(mp[random(0, 4)], 4500);
  showMsg(b, 4500);
}

void gfShowByKey(String k) {
  k.toLowerCase();
  poke();
  if (k == "line") { gfLine(); return; }
  uint8_t id = nsKindFromName(k);
  if (id) nsBegin(id);
}

// Auto mood swing: now and then Buddy changes mood by himself, says something funny and makes the sound
void updateSwing() {
  if (!swingOn) return;
  unsigned long now = millis();
  if ((long)(now - nextSwing) < 0) return;
  nextSwing = now + random(25000, 60000);
  if (screenMode != SCR_BUDDY || songActive || nsKind != NS_NONE || bigActive() || msgActive() || motionState == MS_HELD ||
      timerRunning || nightNow || remAlertActive || driveMode != DM_STOP || faceDown || idleStage() == 2) return;
  if (random(0, 100) < 22) { doQuirk(); return; }
  static const uint8_t pool[] = {M_HAPPY, M_SAD, M_LOVE, M_ANGRY, M_COOL, M_DANCE, M_SURPRISED, M_BORED,
                                 M_SILLY, M_WINK, M_CRY, M_SHY, M_SLEEPY, M_ILY};
  uint8_t pick = pool[random(0, (long)sizeof(pool))];
  if (pick == mood) pick = M_HAPPY;
  setMood(pick, random(6000, 11000));
  showMsg(moodMsg(pick), 4500);
}


// Sleep dreams: while the idle sleep screen remains active, Buddy occasionally
// wakes only for a short OLED message / buzzer tune, then naturally falls asleep again.
// This deliberately does not call poke() or change screens, so it won't reset the idle timer.
void updateDreamMode() {
  unsigned long now = millis();

  // Only run dreams during ordinary idle sleep. Respect night quiet-hours and all active tasks.
  if (screenMode != SCR_BUDDY || idleStage() != 2 || nightNow || faceDown ||
      timerRunning || remAlertActive || driveMode != DM_STOP || motionState == MS_HELD ||
      nsKind != NS_NONE || bigActive() || msgActive() || songActive) {
    if (idleStage() != 2 || nightNow) nextDream = 0;
    return;
  }

  if (nextDream == 0) {
    nextDream = now + random(75000UL, 150001UL); // first dream after 75-150 seconds asleep
    return;
  }
  if ((long)(now - nextDream) < 0) return;

  nextDream = now + random(90000UL, 180001UL); // then every 1.5-3 minutes
  uint8_t event = random(0, 100);

  if (event < 38 && soundOn) {
    // A short song with face-bounce animation. Keep the sleep screen and idle timer.
    soundStop();
    songId = random(0, N_SONGS);
    songPos = 0;
    songActive = true;
    mood = M_DANCE;
    moodUntil = 0;
    showMsg("Sleep dance!", 3500);
  } else {
    static const uint8_t dreamMoods[] = {M_HAPPY, M_LOVE, M_SILLY, M_SURPRISED, M_COOL, M_WINK, M_DANCE};
    uint8_t pick = dreamMoods[random(0, (long)(sizeof(dreamMoods) / sizeof(dreamMoods[0])))];
    setMood(pick, random(6500, 9500));
    static const char* const dreamLines[] = {
      "Hehe... dreaming!", "I can fly! Beep!", "Tiny robot party!",
      "Just one more dance...", "Did you see that dream?", "Zzz... boop boop!"
    };
    showMsg(dreamLines[random(0, (long)(sizeof(dreamLines) / sizeof(dreamLines[0])))], 5000);
  }
}

void onShake() {
  shakes++;
  poke();
  driveStop();
  liftedUntil = millis() + 2500;
  setMood(M_DIZZY, 5000);
  showMsg(PERSONA.shakeMsg, 3500);
  if (screenMode != SCR_FOCUS) setScreen(SCR_BUDDY);
  chirpDizzy();
}

void onFreefall() {
  poke();
  driveStop();
  liftedUntil = millis() + 3000;
  setMood(M_SURPRISED, 2500);
  showMsg("AAAAAH!!", 2500);
  if (screenMode != SCR_FOCUS) setScreen(SCR_BUDDY);
  chirpScream();
}

void setPersona(uint8_t p) {
  persona = p % P_COUNT;
  poke();
  showMsg(PERSONA.greet, 3500);
  setMood(M_SURPRISED, 1200);
  saveMain();
  chirpHappy();
}

// text you send (dashboard / Telegram): shown BIG on the whole screen
void sayText(const String& t, int moodIdx) {
  char tmp[81];
  cleanCopy(t, tmp, sizeof(tmp));
  poke();
  String low = String(tmp);
  low.toLowerCase();
  if (low.indexOf("love you") >= 0 || low.indexOf("love u") >= 0 || low == "ily") {
    if (gfName[0]) nsBegin(NS_LOVE); else iLoveYou();
    return;
  }
  if (moodIdx >= 0) setMood(moodIdx, 9000);
  showBig(tmp, 0);
  chirpHappy();
}

// ======================= TIMER / STOPWATCH =======================

unsigned long timerRemainingMs() {
  if (timerRunning) return (timerEnd > millis()) ? (timerEnd - millis()) : 0;
  return timerDuration * 1000UL;
}

void startTimer(int m) {
  focusMinutes = constrain(m, 1, 120);
  timerTotal = (unsigned long)focusMinutes * 60UL;
  timerDuration = timerTotal;
  timerEnd = millis() + timerDuration * 1000UL;
  timerRunning = true;
  timerFinished = false;
  setScreen(SCR_FOCUS);
  showMsg("Focus started!", 2000);
  saveMain();
}

void pauseTimer() {
  if (timerRunning) {
    timerDuration = timerRemainingMs() / 1000UL;
    timerRunning = false;
    showMsg("Paused", 1500);
  }
}

void resumeTimer() {
  if (!timerRunning && !timerFinished && timerDuration > 0) {
    timerEnd = millis() + timerDuration * 1000UL;
    timerRunning = true;
    showMsg("Back to focus!", 1500);
  }
}

void resetTimer() {
  timerRunning = false;
  timerFinished = false;
  timerTotal = (unsigned long)focusMinutes * 60UL;
  timerDuration = timerTotal;
}

void toggleTimer() {
  if (timerRunning) pauseTimer();
  else if (!timerFinished && timerDuration > 0 && timerDuration < timerTotal) resumeTimer();
  else startTimer(focusMinutes);
}

void updateTimer() {
  static long lastSec = -1;
  unsigned long now = millis();

  if (timerRunning) {
    long secs = ((long)(timerEnd - now) + 999) / 1000;
    if (secs < 0) secs = 0;
    if (secs != lastSec) {
      lastSec = secs;
      bool queueIdle = (sndCnt == 0 && !notePlaying);       // never stack ticks behind other sounds
      if (tickOn && soundOn && !songActive && !remAlertActive && secs > 0 && queueIdle) {
        if (secs <= 3) {
          sTone(2600, 140);                                 // 3-2-1 beeps (any screen)
        } else if (screenMode == SCR_FOCUS) {               // tick-tock ONLY on the Focus screen
          if (secs <= 10)    sTone(1900, 50);               // last 10 s: faster beeps
          else if (secs & 1) sTone(1250, 16);               // tick
          else               sTone(820, 20);                // tock
        }
      }
    }
  } else {
    lastSec = -1;
  }

  if (timerRunning && (long)(now - timerEnd) >= 0) {
    if (songActive) { songActive = false; soundStop(); }
    timerRunning = false;
    timerFinished = true;
    timerDuration = 0;
    focusSessions++;
    saveMain();
    setScreen(SCR_FOCUS);
    setMood(M_DANCE, 10000);
    showMsg("Focus done! Break!", 8000);
    tgNotify("Focus session done! Take a break.");
    sfxFanfare();
  }
}

unsigned long swElapsed() { return swAccum + (swRunning ? millis() - swStart : 0); }
void toggleStopwatch() {
  if (swRunning) { swAccum += millis() - swStart; swRunning = false; }
  else { swStart = millis(); swRunning = true; }
}
void resetStopwatch() { swRunning = false; swAccum = 0; }

// ======================= REMINDERS =======================

int addReminder(int h, int m, uint8_t days, const char* text, bool once) {
  if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
  for (int i = 0; i < 8; i++) {
    if (!(rems[i].flags & 0x80)) {
      rems[i].hour = h;
      rems[i].min = m;
      rems[i].days = days ? days : 0x7F;
      rems[i].flags = 0x80 | 0x01 | (once ? 0x02 : 0);
      strncpy(rems[i].text, text, 20);
      rems[i].text[20] = 0;
      remFiredKey[i] = -1;
      saveReminders();
      return i;
    }
  }
  return -1;
}

void fireReminder(const char* text) {
  strncpy(remText, text, 20);
  remText[20] = 0;
  remAlertActive = true;
  remAlertEnd = millis() + 90000UL;
  nextRemBeep = millis();
  dismissBig();
  setMood(M_SURPRISED, 90000UL);
  poke();
  tgNotify(String("Reminder: ") + remText);
}

void dismissReminder() {
  remAlertActive = false;
  setMood(M_HAPPY, 2500);
  showMsg("Done!", 1500);
  chirpHappy();
}

void snoozeReminder() {
  remAlertActive = false;
  strncpy(snoozeText, remText, 20);
  snoozeText[20] = 0;
  snoozeActive = true;
  snoozeUntil = millis() + 300000UL;
  setMood(M_SLEEPY, 2500);
  showMsg("Snoozed 5 min", 2500);
}

void updateReminderAlert() {
  unsigned long now = millis();
  if (snoozeActive && (long)(now - snoozeUntil) >= 0) {
    snoozeActive = false;
    fireReminder(snoozeText);
  }
  if (remAlertActive) {
    if ((long)(now - remAlertEnd) >= 0) {
      remAlertActive = false;
      moodUntil = 0;
    } else if ((long)(now - nextRemBeep) >= 0) {
      nextRemBeep = now + 2500;
      sfxTouched = true;
      sGlide(1800, 2600, 110, 0); sRest(60); sGlide(1800, 2600, 110, 0);
    }
  }
}

int nextInMinutes(int i, int wday, int hour, int minute) {
  uint8_t d = rems[i].days ? rems[i].days : 0x7F;
  int base = rems[i].hour * 60 + rems[i].min - (hour * 60 + minute);
  for (int k = 0; k <= 7; k++) {
    int day = (wday + k) % 7;
    if (d & (1 << day)) {
      int t = k * 1440 + base;
      if (t >= 0) return t;
    }
  }
  return 99999;
}

void checkReminders(struct tm &ti) {
  int key = ti.tm_yday * 1440 + ti.tm_hour * 60 + ti.tm_min;
  for (int i = 0; i < 8; i++) {
    if ((rems[i].flags & 0x81) != 0x81) continue;
    uint8_t d = rems[i].days ? rems[i].days : 0x7F;
    if (rems[i].hour == ti.tm_hour && rems[i].min == ti.tm_min &&
        (d & (1 << ti.tm_wday)) && remFiredKey[i] != key) {
      remFiredKey[i] = key;
      char t[21];
      strcpy(t, rems[i].text);
      if (rems[i].flags & 0x02) {   // once -> delete
        rems[i].flags = 0;
        saveReminders();
      }
      fireReminder(t);
    }
  }
}

// ======================= DRIVE =======================

const char* driveModeName() {
  if (!driveEnabled) return "LOCKED";
  switch (driveMode) {
    case DM_MANUAL: return "MANUAL";
    case DM_FOLLOW: return "FOLLOW";
    case DM_WANDER: return "ROAM";
    default:        return "STOP";
  }
}

const char* driveModeNameLow() {
  if (!driveEnabled) return "locked";
  switch (driveMode) {
    case DM_MANUAL: return "manual";
    case DM_FOLLOW: return "follow";
    case DM_WANDER: return "roam";
    default:        return "stop";
  }
}

void servoPulse(uint8_t pin, int us) {
  if (us <= 0) { stopWaveform(pin); digitalWrite(pin, LOW); }      // no pulses = servo off
  else startWaveform(pin, us, 20000 - us, 0);                     // 50 Hz servo frame
}

int speedToUs(int sp, bool inv) {
  if (sp == 0) return 0;
  int mag = abs(sp);
  if (mag > 100) mag = 100;
  int d = SERVO_DEADBAND_US + ((SERVO_RANGE_US - SERVO_DEADBAND_US) * mag) / 100;
  int sgn = (sp > 0) ? 1 : -1;
  if (inv) sgn = -sgn;
  return SERVO_STOP_US + sgn * d;
}

void motorsOut(int l, int r) {
  int ul = speedToUs(l, SERVO_L_INVERT);
  int ur = speedToUs(r, SERVO_R_INVERT);
  if (ul != lastUsL) { servoPulse(SERVO_L_PIN, ul); lastUsL = ul; }
  if (ur != lastUsR) { servoPulse(SERVO_R_PIN, ur); lastUsR = ur; }
}

void driveStop() {
  danceActive = false;
  driveMode = DM_STOP;
  manualX = manualY = 0;
  curL = curR = 0;
  motorsOut(0, 0);
}

bool setDriveMode(uint8_t m) {
  if (m != DM_STOP && !driveEnabled) {
    showMsg("Drive is locked", 2500);
    setMood(M_SAD, 2000);
    return false;
  }
  if (m != DM_STOP && (faceDown || lowBatt)) {
    showMsg(lowBatt ? "Battery low!" : "Put me down!", 2500);
    return false;
  }
  if ((m == DM_FOLLOW || m == DM_WANDER) && !tofOk) {
    showMsg("No distance sensor", 3000);
    return false;
  }
  if (m == DM_STOP) {
    driveStop();
    showNotice("Stopped", 1500);
    return true;
  }
  driveMode = m;
  lastSeen = millis();
  wanderState = 0;
  wanderUntil = 0;
  if (m == DM_FOLLOW) { showMsg("Following you!", 3000); setMood(M_HAPPY, 4000); chirpHappy(); }
  else if (m == DM_WANDER) { showMsg("Let's explore!", 3000); setMood(M_COOL, 4000); chirpHappy(); }
  return true;
}

void setDriveEnabled(bool e) {
  driveEnabled = e;
  if (!e) driveStop();
  showMsg(e ? "Drive UNLOCKED" : "Drive locked", 2500);
  setMood(e ? M_COOL : M_SLEEPY, 2500);
  beep(e ? 1800 : 600, 60);
}

void cycleDriveMode() {
  if (!driveEnabled) { showNotice("Hold touch to unlock", 3000); return; }
  uint8_t n = (driveMode == DM_STOP || driveMode == DM_MANUAL) ? DM_FOLLOW
            : (driveMode == DM_FOLLOW ? DM_WANDER : DM_STOP);
  setDriveMode(n);
}

void updateTof() {
  if (!tofOk) return;
  unsigned long now = millis();
  if (now - lastTofPoll < 12) return;
  lastTofPoll = now;
  if (tof.readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07) {
    uint16_t r = tof.readRangeContinuousMillimeters();
    tofMM = (tof.timeoutOccurred() || r >= 8000) ? 2000 : (int)r;
    tofStamp = now;
  }
}

void updateBattery() {
#if USE_BATT_ADC
  static unsigned long last = 0;
  unsigned long now = millis();
  if (now - last < 500) return;
  last = now;
  float v = analogRead(A0) / 1023.0f * BATT_ADC_SCALE;
  battV = (battV < 1.0f) ? v : battV * 0.85f + v * 0.15f;
  if (battV > 1.0f && battV < 3.30f) lowBatt = true;
  else if (battV > 3.45f) lowBatt = false;
#endif
}

// hold ~FOLLOW_DIST_MM from whatever is in front; search by spinning if it disappears
void followLogic(int &l, int &r) {
  unsigned long now = millis();
  if (tofMM < 700) {
    lastSeen = now;
    int err = tofMM - FOLLOW_DIST_MM;
    int sp = 0;
    if (err > 40) sp = constrain(err / 4, 25, 80);
    else if (err < -40) sp = -constrain((-err) / 3, 25, 60);
    l = r = sp;
  } else if (now - lastSeen < 800) {
    l = r = 0;
  } else {
    int dir = ((now / 1800) % 2) ? 1 : -1;
    l = 30 * dir;
    r = -30 * dir;
    if (now - lastSeen > 20000) {
      driveStop();
      showMsg("Lost you :(", 3000);
      setMood(M_SAD, 4000);
    }
  }
}

// drive straight, back up and turn away when something is close
void wanderLogic(int &l, int &r) {
  unsigned long now = millis();
  switch (wanderState) {
    case 0:
      l = r = 60;
      if (tofMM < AVOID_DIST_MM) {
        wanderState = 1;
        wanderUntil = now + 450;
        setMood(M_SURPRISED, 800);
      }
      break;
    case 1:
      l = r = -50;
      if ((long)(now - wanderUntil) >= 0) {
        wanderState = 2;
        wanderDir = random(0, 2) ? 1 : -1;
        wanderUntil = now + random(500, 1300);
      }
      break;
    default:
      l = 40 * wanderDir;
      r = -40 * wanderDir;
      if ((long)(now - wanderUntil) >= 0) wanderState = 0;
      break;
  }
}

void updateDrive() {
  unsigned long now = millis();
  if (now - lastDriveTick < 40) return;
  lastDriveTick = now;

  bool tipped = mpuOk && (fabsf(tiltX) > 0.75f || fabsf(tiltY) > 0.75f);
  if (tipped) { if (!tipSince) tipSince = now; } else tipSince = 0;
  bool unsafe = faceDown || lowBatt || (long)(liftedUntil - now) > 0 || (tipSince && now - tipSince > 300);

  if (driveMode != DM_STOP && (unsafe || !driveEnabled)) {
    driveStop();
    showMsg(lowBatt ? "Battery low!" : "Put me down!", 3000);
    setMood(M_SURPRISED, 2500);
    return;
  }
  if (danceActive) return; // choreography owns the motors until it stops

  int tl = 0, tr = 0;
  bool tofFresh = tofOk && (now - tofStamp < 400);
  switch (driveMode) {
    case DM_MANUAL: {
      if (now - manualStamp > manualHold) { driveStop(); return; }
      int y = manualY, x = manualX;
      if (y > 0 && tofFresh && tofMM < STOP_DIST_MM) y = 0;   // never drive into an obstacle
      tl = y + x;
      tr = y - x;
      break;
    }
    case DM_FOLLOW:
      if (tofFresh) followLogic(tl, tr);
      break;
    case DM_WANDER:
      if (tofFresh) wanderLogic(tl, tr);
      break;
    default: break;
  }
  tl = constrain(tl, -100, 100) * driveMax / 100;
  tr = constrain(tr, -100, 100) * driveMax / 100;

  const int STEP = 14;                       // smooth acceleration
  curL += constrain(tl - curL, -STEP, STEP);
  curR += constrain(tr - curR, -STEP, STEP);
  motorsOut(curL, curR);
}

// ======================= DANCE CHOREOGRAPHIES =======================
// Differential-drive moves: forward/back, spins, wiggles and pauses.
// Keep speeds deliberately low; the normal drive safety checks still apply.
struct DanceStep { int8_t left; int8_t right; uint16_t duration; };
const DanceStep DANCE_PARTY[] = {
  {38,38,320},{-38,-38,260},{42,-42,420},{-42,42,420},
  {35,35,220},{-35,-35,220},{45,-45,260},{-45,45,260}
};
const DanceStep DANCE_WIGGLE[] = {
  {42,-42,220},{-42,42,220},{42,-42,220},{-42,42,220},
  {32,32,300},{-32,-32,300},{0,0,180},{0,0,180}
};
const DanceStep DANCE_SPIN[] = {
  {42,-42,650},{0,0,160},{-42,42,650},{0,0,160},
  {42,-42,420},{-42,42,420},{0,0,200},{0,0,200}
};
const DanceStep DANCE_MOONWALK[] = {
  {-35,-35,260},{0,0,100},{-35,-35,260},{0,0,100},
  {35,35,260},{0,0,100},{-35,-35,260},{0,0,100}
};
const DanceStep* const DANCE_ROUTINES[] = {DANCE_PARTY,DANCE_WIGGLE,DANCE_SPIN,DANCE_MOONWALK};
const char* const DANCE_NAMES[] = {"Party dance!","Robot wiggle!","Spin dance!","Moonwalk!"};

void startDance(int id) {
  if (id < 0) {
    danceActive = false;
    motorsOut(0,0);
    curL = curR = 0;
    showNotice("Dance stopped",1500);
    return;
  }
  if (id > 3) id = 0;
  if (!driveEnabled) { showNotice("Unlock Drive first",2500); return; }
  if (faceDown || lowBatt || (long)(liftedUntil - millis()) > 0) {
    showNotice("Put me down first",2200); return;
  }
  driveStop();
  danceRoutine = (uint8_t)id;
  danceStep = 0;
  danceStepAt = millis();
  danceActive = true;
  motorsOut(DANCE_ROUTINES[danceRoutine][0].left * driveMax / 100,
            DANCE_ROUTINES[danceRoutine][0].right * driveMax / 100);
  poke();
  setScreen(SCR_BUDDY);
  setMood(M_DANCE,0);
  showMsg(DANCE_NAMES[id],2200);
  chirpHappy();
}

void updateDance() {
  if (!danceActive) return;
  unsigned long now = millis();
  bool tipped = mpuOk && (fabsf(tiltX) > 0.75f || fabsf(tiltY) > 0.75f);
  if (!driveEnabled || faceDown || lowBatt || tipped || (long)(liftedUntil-now)>0) {
    danceActive = false;
    motorsOut(0,0); curL = curR = 0;
    showNotice("Dance safety stop",2200);
    return;
  }
  if (now - danceStepAt < DANCE_ROUTINES[danceRoutine][danceStep].duration) return;
  danceStepAt = now;
  danceStep++;
  if (danceStep >= 8) danceStep = 0; // loop until the user presses Stop
  const DanceStep &st = DANCE_ROUTINES[danceRoutine][danceStep];
  int l = st.left * driveMax / 100;
  int r = st.right * driveMax / 100;
  motorsOut(l,r);
}

void drawDrive() {
  drawCentered("DRIVE", 2, 1);
  drawCentered(driveModeName(), 13, 2);
  display.setTextSize(1);
  if (!driveEnabled) {
    drawCentered("Hold touch to unlock", 36, 1);
    drawCentered("or use the phone app", 45, 1);
    return;
  }
  char b[28];
  if (tofOk) {
    if (tofMM >= 1500) strcpy(b, "Dist: --");
    else sprintf(b, "Dist: %d mm", tofMM);
  } else {
    strcpy(b, "Sensor: none");
  }
  display.setCursor(2, 31);
  display.print(b);
  display.drawRect(2, 39, 124, 6, SH110X_WHITE);
  int w = (tofOk && tofMM < 1000) ? ((1000 - tofMM) * 120) / 1000 : 0;
  display.fillRect(4, 41, w, 2, SH110X_WHITE);
  sprintf(b, "L%+d R%+d", curL, curR);
  display.setCursor(2, 46);
  display.print(b);
#if USE_BATT_ADC
  sprintf(b, "%d.%02dV", (int)battV, (int)(battV * 100) % 100);
  display.setCursor(126 - strlen(b) * 6, 46);
  display.print(b);
#endif
}

// ======================= WEATHER =======================

int jsonArr(const String& s, const char* key, int from, float* out, int n) {
  int i = s.indexOf(key, from);
  if (i < 0) return 0;
  const char* p = s.c_str() + i + strlen(key);
  int cnt = 0;
  while (cnt < n) {
    char* e;
    float v = strtof(p, &e);
    if (e == p) break;
    out[cnt++] = v;
    p = e;
    if (*p == ',') p++; else break;
  }
  return cnt;
}

float jsonNum(const String& s, const char* key, int from) {
  float v[1];
  int i = s.indexOf(key, from);
  if (i < 0) return NAN;
  const char* p = s.c_str() + i + strlen(key);
  char* e;
  v[0] = strtof(p, &e);
  if (e == p) return NAN;
  return v[0];
}

void jsonTime(const String& s, const char* key, int from, char* out) {
  strcpy(out, "--:--");
  int i = s.indexOf(key, from);
  if (i < 0) return;
  const char* p = s.c_str() + i + strlen(key);
  const char* T = strchr(p, 'T');
  if (!T || T - p > 12) return;
  strncpy(out, T + 1, 5);
  out[5] = 0;
}

uint8_t wxKind(int c) {
  if (c <= 1) return W_CLEAR;
  if (c <= 3) return W_CLOUD;
  if (c == 45 || c == 48) return W_FOG;
  if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) return W_RAIN;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return W_SNOW;
  if (c >= 95) return W_STORM;
  return W_CLOUD;
}

const char* wxText(int c) {
  if (c == 0) return "Clear sky";
  if (c <= 2) return "Some clouds";
  if (c == 3) return "Overcast";
  if (c == 45 || c == 48) return "Foggy";
  if (c >= 51 && c <= 57) return "Drizzle";
  if (c >= 61 && c <= 67) return "Rain";
  if (c >= 71 && c <= 77) return "Snow";
  if (c >= 80 && c <= 82) return "Showers";
  if (c == 85 || c == 86) return "Snow showers";
  if (c >= 95) return "Thunderstorm";
  return "Unknown";
}

String fcText(int i) {
  String d = "Today";
  if (i > 0) {
    struct tm ti;
    if (getTime(ti)) d = DAYS3[(ti.tm_wday + i) % 7];
    else d = String("Day ") + (i + 1);
  }
  return d + " " + String((int)lroundf(dMax[i])) + "/" + String((int)lroundf(dMin[i])) + "C, rain " +
         String(dRain[i]) + "%, " + wxText(dCode[i]);
}

String wxSummary() {
  if (!wxValid) return String("Weather not loaded yet.");
  return String(wxName) + ": " + String(wxTemp, 1) + "C (feels " + String((int)lroundf(wxFeels)) + "C), " +
         wxText(wxCode) + ", humidity " + String(wxHum) + "%, wind " + String((int)lroundf(wxWind)) +
         " km/h. Sunrise " + sunriseS + ", sunset " + sunsetS + ".";
}

void fetchWeather() {
  nextWeatherFetch = millis() + 30000UL;       // retry soon unless it succeeds
  if (WiFi.status() != WL_CONNECTED) { strcpy(wxErr, "NO WIFI"); return; }
  if (ESP.getFreeHeap() < 9000) { strcpy(wxErr, "LOW MEMORY"); return; }

  WiFiClient client;                           // plain HTTP: no TLS memory needed
  HTTPClient http;
  http.useHTTP10(true);

  String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + wxLat + "&longitude=" + wxLon +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,weather_code,wind_speed_10m"
               "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset"
               "&timezone=auto&forecast_days=3";

  if (!http.begin(client, url)) { strcpy(wxErr, "BAD LINK"); return; }
  http.setTimeout(7000);
  int code = http.GET();
  Serial.printf("Weather HTTP %d, heap %u\n", code, ESP.getFreeHeap());
  if (code != 200) snprintf(wxErr, sizeof(wxErr), "HTTP ERROR %d", code);
  else strcpy(wxErr, "BAD DATA");
  if (code == 200) {
    String body = http.getString();
    int c = body.indexOf("\"current\":{");
    int d = body.indexOf("\"daily\":{");
    if (c >= 0) {
      float t = jsonNum(body, "\"temperature_2m\":", c);
      float h = jsonNum(body, "\"relative_humidity_2m\":", c);
      float w = jsonNum(body, "\"weather_code\":", c);
      float f = jsonNum(body, "\"apparent_temperature\":", c);
      float ws = jsonNum(body, "\"wind_speed_10m\":", c);
      float day = jsonNum(body, "\"is_day\":", c);
      if (!isnan(t) && !isnan(h) && !isnan(w)) {
        wxTemp = t;
        wxHum = (int)h;
        wxCode = (int)w;
        wxFeels = isnan(f) ? t : f;
        wxWind = isnan(ws) ? 0 : ws;
        wxIsDay = isnan(day) ? 1 : (int)day;
        wxValid = true;
        wxErr[0] = 0;
        nextWeatherFetch = millis() + 20UL * 60UL * 1000UL;

        uint8_t k = wxKind(wxCode);
        if ((k == W_RAIN || k == W_STORM) && wxPrevKind != k) showMsg("Rain! Take umbrella", 6000);
        wxPrevKind = k;
      }
    }
    if (d >= 0) {
      float a[3];
      int n;
      n = jsonArr(body, "\"weather_code\":[", d, a, 3);
      for (int i = 0; i < n; i++) dCode[i] = (int)a[i];
      n = jsonArr(body, "\"temperature_2m_max\":[", d, a, 3);
      for (int i = 0; i < n; i++) dMax[i] = a[i];
      n = jsonArr(body, "\"temperature_2m_min\":[", d, a, 3);
      for (int i = 0; i < n; i++) dMin[i] = a[i];
      n = jsonArr(body, "\"precipitation_probability_max\":[", d, a, 3);
      for (int i = 0; i < n; i++) dRain[i] = (int)a[i];
      jsonTime(body, "\"sunrise\":[\"", d, sunriseS);
      jsonTime(body, "\"sunset\":[\"", d, sunsetS);
    }
  }
  http.end();
}

// ======================= TELEGRAM =======================

bool tgRequest(const String& path, String& out) {
  if (!tgToken[0] || WiFi.status() != WL_CONNECTED) return false;
  if (ESP.getFreeHeap() < 16000) return false;
  if (!tgInit) {
    tgClient.setInsecure();
    tgClient.setBufferSizes(2048, 512);
    tgInit = true;
  }
  tgHttp.setReuse(true);
  if (!tgHttp.begin(tgClient, String("https://api.telegram.org/bot") + tgToken + path)) return false;
  tgHttp.setTimeout(4000);
  int code = tgHttp.GET();
  if (code == 200) out = tgHttp.getString();
  tgHttp.end();
  return code == 200;
}

void tgSendTo(const String& chat, const String& text) {
  String o;
  tgRequest(String("/sendMessage?chat_id=") + chat + "&text=" + urlEncode(text), o);
}

String tgExtractText(const String& body) {
  int t = body.indexOf("\"text\":\"");
  if (t < 0) return "";
  String out;
  int i = t + 8, n = body.length();
  while (i < n) {
    char c = body[i];
    if (c == '"') break;
    if (c == '\\' && i + 1 < n) {
      char d = body[i + 1];
      if (d == 'n' || d == 'r' || d == 't') { out += ' '; i += 2; continue; }
      if (d == 'u') { out += '?'; i += 6; continue; }
      out += d; i += 2; continue;
    }
    out += c;
    i++;
  }
  return out;
}

int findMood(const String& v) {
  for (int i = 0; i < M_COUNT; i++) if (v == MOOD_NAMES[i]) return i;
  return -1;
}

String statusText() {
  String s = String("Persona: ") + PERSONA.name + "\nMood: " + MOOD_NAMES[mood] +
             "\nWiFi: " + WiFi.RSSI() + " dBm\nWeather: ";
  s += wxValid ? (String(wxTemp, 1) + "C " + wxText(wxCode)) : String("n/a");
  s += String("\nPets: ") + pets + "  Shakes: " + shakes + "  Focus: " + focusSessions;
  s += String("\nHeap: ") + ESP.getFreeHeap() + " B\nUptime: " + (millis() / 60000UL) + " min";
  return s;
}

String remindersText() {
  String s;
  int cnt = 0;
  for (int i = 0; i < 8; i++) {
    if (!(rems[i].flags & 0x80)) continue;
    char tb[8];
    fmtTime(rems[i].hour, rems[i].min, tb);
    s += String(i + 1) + ". " + tb + " " + rems[i].text;
    s += (rems[i].flags & 0x02) ? " (once)" : ((rems[i].days == 0x7F || rems[i].days == 0) ? " (daily)" : " (custom days)");
    s += (rems[i].flags & 0x01) ? "\n" : " [off]\n";
    cnt++;
  }
  if (!cnt) s = "No reminders. Add: /remind 14:30 Call client";
  return s;
}

void tgHandle(const String& chat, String text) {
  text.trim();
  if (text.length() == 0) return;
  if (!tgChat[0]) {
    tgSendTo(chat, String("Hi! Your chat ID is ") + chat +
             ". Open the Buddy dashboard > Settings and paste it there to unlock control.");
    return;
  }
  if (chat != String(tgChat)) return;
  poke();

  String cmd, arg;
  if (text[0] == '/') {
    int sp = text.indexOf(' ');
    cmd = sp < 0 ? text : text.substring(0, sp);
    arg = sp < 0 ? String("") : text.substring(sp + 1);
    arg.trim();
    int at = cmd.indexOf('@');
    if (at > 0) cmd = cmd.substring(0, at);
    cmd.toLowerCase();
  } else {
    cmd = "/say";
    arg = text;
  }

  if (cmd == "/start" || cmd == "/help") {
    tgSendTo(chat, "Desk Buddy commands:\n/status\n/mood happy|sad|love|angry|sleepy|cool|dance|dizzy|surprised|bored|scared|silly|wink|cry|shy|iloveyou\n"
                   "/persona cheery|sassy|lazy|nerdy\n/bangla [0-7]  /culture\n/say text  (or just type any text - shown BIG)\n/pet\n/love  /joke\n"
                   "/song 1-4  |  /song stop\n"
                   "/timer 25  |  /timer stop\n/weather  /forecast\n"
                   "/remind 14:30 text  (once)\n/remind daily 08:00 text\n/reminders  /del 1\n/screen 0-10\n/follow  /wander  /stop\n/drive forward|back|left|right [sec]");
  } else if (cmd == "/bangla" || cmd == "/culture") {
    int id = arg.length() ? arg.toInt() : random(0, 8);
    id = constrain(id, 0, 7);
    playBanglaCulture(id);
    tgSendTo(chat, "Bangladesh culture moment! 0=Noboborsho, 1=Ekushey, 2=Bijoy, 3=Eid, 4=Cha Adda, 5=Dhakaiya, 6=Cricket, 7=Traffic joke.");
  } else if (cmd == "/status") {
    tgSendTo(chat, statusText());
  } else if (cmd == "/mood") {
    arg.toLowerCase();
    int i = findMood(arg);
    if (i >= 0) {
      setMood(i, 60000);
      setScreen(SCR_BUDDY);
      showMsg(moodMsg(i), 3500);
      tgSendTo(chat, String("Mood: ") + MOOD_NAMES[i]);
    } else tgSendTo(chat, "Unknown mood. Try /help");
  } else if (cmd == "/persona") {
    arg.toLowerCase();
    int p = -1;
    if (arg.length() == 1 && isdigit(arg[0])) p = arg.toInt();
    for (int i = 0; i < P_COUNT; i++) if (arg == PERSONA_NAMES_L[i]) p = i;
    if (p >= 0 && p < P_COUNT) { setPersona(p); tgSendTo(chat, String("Personality: ") + PERSONA.name); }
    else tgSendTo(chat, "Use: cheery, sassy, lazy or nerdy");
  } else if (cmd == "/say") {
    sayText(arg, -1);
    tgSendTo(chat, "Sent to the OLED.");
  } else if (cmd == "/pet") {
    setScreen(SCR_BUDDY);
    onPet();
    tgSendTo(chat, "He loved it!");
  } else if (cmd == "/love") {
    iLoveYou();
    tgSendTo(chat, "He loves you too!");
  } else if (cmd == "/name") {
    setGfName(arg);
    saveGf();
    tgSendTo(chat, gfName[0] ? String("Her name saved: ") + gfName : String("Name cleared."));
  } else if (cmd == "/gf") {
    setScreen(SCR_BUDDY);
    gfShowByKey(arg);
    tgSendTo(chat, "Sent to her screen!");
  } else if (cmd == "/joke") {
    tellJoke();
    tgSendTo(chat, "Joke sent. Ha ha!");
  } else if (cmd == "/timer") {
    arg.toLowerCase();
    if (arg == "stop") { pauseTimer(); tgSendTo(chat, "Timer paused."); }
    else {
      int m = arg.length() ? arg.toInt() : focusMinutes;
      if (m < 1) m = focusMinutes;
      startTimer(m);
      tgSendTo(chat, String("Focus timer started: ") + constrain(m, 1, 120) + " min");
    }
  } else if (cmd == "/follow") {
    tgSendTo(chat, setDriveMode(DM_FOLLOW) ? "Following you!" : "Cannot follow: drive locked, no sensor or unsafe.");
  } else if (cmd == "/wander") {
    tgSendTo(chat, setDriveMode(DM_WANDER) ? "Exploring!" : "Cannot roam: drive locked, no sensor or unsafe.");
  } else if (cmd == "/stop") {
    setDriveMode(DM_STOP);
    tgSendTo(chat, "Stopped.");
  } else if (cmd == "/drive") {
    arg.toLowerCase();
    if (!driveEnabled) {
      tgSendTo(chat, "Drive is locked. Unlock it in the dashboard (Drive tab) or hold the touch sensor on the DRIVE screen.");
    } else {
      int sp = arg.indexOf(' ');
      String dir = sp < 0 ? arg : arg.substring(0, sp);
      float secs = sp < 0 ? 1.0f : arg.substring(sp + 1).toFloat();
      secs = constrain(secs, 0.2f, 5.0f);
      int x = 0, y = 0;
      if (dir == "forward" || dir == "f") y = 70;
      else if (dir == "back" || dir == "b") y = -70;
      else if (dir == "left" || dir == "l") x = -70;
      else if (dir == "right" || dir == "r") x = 70;
      if (x || y) {
        manualX = x; manualY = y;
        manualStamp = millis();
        manualHold = (unsigned long)(secs * 1000.0f);
        if (driveMode != DM_MANUAL) setDriveMode(DM_MANUAL);
        tgSendTo(chat, "OK");
      } else {
        tgSendTo(chat, "Use: /drive forward|back|left|right [seconds]");
      }
    }
  } else if (cmd == "/song") {
    arg.toLowerCase();
    if (arg == "stop") { if (songActive) songStop(); tgSendTo(chat, "Stopped."); }
    else {
      int id = arg.length() ? arg.toInt() - 1 : songNext;
      if (id < 0 || id >= N_SONGS) id = 0;
      songStart(id);
      tgSendTo(chat, String("Playing: ") + SONGS[id].name + "  (/song 1-4, /song stop)");
    }
  } else if (cmd == "/screen") {
    setScreen(constrain(arg.toInt(), 0, SCR_COUNT - 1));
    tgSendTo(chat, "OK");
  } else if (cmd == "/weather") {
    tgSendTo(chat, wxSummary());
  } else if (cmd == "/forecast") {
    if (!wxValid) tgSendTo(chat, "Weather not loaded yet.");
    else tgSendTo(chat, fcText(0) + "\n" + fcText(1) + "\n" + fcText(2));
  } else if (cmd == "/remind") {
    bool daily = false;
    String a = arg;
    if (a.startsWith("daily ")) { daily = true; a = a.substring(6); a.trim(); }
    int h = -1, m = -1;
    char txt[24] = "";
    if (sscanf(a.c_str(), "%d:%d %20[^\n]", &h, &m, txt) >= 2) {
      if (!txt[0]) strcpy(txt, "Reminder");
      char clean[21];
      cleanCopy(String(txt), clean, 21);
      int idx = addReminder(h, m, 0x7F, clean, !daily);
      if (idx >= 0) {
        char tb[8];
        fmtTime(h, m, tb);
        tgSendTo(chat, String("Reminder #") + (idx + 1) + " set for " + tb + (daily ? " (daily)" : " (once)"));
      } else tgSendTo(chat, "Could not add (time invalid or all 8 slots used).");
    } else tgSendTo(chat, "Use: /remind 14:30 Call client");
  } else if (cmd == "/reminders") {
    tgSendTo(chat, remindersText());
  } else if (cmd == "/del") {
    int n = arg.toInt() - 1;
    if (n >= 0 && n < 8 && (rems[n].flags & 0x80)) { rems[n].flags = 0; saveReminders(); tgSendTo(chat, "Deleted."); }
    else tgSendTo(chat, "No such reminder.");
  } else {
    tgSendTo(chat, "Unknown command. Try /help");
  }
}

void tgPoll() {
  nextTgPoll = millis() + 5000;
  if (!tgToken[0] || WiFi.status() != WL_CONNECTED) return;

  String body;
  String path = tgSynced ? String("/getUpdates?limit=1&timeout=0&offset=") + tgOffset
                         : String("/getUpdates?limit=1&timeout=0&offset=-1");
  if (!tgRequest(path, body)) { nextTgPoll = millis() + 30000; return; }

  int u = body.indexOf("\"update_id\":");
  if (u < 0) { tgSynced = true; return; }
  tgOffset = body.substring(u + 12).toInt() + 1;

  if (!tgSynced) { tgSynced = true; return; }   // first run: skip old messages

  String chat;
  int c = body.indexOf("\"chat\":{\"id\":");
  if (c >= 0) {
    int j = c + 13, n = body.length();
    while (j < n && (isdigit(body[j]) || body[j] == '-')) chat += body[j++];
  }
  String text = tgExtractText(body);
  if (chat.length() && text.length()) {
    chirpHappy();
    tgHandle(chat, text);
  }
}

// ======================= BLINK / GAZE / MOOD =======================

void updateBlink() {
  unsigned long now = millis();
  if (!blinking && (long)(now - nextBlink) >= 0) {
    blinking = true;
    blinkEnd = now + 130;
  }
  if (blinking && (long)(now - blinkEnd) >= 0) {
    blinking = false;
    nextBlink = now + (unsigned long)(random(2500, 6500) / PERSONA.speed);
    if (random(0, 5) == 0) nextBlink = now + 260;
  }
  float t = now / 1000.0f;
  float base = 1.0f;
  switch (mood) {
    case M_SLEEPY: base = 0.25f + 0.15f * sinf(t * 0.9f); break;
    case M_BORED:  base = 0.55f; break;
    case M_ANGRY:  base = 0.85f; break;
    default: break;
  }
  float target = blinking ? 0.0f : base;
  eyeOpen += (target - eyeOpen) * 0.55f;
}

void updateGaze() {
  unsigned long now = millis();
  bool tilted = mpuOk && (fabsf(tiltX) > 0.12f || fabsf(tiltY) > 0.12f);
  if (motionState == MS_HELD && !heldComfort) {   // held in the air: looks down, afraid to fall
    if ((long)(now - nextGazeChange) >= 0) { nextGazeChange = now + random(150, 400); gazeTX = random(-3, 4); }
    gazeTY = 3;
  } else if (curL != 0 || curR != 0) {     // look where we are turning
    gazeTX = constrain((curL - curR) / 10, -4, 4);
    gazeTY = 0;
  } else if (tilted) {
    gazeTX = constrain(tiltX * 12.0f, -4.0f, 4.0f);
    gazeTY = constrain(tiltY * 10.0f, -3.0f, 3.0f);
  } else if ((long)(now - nextGazeChange) >= 0) {
    nextGazeChange = now + random(1200, 3800);
    gazeTX = random(-4, 5);
    gazeTY = random(-2, 3);
    if (random(0, 4) == 0) { gazeTX = 0; gazeTY = 0; }
  }
  float bias = (mood == M_SLEEPY || mood == M_BORED || mood == M_SAD) ? 2.0f : 0.0f;
  gazeX += (gazeTX - gazeX) * 0.3f;
  gazeY += (gazeTY + bias - gazeY) * 0.3f;
}

uint8_t desiredMood() {
  if (faceDown) return M_SLEEPY;
  if (motionState == MS_HELD) return heldComfort ? M_COOL : M_SCARED;
  if (nightNow) return M_SLEEPY;
  if (timerRunning) return M_COOL;
  uint8_t s = idleStage();
  if (s == 2) return M_SLEEPY;
  if (s == 1) return M_BORED;
  return PERSONA.idle[0];
}

void updateMood() {
  if (defaultAnimOn && screenMode == SCR_BUDDY) { pendingMood = -1; return; }
  if (screenMode != SCR_BUDDY) { pendingMood = -1; return; }
  unsigned long now = millis();
  if (songActive) { mood = M_DANCE; moodUntil = 0; return; }
  if (moodUntil && (long)(now - moodUntil) >= 0) moodUntil = 0;
  if (moodUntil == 0) {
    uint8_t d = desiredMood();
    mood = d;
    if (d == PERSONA.idle[0] && !faceDown && !nightNow && !timerRunning &&
        idleStage() == 0 && (long)(now - nextDrift) >= 0) {
      uint8_t pick = PERSONA.idle[random(0, 4)];
      quietMood = true; setMood(pick, random(5000, 9000)); quietMood = false;
      nextDrift = now + random(12000, 25000);
    }
  }
}

void updateHearts() {
  for (int i = 0; i < 10; i++) {
    if (hearts[i].on) {
      hearts[i].y -= 1.0f;
      hearts[i].x += sinf(hearts[i].y * 0.25f) * 0.6f;
      if (hearts[i].y < -6) hearts[i].on = false;
    }
  }
}

// ======================= TOUCH =======================
// 1 tap pet | 2 taps next screen | 3 taps song | 4 taps I LOVE YOU | 5 taps joke
// hold 1 s = persona | hold 2.5 s = sound ON/OFF (release to confirm)

uint8_t nextVisibleScreen(uint8_t current) {
  const uint8_t count = sizeof(USER_SCREEN_LIST) / sizeof(USER_SCREEN_LIST[0]);
  for (uint8_t i = 0; i < count; i++) {
    if (USER_SCREEN_LIST[i] == current) return USER_SCREEN_LIST[(i + 1) % count];
  }
  return USER_SCREEN_LIST[0];
}

void handleTaps(uint8_t n) {
  if (nsKind != NS_NONE) { if (songActive) songStop(); nsEnd(true); soundStop(); return; }   // any tap closes the love show
  if (screenMode == SCR_GRAVITY) {
    if (gameId) {
      if (gOverAt) {
        if (gEndChoicePlay) startGame(gameId);
        else { gameId = 0; gOverAt = 0; gameMenuSelected = 0; gameMenuArmed = false; setScreen(SCR_GRAVITY); }
      } else if (gameId == 2) {
        if (gJump <= 0.5f) { gVel = 145.0f; beep(1100, 35); }
      } else if (gameId == 3) {
        gScore += n; beep(1450, 35); gTapX = random(14, 114); gTapY = random(22, 49);
        if (gScore >= 10) { gOverAt = millis(); gPlayerWon = true; }
      } else {
        gameId = 0; gOverAt = 0; beep(900, 35);
      }
    } else {
      if (n >= 2) {
        // Double tap leaves Game Hub and advances to the next available robot screen/mode.
        gameMenuArmed = false;
        gameId = 0;
        beep(1550, 45);
        setScreen(nextVisibleScreen(SCR_GRAVITY));
      } else {
        // Single tap immediately opens the highlighted game.
        gameHubTap();
      }
    }
    return;
  }
  if (gameId) { gameId = 0; return; }
  if (songActive) { songStop(); return; }          // any tap stops the song
  if (sceneOn() && screenMode == SCR_BUDDY) { sceneUntil = 0; return; }
  if (bigActive()) { dismissBig(); return; }       // any tap closes the big text
  if (remAlertActive) {
    if (n == 1) dismissReminder(); else snoozeReminder();
    return;
  }
  if ((driveMode != DM_STOP || danceActive) && screenMode != SCR_DRIVE) {   // any touch = emergency stop
    driveStop();
    showNotice("Stopped", 1500);
    return;
  }
  if (n == 2) {                                   // every screen: next screen
    msgUntil = 0;
    setScreen(nextVisibleScreen(screenMode));
    if (screenMode == SCR_BUDDY_SELECT) buddyPreview = persona;
    beep(1500, 30);
    return;
  }
  if (screenMode == SCR_BUDDY_SELECT) {
    if (n == 1) { setScreen(SCR_BUDDY); setPersona(buddyPreview); }
    return;
  }
  if (screenMode != SCR_BUDDY) {                   // other screens: only their own job, no moods
    if (n != 1) return;
    switch (screenMode) {
      case SCR_CLOCK:
      case SCR_WORLD:
        use24h = !use24h; saveMain();
        showNotice(use24h ? "24 hour" : "12 hour", 1000);
        break;
      case SCR_FOCUS:     toggleTimer(); break;
      case SCR_WEATHER:
      case SCR_FORECAST:
        nextWeatherFetch = millis();
        showNotice("Refreshing...", 1200);
        break;
      case SCR_REMIND:    remPage++; break;
      case SCR_STOPWATCH: toggleStopwatch(); break;
      case SCR_SENSORS:   sensorBig = !sensorBig; break;
      case SCR_GRAVITY: gameId = 0; gameMenuSelected = 0; break;
      case SCR_DRIVE:     cycleDriveMode(); break;
      case SCR_MINI:      miniFlip ^= 1; break;
    }
    return;
  }
  if (n == 1) onPet();
  else if (n == 3) {
    songStart(songNext);                           // party song, next song each time
    songNext = (songNext + 1) % N_SONGS;
  } else if (n == 4) {
    if (gfName[0]) nsBegin(NS_LOVE); else iLoveYou();     // 4 taps = I LOVE YOU + her name
  } else if (n == 5 || !gfName[0]) {
    tellJoke();
  } else {
    gfLine();                                             // 6+ taps = funny love line with her name
  }
}

void updateTouch() {
  bool t = (digitalRead(TOUCH_PIN) == TOUCH_ACTIVE_LEVEL);
  unsigned long now = millis();
  bool special = remAlertActive || screenMode == SCR_STOPWATCH || screenMode == SCR_DRIVE;

  if (t && !touchDown) {
    touchDown = true;
    touchStart = now;
    longHandled = false;
    holdBeep1 = holdBeep2 = false;
    Serial.println("TOUCH");
#if TOUCH_CLICK
    if (!songActive && soundOn) sndPushRaw(2200, 0, 40, 0);
#endif
    interact();
  }

  if (t && touchDown) {
    unsigned long held = now - touchStart;
    if (special) {                                  // these screens act at 0.9 s as before
      if (!longHandled && held >= 900) {
        longHandled = true;
        tapCount = 0;
        if (remAlertActive) dismissReminder();
        else if (screenMode == SCR_STOPWATCH) { resetStopwatch(); beep(900, 60); }
        else if (screenMode == SCR_DRIVE) setDriveEnabled(!driveEnabled);
      }
    } else {
      if (!holdBeep1 && held >= 900)  { holdBeep1 = true; beep(1500, 30); }
      if (!holdBeep2 && held >= 2500) { holdBeep2 = true; beep(1000, 40); }
    }
  }

  if (!t && touchDown) {
    touchDown = false;
    unsigned long held = now - touchStart;
    if (!special && held >= 900) {                  // long press: act on release
      tapCount = 0;
      if (held >= 2500) {
        soundOn = !soundOn;
        saveMain();
        showNotice(soundOn ? "Sound ON" : "Sound OFF", 2000);
        if (soundOn) chirpHappy();
      } else if (screenMode == SCR_BUDDY) {
        buddyPreview = persona;
        setScreen(SCR_BUDDY_SELECT);
      } else if (screenMode == SCR_FOCUS) {
        resetTimer();
      }
    } else if (!longHandled && held > 30) {
      tapCount++;
      lastTapTime = now;
    }
  }

  if (tapCount > 0 && !touchDown && now - lastTapTime > 350) {
    handleTaps(tapCount);
    tapCount = 0;
  }
}

// ======================= DRAWING: FACE =======================

void drawHeart(int x, int y, int r) {
  display.fillCircle(x - r + 1, y, r, SH110X_WHITE);
  display.fillCircle(x + r - 1, y, r, SH110X_WHITE);
  display.fillTriangle(x - (r + 3), y + 1, x + (r + 3), y + 1, x, y + r + 5, SH110X_WHITE);
}

void drawBlush(int cx, int cy) {                  // little hatch marks on a cheek
  for (int k = 0; k < 4; k++) display.drawLine(cx - 6 + k * 4, cy + 3, cx - 4 + k * 4, cy, SH110X_WHITE);
}

void drawEye(int cx, int cy, bool left) {
  int gx = constrain((int)gazeX, -4, 4);
  int gy = constrain((int)gazeY, -4, 4);
  float t = millis() / 1000.0f;

  switch (mood) {
    case M_LOVE: {
      int r = 4 + ((int)(t * 5) % 2);
      drawHeart(cx, cy - 2, r);
      return;
    }
    case M_ILY: {                                   // big beating hearts + blush
      int r = 5 + (int)((sinf(t * 8.0f) + 1.0f) * 1.5f);
      drawHeart(cx, cy - 3, r);
      drawBlush(cx, cy + 13);
      return;
    }
    case M_DIZZY: {
      float a = t * 10.0f * (left ? 1 : -1);
      display.drawCircle(cx, cy, 9, SH110X_WHITE);
      display.fillCircle(cx + (int)(cosf(a) * 5), cy + (int)(sinf(a) * 5), 2, SH110X_WHITE);
      display.drawPixel(cx, cy, SH110X_WHITE);
      return;
    }
    case M_SURPRISED: {
      display.drawCircle(cx, cy, 10, SH110X_WHITE);
      display.drawCircle(cx, cy, 9, SH110X_WHITE);
      display.fillCircle(cx + gx / 2, cy + gy / 2, 3, SH110X_WHITE);
      return;
    }
    case M_COOL: {
      display.drawRoundRect(cx - 10, cy - 6, 20, 13, 4, SH110X_WHITE);
      display.drawRoundRect(cx - 9, cy - 5, 18, 11, 3, SH110X_WHITE);
      for (int yy = cy - 4; yy <= cy + 4; yy++)
        for (int xx = cx - 8; xx <= cx + 8; xx++)
          if (((xx + yy) & 1) == 0) display.drawPixel(xx, yy, SH110X_WHITE);
      return;
    }
    case M_DANCE: {
      display.drawLine(cx - 8, cy + 3, cx, cy - 4, SH110X_WHITE);
      display.drawLine(cx, cy - 4, cx + 8, cy + 3, SH110X_WHITE);
      display.drawLine(cx - 8, cy + 4, cx, cy - 3, SH110X_WHITE);
      display.drawLine(cx, cy - 3, cx + 8, cy + 4, SH110X_WHITE);
      return;
    }
    case M_SCARED: {
      int jx = random(-1, 2), jy = random(0, 2);
      display.fillCircle(cx, cy, 10, SH110X_WHITE);
      display.fillCircle(cx + gx / 2 + jx, cy + 3 + jy, 3, SH110X_BLACK);   // tiny pupil, looking down
      if (left) {                                                           // worried eyebrows
        display.drawLine(cx - 9, cy - 11, cx + 8, cy - 15, SH110X_WHITE);
        display.drawLine(cx - 9, cy - 10, cx + 8, cy - 14, SH110X_WHITE);
      } else {
        display.drawLine(cx - 8, cy - 15, cx + 9, cy - 11, SH110X_WHITE);
        display.drawLine(cx - 8, cy - 14, cx + 9, cy - 10, SH110X_WHITE);
      }
      return;
    }
    case M_WINK: {                                  // right eye winks
      if (!left) {
        display.drawLine(cx - 8, cy + 2, cx, cy - 4, SH110X_WHITE);
        display.drawLine(cx, cy - 4, cx + 8, cy + 2, SH110X_WHITE);
        display.drawLine(cx - 8, cy + 3, cx, cy - 3, SH110X_WHITE);
        display.drawLine(cx, cy - 3, cx + 8, cy + 3, SH110X_WHITE);
        return;
      }
      break;                                        // left eye = normal eye
    }
    case M_SILLY: {                                 // cross-eyed
      display.fillRoundRect(cx - 9, cy - 9, 18, 18, 5, SH110X_WHITE);
      display.fillCircle(cx + (left ? 4 : -4), cy + (int)(sinf(t * 6.0f) * 2), 4, SH110X_BLACK);
      return;
    }
    case M_CRY: {                                   // shut eyes + streaming tears
      display.drawLine(cx - 8, cy - 3, cx, cy + 3, SH110X_WHITE);
      display.drawLine(cx, cy + 3, cx + 8, cy - 3, SH110X_WHITE);
      display.drawLine(cx - 8, cy - 2, cx, cy + 4, SH110X_WHITE);
      display.drawLine(cx, cy + 4, cx + 8, cy - 2, SH110X_WHITE);
      for (int k = 0; k < 3; k++) {
        int ty = cy + 5 + (int)((millis() / 40 + k * 7) % 18);
        int tx = cx + (left ? -5 : 5);
        display.fillCircle(tx, ty, 1, SH110X_WHITE);
        display.drawPixel(tx, ty - 2, SH110X_WHITE);
      }
      return;
    }
    case M_SHY: {                                   // looks away, half-closed lids, blush
      display.fillRoundRect(cx - 9, cy - 9, 18, 18, 5, SH110X_WHITE);
      display.fillCircle(cx - 4, cy + 3, 4, SH110X_BLACK);
      display.fillRect(cx - 10, cy - 10, 20, 8, SH110X_BLACK);
      drawBlush(cx, cy + 11);
      return;
    }
    default: break;
  }

  display.fillRoundRect(cx - 9, cy - 9, 18, 18, 5, SH110X_WHITE);
  display.fillCircle(cx + gx, cy + gy, 4, SH110X_BLACK);
  display.drawPixel(cx + gx - 1, cy + gy - 2, SH110X_WHITE);

  int lid = (int)((1.0f - eyeOpen) * 18.0f);
  if (lid > 0) display.fillRect(cx - 10, cy - 10, 20, lid, SH110X_BLACK);

  if (mood == M_ANGRY || mood == M_SAD) {
    bool lowerRight = (mood == M_ANGRY && left) || (mood == M_SAD && !left);
    if (lowerRight)
      display.fillTriangle(cx - 10, cy - 10, cx + 10, cy - 10, cx + 10, cy - 1, SH110X_BLACK);
    else
      display.fillTriangle(cx - 10, cy - 10, cx + 10, cy - 10, cx - 10, cy - 1, SH110X_BLACK);
  }

  if (mood == M_SAD && left) {
    int ty = cy + 9 + (int)((millis() / 60) % 12);
    display.fillCircle(cx - 6, ty, 1, SH110X_WHITE);
    display.drawPixel(cx - 6, ty - 2, SH110X_WHITE);
  }
}

void drawMouth(int mx, int my) {
  // singing mouth: opens with every note, so sound and animation stay in sync
  bool sing = mouthAmp > 0.12f && (mood == M_HAPPY || mood == M_DANCE || mood == M_LOVE || mood == M_ILY ||
                                   mood == M_COOL || mood == M_WINK || mood == M_SILLY);
  if (sing) {
    int h = 2 + (int)(mouthAmp * 8);
    display.fillRoundRect(mx - 7, my - 1, 14, h + 1, 3, SH110X_WHITE);
    return;
  }
  if (msgActive() && mood != M_DIZZY && mood != M_SCARED && mood != M_CRY) {
    int h = 2 + (int)(fabsf(sinf(millis() / 90.0f)) * 5);
    display.fillRoundRect(mx - 6, my - 1, 12, h + 1, 2, SH110X_WHITE);
    return;
  }
  switch (mood) {
    case M_SAD:
      display.drawLine(mx - 10, my + 5, mx - 5, my + 1, SH110X_WHITE);
      display.drawLine(mx - 5, my + 1, mx + 5, my + 1, SH110X_WHITE);
      display.drawLine(mx + 5, my + 1, mx + 10, my + 5, SH110X_WHITE);
      break;
    case M_ANGRY:
      display.drawLine(mx - 10, my + 3, mx - 5, my + 1, SH110X_WHITE);
      display.drawLine(mx - 5, my + 1, mx, my + 3, SH110X_WHITE);
      display.drawLine(mx, my + 3, mx + 5, my + 1, SH110X_WHITE);
      display.drawLine(mx + 5, my + 1, mx + 10, my + 3, SH110X_WHITE);
      break;
    case M_SLEEPY: {
      int r = 2 + (sinf(millis() / 600.0f) > 0 ? 1 : 0);
      display.drawCircle(mx, my + 3, r, SH110X_WHITE);
      break;
    }
    case M_SURPRISED:
      display.drawCircle(mx, my + 3, 5, SH110X_WHITE);
      break;
    case M_DIZZY: {
      int f = (millis() / 100) % 2;
      for (int i = 0; i < 6; i++) {
        int x0 = mx - 12 + i * 4;
        int y0 = my + 2 + (((i + f) % 2) ? 2 : -2);
        int y1 = my + 2 + (((i + 1 + f) % 2) ? 2 : -2);
        display.drawLine(x0, y0, x0 + 4, y1, SH110X_WHITE);
      }
      break;
    }
    case M_SCARED: {                       // trembling mouth
      int f = (millis() / 70) % 2;
      for (int i = 0; i < 6; i++) {
        int x0 = mx - 12 + i * 4;
        int y0 = my + 3 + (((i + f) % 2) ? 2 : -1);
        int y1 = my + 3 + (((i + 1 + f) % 2) ? 2 : -1);
        display.drawLine(x0, y0, x0 + 4, y1, SH110X_WHITE);
      }
      break;
    }
    case M_BORED:
      display.drawLine(mx - 7, my + 2, mx + 7, my + 2, SH110X_WHITE);
      break;
    case M_COOL:
      display.drawLine(mx - 9, my + 3, mx + 4, my + 3, SH110X_WHITE);
      display.drawLine(mx + 4, my + 3, mx + 10, my - 1, SH110X_WHITE);
      break;
    case M_SILLY: {                        // tongue out, wiggling
      display.drawLine(mx - 10, my + 1, mx + 10, my + 1, SH110X_WHITE);
      display.fillRoundRect(mx - 3 + (int)(sinf(millis() / 120.0f) * 2), my + 1, 7,
                            6 + (int)(fabsf(sinf(millis() / 200.0f)) * 3), 3, SH110X_WHITE);
      break;
    }
    case M_CRY: {                          // wobbly wail
      int w = (millis() / 90) % 2;
      display.fillRoundRect(mx - 6, my, 12, 7 + w, 3, SH110X_WHITE);
      break;
    }
    case M_SHY:
      display.drawLine(mx - 4, my + 2, mx - 2, my + 3, SH110X_WHITE);
      display.drawLine(mx - 2, my + 3, mx + 2, my + 1, SH110X_WHITE);
      display.drawLine(mx + 2, my + 1, mx + 4, my + 2, SH110X_WHITE);
      break;
    case M_ILY:                            // heart-shaped lips
      drawHeart(mx, my + 1, 2);
      break;
    case M_DANCE:
    case M_LOVE:
      display.fillRoundRect(mx - 10, my - 3, 20, 11, 5, SH110X_WHITE);
      display.fillRect(mx - 11, my - 4, 22, 5, SH110X_BLACK);
      break;
    default:
      display.drawLine(mx - 11, my - 3, mx - 6, my + 2, SH110X_WHITE);
      display.drawLine(mx - 6, my + 2, mx, my + 4, SH110X_WHITE);
      display.drawLine(mx, my + 4, mx + 6, my + 2, SH110X_WHITE);
      display.drawLine(mx + 6, my + 2, mx + 11, my - 3, SH110X_WHITE);
      break;
  }
}

void drawExtras(int ox, int oy, float t) {
  display.setTextSize(1);
  switch (mood) {
    case M_SLEEPY:
      for (int i = 0; i < 3; i++) {
        int ph = ((int)(t * 10 + i * 9)) % 27;
        int zy = 30 - ph + FACE_Y_SHIFT;
        if (zy > 1) {
          display.setCursor(98 + i * 4 + ph / 4, zy);
          display.print(i == 2 ? 'Z' : 'z');
        }
      }
      break;
    case M_ANGRY:
      display.setCursor(94 + ox, 13 + oy);
      display.print('#');
      break;
    case M_SURPRISED:
      display.setTextSize(2);
      display.setCursor(110, 6 + FACE_Y_SHIFT + (int)(sinf(t * 20) * 1.5f));
      display.print('!');
      break;
    case M_DIZZY:
      for (int i = 0; i < 3; i++) {
        float a = t * 4.0f + i * 2.09f;
        int x = 64 + ox + (int)(cosf(a) * 38);
        int y = 6 + oy + (int)(sinf(a) * 3);
        display.drawLine(x - 2, y, x + 2, y, SH110X_WHITE);
        display.drawLine(x, y - 2, x, y + 2, SH110X_WHITE);
      }
      break;
    case M_SCARED: {                       // sweat drop
      int sx = 108, sy = 12 + FACE_Y_SHIFT + (int)((millis() / 80) % 18);
      display.fillCircle(sx, sy + 2, 2, SH110X_WHITE);
      display.fillTriangle(sx - 2, sy + 2, sx + 2, sy + 2, sx, sy - 2, SH110X_WHITE);
      break;
    }
    case M_WINK:
      if ((millis() / 300) % 2) {          // twinkle
        display.drawLine(98 + ox, 12 + oy, 104 + ox, 12 + oy, SH110X_WHITE);
        display.drawLine(101 + ox, 9 + oy, 101 + ox, 15 + oy, SH110X_WHITE);
      }
      break;
    case M_ILY: {                          // sparkles
      int sx = ((millis() / 250) % 2) ? 12 : 116;
      int sy = 14 + FACE_Y_SHIFT;
      display.drawLine(sx - 3, sy, sx + 3, sy, SH110X_WHITE);
      display.drawLine(sx, sy - 3, sx, sy + 3, SH110X_WHITE);
      break;
    }
    case M_DANCE:
      display.setCursor(6, 14 + FACE_Y_SHIFT + (int)(sinf(t * 5) * 3));
      display.write(14);
      display.setCursor(114, 22 + FACE_Y_SHIFT + (int)(cosf(t * 5) * 3));
      display.write(14);
      break;
    default: break;
  }
}

// Full screen waving flag for the national anthem (monochrome OLED).
void drawAnthemShow() {
  const int x0 = 29, y0 = 5, w = 70, h = 34, cx = 31, r = 12;
  unsigned long m = millis();
  display.fillRect(x0 - 3, 2, 2, 41, SH110X_WHITE);             // pole
  display.fillCircle(x0 - 2, 2, 2, SH110X_WHITE);
  for (int i = 0; i < w; i++) {
    int dy = (int)(sinf(i * 0.11f - m * 0.006f) * 2.5f * i / w);
    display.drawFastVLine(x0 + i, y0 + dy, h, SH110X_WHITE);
    int dx = i - cx;
    if (abs(dx) <= r) {                                          // the sun
      int half = (int)sqrtf((float)(r * r - dx * dx));
      display.drawFastVLine(x0 + i, y0 + dy + h / 2 - half, half * 2 + 1, SH110X_BLACK);
    }
  }
  for (int i = 0; i < 6; i++) {                                  // twinkles
    int sx = (i < 3) ? 8 + i * 4 : 108 + (i - 3) * 6;
    int sy = 8 + (i * 13) % 30;
    if (((m / 300) + i) % 3 == 0) {
      display.drawFastHLine(sx - 2, sy, 5, SH110X_WHITE);
      display.drawFastVLine(sx, sy - 2, 5, SH110X_WHITE);
    } else display.drawPixel(sx, sy, SH110X_WHITE);
  }
  drawCentered("AMAR SONAR BANGLA", 46, 1);
  drawCentered("AMI TOMAY BHALOBASHI", 55, 1);
}

// arms, feet and music bars for the on-screen dance (6 styles, 2.4 s each)
void drawDanceExtras(int ox, int oy) {
  unsigned long m = millis();
  uint8_t style = (m / 2400) % 6;
  bool beat = (m / 300) % 2;
  int ly = 0, ry = 0;                       // hand height relative to the shoulder
  switch (style) {
    case 0: ly = ry = beat ? -12 : 8; break;                  // both hands up
    case 1: ly = beat ? -13 : 9; ry = beat ? 9 : -13; break;  // disco
    case 2: ly = (int)(sinf(m / 120.0f) * 11); ry = -ly; break; // wave
    case 3: ly = ry = -13; break;                             // jump
    case 4: ly = ry = 6; break;                               // side shuffle
    default: ly = beat ? -9 : 0; ry = beat ? 0 : -9; break;   // robot
  }
  int sy = 32 + oy;
  int lx = 24 + ox, rx = 103 + ox;
  display.drawLine(lx, sy, lx - 11, sy + ly, SH110X_WHITE);
  display.drawLine(rx, sy, rx + 11, sy + ry, SH110X_WHITE);
  display.fillCircle(lx - 11, sy + ly, 2, SH110X_WHITE);
  display.fillCircle(rx + 11, sy + ry, 2, SH110X_WHITE);
  int step = beat ? 3 : -3;
  display.fillRoundRect(43 + ox + step, 51 + oy, 12, 4, 2, SH110X_WHITE);
  display.fillRoundRect(73 + ox - step, 51 + oy, 12, 4, 2, SH110X_WHITE);
  for (int i = 0; i < 3; i++) {             // equalizer bars
    int bh = 3 + (int)(fabsf(sinf(m / (110.0f + i * 37) + i)) * 11);
    display.fillRect(1 + i * 4, 63 - bh, 3, bh, SH110X_WHITE);
    display.fillRect(116 + i * 4, 63 - bh, 3, bh, SH110X_WHITE);
  }
}

// Distinct little character silhouettes for the current emotion (monochrome SH1106).
// These are layered around the selected persona body without changing the MPU axis mapping.
void drawEmotionCharacter(int ox, int oy, float t) {
  const int cx = 64 + ox, top = 8 + oy;
  switch (mood) {
    case M_HAPPY: // cheerful bunny-like ears + sparkles
      display.drawRoundRect(cx - 19, top - 7, 8, 17, 4, SH110X_WHITE);
      display.drawRoundRect(cx + 11, top - 7, 8, 17, 4, SH110X_WHITE);
      if (((millis()/220) & 1) == 0) { display.drawPixel(8, 19, SH110X_WHITE); display.drawPixel(119, 17, SH110X_WHITE); }
      break;
    case M_SAD: // little rain-cloud crest
    case M_CRY:
      display.drawCircle(cx - 8, top - 1, 6, SH110X_WHITE);
      display.drawCircle(cx, top - 5, 8, SH110X_WHITE);
      display.drawCircle(cx + 9, top - 1, 6, SH110X_WHITE);
      display.drawFastHLine(cx - 13, top + 4, 26, SH110X_WHITE);
      if (((millis()/260)&1)==0) { display.drawPixel(cx-8, 58, SH110X_WHITE); display.drawPixel(cx+9, 60, SH110X_WHITE); }
      break;
    case M_ANGRY: // horns and vibrating anger marks
      display.fillTriangle(cx - 22, top + 8, cx - 17, top - 8, cx - 9, top + 8, SH110X_WHITE);
      display.fillTriangle(cx + 22, top + 8, cx + 17, top - 8, cx + 9, top + 8, SH110X_WHITE);
      display.drawLine(7, 11, 13, 6, SH110X_WHITE); display.drawLine(115, 7, 121, 12, SH110X_WHITE);
      break;
    case M_SLEEPY: // night cap
      display.drawLine(cx - 18, top + 2, cx - 4, top - 12, SH110X_WHITE);
      display.drawLine(cx - 4, top - 12, cx + 15, top - 8, SH110X_WHITE);
      display.drawLine(cx + 15, top - 8, cx + 20, top + 2, SH110X_WHITE);
      display.drawCircle(cx + 16, top - 9, 3, SH110X_WHITE);
      break;
    case M_LOVE: case M_ILY: // heart antenna
      drawHeart(cx, top - 5 + (int)(sinf(t*3.0f)*2), 4);
      display.drawLine(cx, top + 1, cx, top + 8, SH110X_WHITE);
      break;
    case M_SCARED: // trembling ghost hood / pointed outline
      display.drawLine(cx - 21, top + 5, cx - 16, top - 7, SH110X_WHITE);
      display.drawLine(cx - 16, top - 7, cx, top - 13, SH110X_WHITE);
      display.drawLine(cx, top - 13, cx + 16, top - 7, SH110X_WHITE);
      display.drawLine(cx + 16, top - 7, cx + 21, top + 5, SH110X_WHITE);
      if (((millis()/100)&1)==0) display.drawPixel(cx-27, top+10, SH110X_WHITE); else display.drawPixel(cx+27, top+10, SH110X_WHITE);
      break;
    case M_DANCE: // raised waving arms
      display.drawLine(cx - 28, 36 + oy, cx - 39, 18 + oy + (int)(sinf(t*8)*4), SH110X_WHITE);
      display.drawLine(cx + 28, 36 + oy, cx + 39, 18 + oy - (int)(sinf(t*8)*4), SH110X_WHITE);
      display.fillCircle(cx - 39, 18 + oy + (int)(sinf(t*8)*4), 2, SH110X_WHITE);
      display.fillCircle(cx + 39, 18 + oy - (int)(sinf(t*8)*4), 2, SH110X_WHITE);
      break;
    case M_SURPRISED:
      display.drawCircle(cx - 26, top + 5, 3, SH110X_WHITE); display.drawCircle(cx + 26, top + 5, 3, SH110X_WHITE);
      break;
    default: break;
  }
}

void drawBuddy() {
  float t = millis() / 1000.0f * PERSONA.speed;
  int ox = 0, oy = 0;

  switch (mood) {
    case M_DANCE:
      switch ((millis() / 2400) % 6) {
        case 0:  oy = -(int)(fabsf(sinf(t * 6.0f)) * 4); break;                             // bounce
        case 1:  ox = (int)(sinf(t * 6.0f) * 7); oy = -(int)(fabsf(sinf(t * 6.0f)) * 3); break; // disco
        case 2:  ox = (int)(sinf(t * 4.0f) * 6); oy = (int)(cosf(t * 8.0f) * 2); break;     // wave
        case 3:  oy = -(int)(fabsf(sinf(t * 5.0f)) * 8); break;                             // jump
        case 4:  ox = ((millis() / 300) % 4 < 2) ? -8 : 8; break;                           // shuffle
        default: ox = (((int)(millis() / 250) % 4) - 1) * 3; oy = (millis() / 250) % 2 ? -3 : 0; break; // robot
      }
      oy -= (int)noteKick / 2;                                  // bounce on every song note
      break;
    case M_SCARED:    ox = random(-2, 3); oy = random(-1, 2); break;
    case M_SLEEPY:    oy = 2 + (int)(sinf(t * 1.3f) * 1.5f); break;
    case M_DIZZY:     ox = (int)(sinf(t * 9.0f) * 3); oy = (int)(cosf(t * 7.0f) * 2); break;
    case M_ANGRY:     ox = random(-1, 2); break;
    case M_SURPRISED: oy = -2; break;
    case M_SAD:       oy = 2 + (int)sinf(t * 1.5f); break;
    case M_BORED:     oy = 1; break;
    case M_ILY:       oy = (int)(sinf(t * 8.0f) * 2) - (int)noteKick; break;      // heartbeat
    case M_SILLY:     ox = (int)(sinf(t * 5.0f) * 3); oy = (int)(cosf(t * 5.0f) * 1.5f); break;
    case M_CRY:       ox = random(-1, 2); oy = 2 + (int)(sinf(t * 7.0f)); break;   // sobbing
    case M_SHY:       ox = -2; oy = 1; break;
    default:          oy = (int)(sinf(t * 2.4f) * 2) - (int)noteKick; break;
  }
  noteKick *= 0.7f;
  faceLift += (liftT - faceLift) * 0.3f;                          // slide up smoothly when a bubble shows
  oy += (int)faceLift;
  if (millis() < shiverUntil) ox += random(-1, 2);                // shiver after a bump / sneeze
  ox += (int)constrain(tiltX * 4.0f, -3.0f, 3.0f);
  oy += (int)constrain(tiltY * 3.0f, -2.0f, 2.0f);
  ox += FACE_X_SHIFT;
  oy += FACE_Y_SHIFT;

  if (characterStyle == 1) {
    display.drawCircle(64 + ox, 29 + oy, 24, SH110X_WHITE);
    display.drawFastHLine(41 + ox, 30 + oy, 47, SH110X_WHITE);
    for (int k = 0; k < 4; k++) display.drawCircle(45 + ox + k * 13, 49 + oy, 5, SH110X_WHITE);
  } else {
    display.drawRoundRect(24 + ox, 9 + oy, 80, 41, 14, SH110X_WHITE);
    if (characterStyle == 2) {
      display.drawRoundRect(18 + ox, 23 + oy, 8, 13, 3, SH110X_WHITE);
      display.drawRoundRect(102 + ox, 23 + oy, 8, 13, 3, SH110X_WHITE);
      display.drawLine(55 + ox, 9 + oy, 51 + ox, 3 + oy, SH110X_WHITE);
      display.drawLine(73 + ox, 9 + oy, 77 + ox, 3 + oy, SH110X_WHITE);
      display.fillCircle(51 + ox, 3 + oy, 2, SH110X_WHITE);
      display.fillCircle(77 + ox, 3 + oy, 2, SH110X_WHITE);
    } else if (characterStyle == 3) {
      // Friendly feminine robot styling: soft side fringe and a small bow.
      display.drawLine(31 + ox, 17 + oy, 43 + ox, 8 + oy, SH110X_WHITE);
      display.drawLine(43 + ox, 8 + oy, 56 + ox, 12 + oy, SH110X_WHITE);
      display.drawLine(29 + ox, 18 + oy, 40 + ox, 9 + oy, SH110X_WHITE);
      display.drawLine(40 + ox, 9 + oy, 52 + ox, 13 + oy, SH110X_WHITE);
      display.drawCircle(91 + ox, 8 + oy, 4, SH110X_WHITE);
      display.drawCircle(99 + ox, 8 + oy, 4, SH110X_WHITE);
      display.fillCircle(95 + ox, 8 + oy, 2, SH110X_WHITE);
    }
  }

  drawEmotionCharacter(ox, oy, t);

  float sway = sinf(t * 3.0f) * (mood == M_DANCE ? 5 : 2);
  int tipX = 64 + ox + (int)sway;
  int tipY = 3 + oy;
  display.drawLine(64 + ox, 9 + oy, tipX, tipY + 2, SH110X_WHITE);
  bool led = (WiFi.status() == WL_CONNECTED) && (((millis() / 500) % 2) == 0);
  if (led) display.fillCircle(tipX, tipY, 2, SH110X_WHITE);
  else     display.drawCircle(tipX, tipY, 2, SH110X_WHITE);

  int cy = 26 + oy;
  drawEye(45 + ox, cy, true);
  drawEye(83 + ox, cy, false);
  if (mood == M_COOL) {
    display.drawLine(55 + ox, cy - 4, 73 + ox, cy - 4, SH110X_WHITE);
    display.drawLine(35 + ox, cy - 4, 26 + ox, cy - 4, SH110X_WHITE);
    display.drawLine(93 + ox, cy - 4, 102 + ox, cy - 4, SH110X_WHITE);
  }

  drawMouth(64 + ox, 40 + oy);
  drawExtras(ox, oy, t);
  if (mood == M_DANCE) drawDanceExtras(ox, oy);

  for (int i = 0; i < 10; i++)
    if (hearts[i].on)
      display.drawBitmap((int)hearts[i].x, (int)hearts[i].y, HEART7, 7, 6, SH110X_WHITE);
}

// ======================= DRAWING: BIG TEXT, BUBBLE, HOLD BAR =======================

// messages you send: whole screen, biggest size that fits, typewriter + blips
void drawBigCard() {
  unsigned long now = millis();
  unsigned long el = now - bigStart;
  int page = (int)(el / BIG_PAGE_MS);
  if (page >= bigPages) page = bigPages - 1;
  unsigned long pageEl = el - (unsigned long)page * BIG_PAGE_MS;
  unsigned long chMs = (bigSize == 1) ? 22 : 45;            // typewriter speed
  int rev = (int)(pageEl / chMs);

  int first = page * bigRows;
  int cnt = bigN - first;
  if (cnt > bigRows) cnt = bigRows;
  if (cnt < 1) return;

  display.drawRoundRect(0, 0, 128, 64, 6, SH110X_WHITE);
  int lh = (bigSize == 3) ? 24 : (bigSize == 2 ? 16 : 9);
  int top = (64 - cnt * lh) / 2;
  if (bigSize == 1) top += 1;
  display.setTextSize(bigSize);
  display.setTextColor(SH110X_WHITE);

  int left = rev;
  for (int r = 0; r < cnt; r++) {
    const char* ln = bigLines[first + r];
    int L = strlen(ln);
    int show = (left < L) ? left : L;
    if (show < 0) show = 0;
    left -= L;
    int x = (128 - L * 6 * bigSize) / 2;
    display.setCursor(x, top + r * lh);
    for (int k = 0; k < show; k++) display.write(ln[k]);
  }

  if (bigPages > 1) {                                       // page dots
    for (int i = 0; i < bigPages; i++) {
      int dx = 64 - bigPages * 3 + i * 6;
      if (i == page) display.fillCircle(dx, 61, 1, SH110X_WHITE);
      else display.drawPixel(dx, 61, SH110X_WHITE);
    }
  }

  int key = page * 1000 + rev;                              // typing blips, in sync with the letters
  if (key != bigLastRev) {
    bigLastRev = key;
    if (rev > 0 && soundOn && !songActive && sndCnt == 0 && !notePlaying && rev <= 120)
      sndPushRaw(900 + ((rev * 7) % 6) * 120, 0, 14, 0);
  }
}

// Full-screen message view for clock/weather/other information pages.
// This prevents pet/status messages from being drawn over page content.
void drawOverlayMessage() {
  display.drawRoundRect(1, 1, 126, 62, 7, SH110X_WHITE);
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  drawCentered("BUDDY SAYS", 9, 1);
  display.drawLine(12, 21, 116, 21, SH110X_WHITE);

  char lines[2][23];
  int n = wrapText(msgBuf, 20, lines, 2);
  if (n < 1) n = 1;

  if (n == 1 && strlen(lines[0]) <= 16) {
    display.setTextSize(2);
    drawCentered(lines[0], 32, 2);
  } else {
    display.setTextSize(1);
    int top = (n == 1) ? 31 : 27;
    for (int i = 0; i < n; i++) drawCentered(lines[i], top + i * 11, 1);
  }
  display.setTextColor(SH110X_WHITE);
}

// speech bubble: size 2 for short messages, 2 lines for long ones; the face slides up to make room
void drawBubble() {
  int len = strlen(msgBuf);
  display.setTextColor(SH110X_BLACK);
  if (len <= 10) {
    display.fillRoundRect(1, 46, 126, 17, 6, SH110X_WHITE);
    display.setTextSize(2);
    display.setCursor((128 - len * 12) / 2, 48);
    display.print(msgBuf);
    liftNext = -7;
  } else if (len <= 20) {
    display.fillRoundRect(1, 51, 126, 12, 5, SH110X_WHITE);
    display.setTextSize(1);
    display.setCursor((128 - len * 6) / 2, 54);
    display.print(msgBuf);
    liftNext = -2;
  } else {
    char ln[2][23];
    int n = wrapText(msgBuf, 20, ln, 2);
    display.fillRoundRect(1, 41, 126, 22, 6, SH110X_WHITE);
    display.setTextSize(1);
    for (int i = 0; i < n; i++) {
      display.setCursor((128 - (int)strlen(ln[i]) * 6) / 2, 44 + i * 9);
      display.print(ln[i]);
    }
    liftNext = -9;
  }
  display.setTextColor(SH110X_WHITE);
}

void drawStatusBar() {
  display.setTextSize(1);
  if (msgActive() && msgScreen == screenMode && screenMode == SCR_BUDDY) {
    drawBubble();
    return;
  }
  int x0 = 64 - (SCR_COUNT * 8) / 2 + 4;               // page dots
  for (int i = 0; i < SCR_COUNT; i++) {
    if (i == screenMode) display.fillCircle(x0 + i * 8, 61, 1, SH110X_WHITE);
    else display.drawPixel(x0 + i * 8, 61, SH110X_WHITE);
  }
}

// progress bar while holding the touch sensor: 1 s = PERSONA, 2.5 s = SOUND ON/OFF
void drawHoldBar() {
  if (!touchDown || longHandled) return;
  if (remAlertActive || screenMode == SCR_STOPWATCH || screenMode == SCR_DRIVE) return;
  unsigned long held = millis() - touchStart;
  if (held < 450) return;
  display.fillRect(0, 50, 128, 14, SH110X_BLACK);
  display.drawRect(0, 50, 128, 14, SH110X_WHITE);
  const char* lab;
  if (held >= 2500) lab = soundOn ? "RELEASE: SOUND OFF" : "RELEASE: SOUND ON";
  else if (held >= 900) lab = screenMode == SCR_BUDDY ? "RELEASE: PERSONA" : (screenMode == SCR_FOCUS ? "RELEASE: RESET" : "KEEP HOLDING...");
  else lab = "KEEP HOLDING...";
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  drawCentered(lab, 52, 1);
  int w = (int)(held > 2500 ? 124 : (held * 124UL) / 2500UL);
  display.fillRect(2, 60, w, 2, SH110X_WHITE);
  display.drawPixel(2 + (900 * 124) / 2500, 59, SH110X_WHITE);   // marker for the persona step
}

// ======================= DRAWING: INFO SCREENS =======================

void drawClock() {
  struct tm ti;
  if (!getTime(ti)) {
    drawCentered("SYNCING TIME...", 24, 1);
    drawCentered("or open dashboard", 36, 1);
    return;
  }
  static const char* days[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
  static const char* mons[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

  drawCentered(days[ti.tm_wday], 3, 1);

  int hh = ti.tm_hour;
  const char* ap = "";
  if (!use24h) { ap = hh < 12 ? "AM" : "PM"; hh %= 12; if (hh == 0) hh = 12; }

  char hm[6];
  sprintf(hm, "%02d%c%02d", hh, (ti.tm_sec % 2 == 0) ? ':' : ' ', ti.tm_min);
  display.setTextSize(3);
  display.setCursor(6, 14);
  display.print(hm);

  if (!use24h) {
    display.setTextSize(1);
    display.setCursor(104, 12);
    display.print(ap);
  }

  char ss[4];
  sprintf(ss, "%02d", ti.tm_sec);
  display.setTextSize(2);
  display.setCursor(100, 21);
  display.print(ss);

  display.drawRect(4, 41, 120, 4, SH110X_WHITE);
  display.fillRect(4, 41, (ti.tm_sec * 120) / 59, 4, SH110X_WHITE);

  char dt[16];
  sprintf(dt, "%02d %s %d", ti.tm_mday, mons[ti.tm_mon], ti.tm_year + 1900);
  drawCentered(dt, 46, 1);
}

void drawFocusTimer() {
  drawCentered("FOCUS MODE", 2, 1);

  unsigned long rem = timerRemainingMs();
  unsigned long totalS = (rem + 999) / 1000;
  int mm = totalS / 60;
  int ss = totalS % 60;

  bool flash = timerFinished && ((millis() / 500) % 2);
  if (flash) {
    display.fillRect(0, 11, 128, 27, SH110X_WHITE);
    display.setTextColor(SH110X_BLACK);
  }
  char b[8];
  sprintf(b, "%02d:%02d", mm, ss);
  display.setTextSize(3);
  display.setCursor(19, 13);
  display.print(b);
  display.setTextColor(SH110X_WHITE);

  const char* hint;
  if (timerFinished) hint = "FOCUS COMPLETE! :D";
  else if (timerRunning) hint = "STAY FOCUSED!";
  else if (timerDuration < timerTotal) hint = "PAUSED - TAP";
  else hint = "TAP TO START";
  drawCentered(hint, 39, 1);
  if (!timerRunning && !timerFinished) drawCentered("TILT: +/-1m  UP/DN: 5m", 57, 1);

  float prog = 0;
  if (timerFinished) prog = 1;
  else if (timerTotal > 0) prog = 1.0f - (float)totalS / (float)timerTotal;
  prog = constrain(prog, 0.0f, 1.0f);
  display.drawRect(6, 47, 116, 7, SH110X_WHITE);
  display.fillRect(8, 49, (int)(112 * prog), 3, SH110X_WHITE);
}

void drawStopwatch() {
  drawCentered("STOPWATCH", 2, 1);
  unsigned long e = swElapsed();
  unsigned long totalS = e / 1000;
  char b[12];
  if (totalS >= 3600) {
    sprintf(b, "%lu:%02lu:%02lu", totalS / 3600, (totalS / 60) % 60, totalS % 60);
    drawCentered(b, 16, 2);
  } else {
    sprintf(b, "%02lu:%02lu", totalS / 60, totalS % 60);
    display.setTextSize(3);
    display.setCursor(8, 14);
    display.print(b);
    display.setTextSize(2);
    display.setCursor(100, 21);
    display.print('.');
    display.print((int)((e / 100) % 10));
  }
  const char* hint = swRunning ? "TAP = STOP" : (e > 0 ? "TAP=GO  HOLD=RESET" : "TAP TO START");
  drawCentered(hint, 42, 1);
  if (swRunning) {
    int p = (millis() / 100) % 20;
    display.fillRect(4 + p * 6, 51, 6, 2, SH110X_WHITE);
  }
}

void drawCloud(int x, int y) {
  display.fillCircle(x + 9, y + 16, 6, SH110X_WHITE);
  display.fillCircle(x + 19, y + 11, 9, SH110X_WHITE);
  display.fillCircle(x + 29, y + 16, 6, SH110X_WHITE);
  display.fillRect(x + 9, y + 16, 21, 6, SH110X_WHITE);
}

void drawWeatherIcon(int x, int y, uint8_t kind) {
  float t = millis() / 1000.0f;
  unsigned long m = millis();
  switch (kind) {
    case W_CLEAR:
      display.fillCircle(x + 18, y + 18, 8, SH110X_WHITE);
      for (int i = 0; i < 8; i++) {
        float a = i * 0.7854f + t * 0.8f;
        display.drawLine(x + 18 + (int)(cosf(a) * 12), y + 18 + (int)(sinf(a) * 12),
                         x + 18 + (int)(cosf(a) * 16), y + 18 + (int)(sinf(a) * 16), SH110X_WHITE);
      }
      break;
    case W_MOON:
      display.fillCircle(x + 16, y + 18, 11, SH110X_WHITE);
      display.fillCircle(x + 22, y + 14, 10, SH110X_BLACK);
      if ((m / 500) % 2) display.drawPixel(x + 28, y + 8, SH110X_WHITE);
      else display.drawPixel(x + 30, y + 22, SH110X_WHITE);
      display.drawPixel(x + 8, y + 6, SH110X_WHITE);
      break;
    case W_CLOUD:
      drawCloud(x, y + 6);
      break;
    case W_RAIN:
      drawCloud(x, y);
      for (int i = 0; i < 4; i++) {
        int dx = x + 8 + i * 7;
        int dy = y + 25 + ((m / 90 + i * 3) % 10);
        display.drawLine(dx, dy, dx - 2, dy + 3, SH110X_WHITE);
      }
      break;
    case W_SNOW:
      drawCloud(x, y);
      for (int i = 0; i < 4; i++) {
        int dx = x + 8 + i * 7 + (int)(sinf(t * 3 + i) * 2);
        int dy = y + 25 + ((m / 130 + i * 3) % 10);
        display.drawPixel(dx, dy, SH110X_WHITE);
        display.drawPixel(dx + 1, dy, SH110X_WHITE);
        display.drawPixel(dx, dy + 1, SH110X_WHITE);
      }
      break;
    case W_STORM:
      drawCloud(x, y);
      if ((m / 300) % 3 != 0) {
        display.drawLine(x + 21, y + 22, x + 15, y + 30, SH110X_WHITE);
        display.drawLine(x + 22, y + 22, x + 16, y + 30, SH110X_WHITE);
        display.drawLine(x + 15, y + 30, x + 21, y + 30, SH110X_WHITE);
        display.drawLine(x + 21, y + 30, x + 16, y + 38, SH110X_WHITE);
        display.drawLine(x + 22, y + 30, x + 17, y + 38, SH110X_WHITE);
      }
      break;
    case W_FOG:
      for (int i = 0; i < 4; i++) {
        int yy = y + 8 + i * 7;
        int off = (int)(sinf(t * 2 + i) * 3);
        display.drawLine(x + 2 + off, yy, x + 34 + off, yy, SH110X_WHITE);
      }
      break;
  }
}

void drawMiniIcon(int cx, int cy, uint8_t kind) {
  unsigned long m = millis();
  switch (kind) {
    case W_CLEAR:
      display.fillCircle(cx, cy, 4, SH110X_WHITE);
      for (int i = 0; i < 8; i++) {
        float a = i * 0.7854f;
        display.drawLine(cx + (int)(cosf(a) * 6), cy + (int)(sinf(a) * 6),
                         cx + (int)(cosf(a) * 8), cy + (int)(sinf(a) * 8), SH110X_WHITE);
      }
      break;
    case W_FOG:
      for (int i = 0; i < 3; i++) display.drawLine(cx - 8, cy - 4 + i * 4, cx + 8, cy - 4 + i * 4, SH110X_WHITE);
      break;
    default: {
      int cyy = (kind == W_CLOUD) ? cy : cy - 4;
      display.fillCircle(cx - 5, cyy + 1, 3, SH110X_WHITE);
      display.fillCircle(cx, cyy - 2, 4, SH110X_WHITE);
      display.fillCircle(cx + 5, cyy + 1, 3, SH110X_WHITE);
      display.fillRect(cx - 5, cyy + 1, 11, 3, SH110X_WHITE);
      if (kind == W_RAIN || kind == W_STORM) {
        for (int i = 0; i < 3; i++) {
          int dy = cy + 3 + ((m / 120 + i * 2) % 5);
          display.drawLine(cx - 5 + i * 5, dy, cx - 6 + i * 5, dy + 2, SH110X_WHITE);
        }
      } else if (kind == W_SNOW) {
        for (int i = 0; i < 3; i++) display.drawPixel(cx - 5 + i * 5, cy + 4 + ((m / 200 + i) % 4), SH110X_WHITE);
      }
    }
  }
}

void drawWeather() {
  char title[28];
  sprintf(title, "%s WEATHER", wxName);
  drawCentered(title, 2, 1);

  if (!wxValid) {
    drawCentered(WiFi.status() != WL_CONNECTED ? "NO INTERNET" : (wxErr[0] ? wxErr : "FETCHING..."), 28, 1);
    int p = (millis() / 150) % 12;
    display.drawCircle(64, 42, 4, SH110X_WHITE);
    display.fillCircle(64 + (int)(cosf(p * 0.5236f) * 4), 42 + (int)(sinf(p * 0.5236f) * 4), 1, SH110X_WHITE);
    return;
  }

  uint8_t k = wxKind(wxCode);
  if (k == W_CLEAR && !wxIsDay) k = W_MOON;
  drawWeatherIcon(4, 14, k);

  char tb[8];
  sprintf(tb, "%dC", (int)lroundf(wxTemp));
  display.setTextSize(3);
  display.setCursor(50, 13);
  display.print(tb);

  display.setTextSize(1);
  display.setCursor(50, 38);
  display.print(wxText(wxCode));

  char ib[18];
  switch ((millis() / 2500) % 4) {
    case 0:  sprintf(ib, "Humidity %d%%", wxHum); break;
    case 1:  sprintf(ib, "Feels %dC", (int)lroundf(wxFeels)); break;
    case 2:  sprintf(ib, "Wind %d km/h", (int)lroundf(wxWind)); break;
    default: sprintf(ib, "Rain %d%%", dRain[0]); break;
  }
  display.setCursor(50, 46);
  display.print(ib);
}

void drawForecast() {
  if (!wxValid) {
    drawCentered("FORECAST", 2, 1);
    drawCentered("NO DATA YET", 28, 1);
    return;
  }
  char a[8], b[8], line[28];
  fmtHM(sunriseS, a);
  fmtHM(sunsetS, b);
  sprintf(line, "SUN %s  SET %s", a, b);
  drawCentered(line, 2, 1);

  struct tm ti;
  bool ok = getTime(ti);
  for (int i = 0; i < 3; i++) {
    int cx = i * 43 + 21;
    const char* d = (i == 0) ? "TODAY" : (ok ? DAYS3[(ti.tm_wday + i) % 7] : "NEXT");
    int w = strlen(d) * 6;
    display.setCursor(cx - w / 2, 13);
    display.print(d);
    drawMiniIcon(cx, 28, wxKind(dCode[i]));
    char t[10];
    sprintf(t, "%d/%d", (int)lroundf(dMax[i]), (int)lroundf(dMin[i]));
    display.setCursor(cx - (int)strlen(t) * 3, 38);
    display.print(t);
    char r[8];
    sprintf(r, "%d%%", dRain[i]);
    display.setCursor(cx - (int)strlen(r) * 3, 46);
    display.print(r);
    if (i < 2) display.drawLine(i * 43 + 42, 14, i * 43 + 42, 52, SH110X_WHITE);
  }
}

void drawWorld() {
  drawCentered("WORLD CLOCK", 0, 1);
  time_t t = time(nullptr);
  if (t < 100000) {
    drawCentered("SYNCING TIME...", 28, 1);
    return;
  }
  struct tm lt;
  localtime_r(&t, &lt);

  for (int r = 0; r < 3; r++) {
    int y = 9 + r * 15;
    struct tm zm;
    const char* name;
    if (r == 0) { zm = lt; name = "LOCAL"; }
    else {
      time_t zt = t + (time_t)zoneOff[r - 1] * 60;
      gmtime_r(&zt, &zm);
      name = zoneName[r - 1];
    }
    display.setTextSize(1);
    display.setCursor(2, y);
    display.print(name);

    int dd = zm.tm_wday - lt.tm_wday;
    if (dd > 3) dd -= 7;
    if (dd < -3) dd += 7;
    if (r > 0 && dd != 0) {
      display.setCursor(2, y + 8);
      display.print(dd > 0 ? "+1 day" : "-1 day");
    }

    char tb[10];
    fmtTime(zm.tm_hour, zm.tm_min, tb);
    display.setTextSize(2);
    display.setCursor(58, y);
    display.print(tb);

    bool open = (zm.tm_wday >= 1 && zm.tm_wday <= 5 && zm.tm_hour >= 9 && zm.tm_hour < 18);
    if (r > 0) {
      if (open) display.fillCircle(123, y + 7, 3, SH110X_WHITE);
      else display.drawCircle(123, y + 7, 3, SH110X_WHITE);
    }
  }
}

void drawReminders() {
  struct tm ti;
  if (!getTime(ti)) {
    drawCentered("SYNCING TIME...", 28, 1);
    return;
  }
  int idx[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
  int mins[8] = {99999, 99999, 99999, 99999, 99999, 99999, 99999, 99999};
  for (int i = 0; i < 8; i++) {
    if ((rems[i].flags & 0x81) != 0x81) continue;
    int t = nextInMinutes(i, ti.tm_wday, ti.tm_hour, ti.tm_min);
    for (int s = 0; s < 8; s++) {
      if (t < mins[s]) {
        for (int q = 7; q > s; q--) { mins[q] = mins[q - 1]; idx[q] = idx[q - 1]; }
        mins[s] = t;
        idx[s] = i;
        break;
      }
    }
  }
  if (idx[0] < 0) {
    drawCentered("NO REMINDERS", 16, 1);
    drawCentered("Add from your phone", 30, 1);
    drawCentered("or Telegram /remind", 40, 1);
    return;
  }
  char b[28];
  int t0 = mins[0];
  if (t0 >= 1440) sprintf(b, "NEXT IN %dd %dh", t0 / 1440, (t0 % 1440) / 60);
  else if (t0 >= 60) sprintf(b, "NEXT IN %dh %dm", t0 / 60, t0 % 60);
  else sprintf(b, "NEXT IN %d MIN", t0);
  drawCentered(b, 2, 1);

  display.setTextSize(1);
  int count = 0;
  while (count < 8 && idx[count] >= 0) count++;
  if (remPage * 3 >= count) remPage = 0;
  for (int r = 0; r < 3; r++) {
    int k = remPage * 3 + r;
    if (k >= count) break;
    char tb[8], row[32];
    fmtTime(rems[idx[k]].hour, rems[idx[k]].min, tb);
    snprintf(row, sizeof(row), "%s %s", tb, rems[idx[k]].text);
    row[21] = 0;
    display.setCursor(0, 15 + r * 12);
    display.print(row);
  }
}

void drawReminderAlert() {
  bool f = (millis() / 400) % 2;
  if (f) {
    display.fillRect(0, 0, 128, 13, SH110X_WHITE);
    display.setTextColor(SH110X_BLACK);
  } else {
    display.drawRect(0, 0, 128, 13, SH110X_WHITE);
  }
  drawCentered("! REMINDER !", 3, 1);
  display.setTextColor(SH110X_WHITE);
  int len = strlen(remText);
  uint8_t sz = (len * 12 <= 124) ? 2 : 1;
  drawCentered(remText, sz == 2 ? 24 : 28, sz);
  drawCentered("TAP=OK 2xTAP=SNOOZE", 54, 1);
}

void drawSensors() {
  char b[20];
  display.setTextSize(1);

  if (sensorBig) {
    drawCentered("LEVEL", 1, 1);
    display.drawRoundRect(16, 13, 96, 40, 19, SH110X_WHITE);
    display.drawCircle(64, 33, 15, SH110X_WHITE);
    display.drawFastHLine(43, 33, 42, SH110X_WHITE);
    display.drawFastVLine(64, 12, 42, SH110X_WHITE);
    float x = constrain(tiltX * 54.0f, -37.0f, 37.0f);
    float y = constrain(tiltY * 54.0f, -12.0f, 12.0f);
    int bx = 64 + (int)x, by = 33 + (int)y;
    display.fillCircle(bx, by, 5, SH110X_WHITE);
    bool levelZero = fabsf(tiltX) < 0.035f && fabsf(tiltY) < 0.035f;
    drawCentered(levelZero ? "LEVEL 0  |  FLAT" : "TILT", 56, 1);
    return;
  }

  sprintf(b, "Pets  %u", pets);
  display.setCursor(2, 4);  display.print(b);
  sprintf(b, "Shake %u", shakes);
  display.setCursor(2, 14); display.print(b);
  sprintf(b, "Focus %u", focusSessions);
  display.setCursor(2, 24); display.print(b);
  if (mpuOk) sprintf(b, "Temp  %dC", (int)(mpuTemp + 0.5f));
  else strcpy(b, "MPU: none");
  display.setCursor(2, 34); display.print(b);
  sprintf(b, "Heap  %uK", (unsigned)(ESP.getFreeHeap() / 1024));
  display.setCursor(2, 44); display.print(b);

  display.drawCircle(98, 28, 22, SH110X_WHITE);
  display.drawCircle(98, 28, 8, SH110X_WHITE);
  display.drawLine(80, 28, 116, 28, SH110X_WHITE);
  display.drawLine(98, 10, 98, 46, SH110X_WHITE);

  float bx = tiltX * 16.0f, by = tiltY * 16.0f;
  float len = sqrtf(bx * bx + by * by);
  if (len > 16.0f) { bx *= 16.0f / len; by *= 16.0f / len; }
  int px = 98 + (int)bx, py = 28 + (int)by;
  if (mpuOk && len < 2.5f) {
    display.fillCircle(px, py, 5, SH110X_WHITE);
  } else {
    display.fillCircle(px, py, 5, SH110X_BLACK);
    display.drawCircle(px, py, 5, SH110X_WHITE);
    display.drawPixel(px, py, SH110X_WHITE);
  }
}

void drawBuddySelect() {
  drawCentered("CHOOSE BUDDY", 1, 1);
  display.drawRoundRect(7, 13, 114, 37, 6, SH110X_WHITE);
  drawCentered(PERSONAS[buddyPreview].name, 20, 2);
  drawCentered("< TILT TO CHANGE >", 40, 1);
  drawCentered("TAP = SELECT", 55, 1);
}

void drawNetwork() {
  display.setTextSize(1);
  if (apMode && WiFi.status() != WL_CONNECTED) {
    drawCentered("WIFI SETUP MODE", 2, 1);
    display.setCursor(2, 14); display.print("1 Join WiFi:");
    display.setCursor(14, 23); display.print(AP_NAME);
    display.setCursor(2, 32); display.print("2 Password:");
    display.setCursor(14, 41); display.print(AP_PASS);
    display.setCursor(2, 47); display.print("3 Open 192.168.4.1");
    return;
  }
  drawCentered("NETWORK", 2, 1);
  if (WiFi.status() == WL_CONNECTED) {
    char b[32];
    String s = WiFi.SSID();
    sprintf(b, "SSID %.15s", s.c_str());
    display.setCursor(2, 12); display.print(b);
    display.setCursor(2, 21); display.print("IP "); display.print(WiFi.localIP());
    display.setCursor(2, 30); display.print(HOSTNAME); display.print(".local");
    sprintf(b, "Signal %d dBm", (int)WiFi.RSSI());
    display.setCursor(2, 39); display.print(b);
    unsigned long up = millis() / 1000;
    const char* tg = tgToken[0] ? "ON" : "OFF";
    if (up >= 3600) sprintf(b, "Up %luh %lum TG:%s", up / 3600, (up / 60) % 60, tg);
    else sprintf(b, "Up %lum %lus TG:%s", up / 60, up % 60, tg);
    display.setCursor(2, 46); display.print(b);
  } else {
    drawCentered("CONNECTING...", 30, 1);
  }
}

void drawNameShow() {
  const NsDef& d = NS_DEFS[nsKind];
  unsigned long now = millis();
  unsigned long el = now - nsStart;
  float t = now / 1000.0f;
  noteKick *= 0.7f;
  int len = strlen(gfName);
  bool party = (nsKind == NS_BDAY || nsKind == NS_ANNIV);

  display.drawRoundRect(0, 0, 128, 64, 6, SH110X_WHITE);

  if (party) {                                       // confetti
    for (int i = 0; i < 16; i++) {
      int x = (i * 19 + 5) % 122 + 2;
      int y = (int)((now / (20 + (i % 4) * 8) + i * 13) % 70) - 5;
      if (y < 2 || y > 60) continue;
      if (i % 3 == 0) display.drawRect(x, y, 3, 3, SH110X_WHITE);
      else display.fillRect(x, y, 2, 2, SH110X_WHITE);
    }
  }

  display.setTextSize(1);                            // headline + dotted underline
  int tw = strlen(d.top) * 6;
  int tx = (128 - tw) / 2;
  display.setCursor(tx, 5);
  display.print(d.top);
  for (int x = tx + (int)((now / 150) % 2); x <= tx + tw; x += 2) display.drawPixel(x, 15, SH110X_WHITE);

  uint8_t sz = (len <= 6) ? 3 : (len <= 10 ? 2 : 1);
  int cw = 6 * sz, ch = 8 * sz;
  int x0 = (128 - len * cw) / 2;
  int baseY = 18 + (32 - ch) / 2;
  unsigned long typeMs = party ? 0 : (unsigned long)len * 130UL + 250UL;
  int shown = party ? len : (int)(el / 130UL);
  if (shown > len) shown = len;
  float amp = (nsKind == NS_MISS || nsKind == NS_SORRY) ? 1.0f : 2.2f;

  display.setTextSize(sz);                           // her name: every letter waves, all bounce on each note
  for (int i = 0; i < shown; i++) {
    int y = baseY + (int)(sinf(t * 7.0f + i * 0.7f) * amp) - (int)noteKick;
    if (i == shown - 1 && el < typeMs) y -= 3;       // newest letter pops up
    display.setCursor(x0 + i * cw, y);
    display.write(gfName[i]);
  }

  display.setTextSize(1);
  if (el >= typeMs) {
    int bw = strlen(d.bot) * 6;
    display.setCursor((128 - bw) / 2, 53);
    display.print(d.bot);
  }

  for (int i = 0; i < 10; i++)
    if (hearts[i].on)
      display.drawBitmap((int)hearts[i].x, (int)hearts[i].y, HEART7, 7, 6, SH110X_WHITE);
}

// ======================= RENDER =======================

void renderFrame() {
  updateBlink();
  updateGaze();
  updateHearts();
  liftT = liftNext;                       // where the face should slide to this frame
  liftNext = 0;
  mouthAmp *= 0.86f;                      // mouth closes smoothly after a note
  if (mood == M_LOVE && (animationFrame % 6 == 0)) spawnHeart();
  if (mood == M_ILY && (animationFrame % 3 == 0)) spawnHeart();
  if ((nsKind == NS_LOVE || nsKind == NS_ANNIV || nsKind == NS_KISS || nsKind == NS_HUG || nsKind == NS_MORNING) &&
      animationFrame % 4 == 0) spawnHeart();

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  if (remAlertActive) {
    drawReminderAlert();
  } else if (nsKind != NS_NONE) {
    drawNameShow();                       // her name + love show
  } else if (bigActive()) {
    drawBigCard();                        // your message, big and clear
  } else if (scareDir && screenMode == SCR_BUDDY) {
    drawScared();
  } else if (sceneOn() && screenMode == SCR_BUDDY && !msgActive()) {
    // A freshly selected animation temporarily overrides the always-on scene.
    // This priority prevents the default scene from masking new animations.
    drawScene();
  } else if (songActive && songId < 2) {
    scene = songId == 0 ? 14 : 13;
    drawScene();
  } else if (anthemShowing()) {
    drawAnthemShow();
  } else if (defaultAnimOn && screenMode == SCR_BUDDY && !msgActive()) {
    scene = defaultAnimScene;
    drawScene();                         // continuous default animation
  } else if (msgActive() && screenMode != SCR_BUDDY && msgScreen == screenMode) {
    drawOverlayMessage();                 // never draw a speech bubble over clock/info pages
  } else {
    switch (screenMode) {
      case SCR_BUDDY:     drawBuddy(); break;
      case SCR_CLOCK:     drawClock(); break;
      case SCR_FOCUS:     drawFocusTimer(); break;
      case SCR_WEATHER:   drawWeather(); break;
      case SCR_FORECAST:  drawForecast(); break;
      case SCR_WORLD:     drawWorld(); break;
      case SCR_REMIND:    drawReminders(); break;
      case SCR_STOPWATCH: drawStopwatch(); break;
      case SCR_SENSORS:   drawSensors(); break;
      case SCR_DRIVE:     drawDrive(); break;
      case SCR_MINI:      drawMini(); break;
      case SCR_BUDDY_SELECT: drawBuddySelect(); break;
      case SCR_GRAVITY: drawGameHub(); break;
    }
    if (screenMode != SCR_BUDDY && screenMode != SCR_GRAVITY) drawStatusBar();   // buddy screen = clean, centred face
  }
  if (!msgActive()) drawHoldBar();
  updateSound();                          // keep the sound timing tight around the slow display transfer
  display.display();
  updateSound();
}

// ======================= BOOT / WIFI =======================

void startupAnimation() {
  for (int i = 0; i <= 128; i += 6) {
    display.clearDisplay();
    display.drawRect(0, 0, 128, 64, SH110X_WHITE);
    display.fillRect(0, 0, i, 64, SH110X_WHITE);
    display.setTextColor(SH110X_BLACK);
    drawCentered("BUDDY", 18, 2);
    drawCentered("v4.3 LOVE", 38, 1);
    display.display();
    delay(15);
  }
  display.setTextColor(SH110X_WHITE);
  delay(250);
  display.clearDisplay();
  display.display();
  bootRow = 0;
}

void bootLog(const char* s) {
  if (bootRow >= 6) { display.clearDisplay(); bootRow = 0; }
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, bootRow * 9);
  display.print(s);
  display.display();
  bootRow++;
}

const char* curSsid() { return wifiSsid[0] ? wifiSsid : DEFAULT_SSID; }
const char* curPass() { return wifiSsid[0] ? wifiPass : DEFAULT_PASS; }

bool connectWiFi() {
  if (!curSsid()[0]) return false;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(curSsid(), curPass());
  // Non-blocking: let the robot start immediately; WiFi continues in background.
  return WiFi.status() == WL_CONNECTED;
}

void scanToCache() {
  int n = WiFi.scanNetworks(false, false);
  scanJson = "[";
  int cnt = 0;
  for (int i = 0; i < n && cnt < 20; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;
    if (cnt) scanJson += ",";
    scanJson += "\"";
    for (unsigned int k = 0; k < ssid.length(); k++) {
      char c = ssid[k];
      if (c == '"' || c == '\\') scanJson += '\\';
      if ((uint8_t)c >= 0x20) scanJson += c;
    }
    scanJson += "\"";
    cnt++;
  }
  scanJson += "]";
  WiFi.scanDelete();
}

void startSetupAP() {
  if (apMode) return;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  scanJson = "[]"; // Network scan runs only when requested from the web dashboard.

  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(true);
  IPAddress apIP(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(apIP, gateway, subnet);
  bool started = WiFi.softAP(AP_NAME, AP_PASS, 1, false, 4);
  if (!started) {
    delay(250);
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_AP_STA);
    started = WiFi.softAP(AP_NAME, AP_PASS, 1, false, 4);
  }
  if (!started) Serial.println("ERROR: Setup AP failed to start");
  dns.start(53, "*", apIP);
  apMode = started;
  if (curSsid()[0]) WiFi.begin(curSsid(), curPass()); // station connection continues silently
  Serial.print("Setup AP: ");
  Serial.println(WiFi.softAPIP());
}

void stopSetupAP() {
  if (!apMode) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apMode = false;
}

// ======================= GITHUB OTA =======================

String otaManifestURL() {
  return String("https://raw.githubusercontent.com/") +
    GITHUB_OWNER + "/" + GITHUB_REPO + "/" +
    GITHUB_BRANCH + "/firmware/version.json";
}

void otaScreen(const String& a, const String& b, const String& c) {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("3D BEE DESK BUDDY");
  display.drawLine(0, 11, 127, 11, SH110X_WHITE);
  display.setCursor(0, 19);
  display.println(a);
  if (b.length()) display.println(b);
  if (c.length()) display.println(c);
  display.display();
}

bool isNewerVersion(const String& remote, const String& local) {
  int r1 = 0, r2 = 0, r3 = 0;
  int l1 = 0, l2 = 0, l3 = 0;
  if (sscanf(remote.c_str(), "%d.%d.%d", &r1, &r2, &r3) != 3) return false;
  if (sscanf(local.c_str(), "%d.%d.%d", &l1, &l2, &l3) != 3) return false;
  if (r1 != l1) return r1 > l1;
  if (r2 != l2) return r2 > l2;
  return r3 > l3;
}

void checkForUpdate() {
  if (WiFi.status() != WL_CONNECTED || otaUpdateInProgress) return;

  Serial.println("[OTA] Checking GitHub...");
  Serial.println(otaManifestURL());

  WiFiClientSecure client;
  // Demonstration setting. For production, use certificate validation.
  client.setInsecure();

  HTTPClient https;
  if (!https.begin(client, otaManifestURL())) {
    Serial.println("[OTA] HTTPS begin failed");
    return;
  }

  https.setTimeout(12000);
  int httpCode = https.GET();
  Serial.printf("[OTA] Manifest HTTP: %d\n", httpCode);

  if (httpCode != HTTP_CODE_OK) {
    https.end();
    Serial.println("[OTA] Manifest request failed");
    return;
  }

  String payload = https.getString();
  https.end();

  StaticJsonDocument<768> doc;
  DeserializationError error = deserializeJson(doc, payload);
  if (error) {
    Serial.println("[OTA] Invalid version.json");
    return;
  }

  String remoteVersion = doc["version"] | "";
  String firmwareURL = doc["firmware_url"] | "";

  Serial.printf("[OTA] Current version: %s\n", FW_VERSION);
  Serial.printf("[OTA] Latest version: %s\n", remoteVersion.c_str());

  if (!remoteVersion.length() || !firmwareURL.startsWith("https://")) {
    Serial.println("[OTA] Missing version or invalid firmware_url");
    return;
  }

  if (!isNewerVersion(remoteVersion, String(FW_VERSION))) {
    Serial.println("[OTA] Buddy is up to date");
    return;
  }

  otaUpdateInProgress = true;
  Serial.println("[OTA] New update available");

  for (int i = OTA_COUNTDOWN_SECONDS; i > 0; --i) {
    otaScreen("UPDATE AVAILABLE", "Version " + remoteVersion,
              "Starting in " + String(i));
    delay(1000);
    yield();
  }

  otaScreen("Downloading update", "Please keep power", "connected");
  ESPhttpUpdate.rebootOnUpdate(true);
  ESPhttpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);

  ESPhttpUpdate.onStart([]() {
    Serial.println("[OTA] Download started");
    otaScreen("Installing update", "Please wait...");
  });

  ESPhttpUpdate.onEnd([]() {
    Serial.println("[OTA] Update complete");
    otaScreen("Update complete", "Restarting...");
  });

  ESPhttpUpdate.onProgress([](int current, int total) {
    int percent = total > 0 ? (current * 100 / total) : 0;
    Serial.printf("[OTA] Progress: %d%%\n", percent);
    otaScreen("Installing...", String(percent) + "% complete",
              "Keep power connected");
  });

  ESPhttpUpdate.onError([](int error) {
    Serial.printf("[OTA] Error %d: %s\n", error,
                  ESPhttpUpdate.getLastErrorString().c_str());
    otaScreen("Update failed", "Will retry later");
  });

  t_httpUpdate_return result = ESPhttpUpdate.update(client, firmwareURL);

  if (result == HTTP_UPDATE_FAILED) {
    Serial.printf("[OTA] Failed: %s\n",
                  ESPhttpUpdate.getLastErrorString().c_str());
    otaScreen("Update failed", "Will retry later");
    otaUpdateInProgress = false;
    delay(1800);
  } else if (result == HTTP_UPDATE_NO_UPDATES) {
    Serial.println("[OTA] No update installed");
    otaUpdateInProgress = false;
  }
  // On success the ESP8266 reboots automatically.
}

// ======================= WEB UI =======================



void handleRoot() {
  if (apMode && WiFi.status() != WL_CONNECTED) server.send_P(200, "text/html", WIFI_HTML);
  else server.send_P(200, "text/html", INDEX_HTML);
}

void handleWifiPage() { server.send_P(200, "text/html", WIFI_HTML); }

void handleWifiScan() {
  if (server.hasArg("rescan")) scanToCache();
  server.send(200, "application/json", scanJson);
}

void handleWifiSave() {
  String s = server.arg("ssid");
  String p = server.arg("pass");
  s.trim();
  if (s.length() == 0 || s.length() > 32 || p.length() > 64 || (p.length() > 0 && p.length() < 8)) {
    server.send(400, "text/plain", "Invalid WiFi details. SSID must be 1-32 chars; password must be empty or 8-64 chars.");
    return;
  }

  strncpy(wifiSsid, s.c_str(), 32); wifiSsid[32] = 0;
  strncpy(wifiPass, p.c_str(), 64); wifiPass[64] = 0;
  saveWifi();

  // Keep the setup hotspot alive while joining the router. This avoids
  // stranding the phone on a dead page after an automatic ESP restart.
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.hostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.disconnect(false);
  delay(120);
  WiFi.begin(wifiSsid, wifiPass);
  wifiConnectPending = true;
  wifiConnectFailed = false;
  wifiConnectStart = millis();
  server.send(200, "text/plain", "CONNECTING");
}

void handleWifiStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnectPending = false;
    wifiConnectFailed = false;
    String j = "{\"state\":\"connected\",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
    server.send(200, "application/json", j);
    return;
  }
  if (wifiConnectPending && millis() - wifiConnectStart > 25000) {
    wifiConnectPending = false;
    wifiConnectFailed = true;
    WiFi.disconnect(false);
  }
  String state = wifiConnectPending ? "connecting" : (wifiConnectFailed ? "failed" : "offline");
  server.send(200, "application/json", String("{\"state\":\"") + state + "\",\"ip\":\"-\"}");
}

void handleNotFound() {
  if (apMode) {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(404, "text/plain", "Not found");
  }
}

void handleStatus() {
  bool on = (WiFi.status() == WL_CONNECTED);
  struct tm ti;
  bool tok = getTime(ti);
  String j;
  j.reserve(1500);
  j += "{\"wifi\":\""; j += on ? "Connected" : "Offline"; j += "\"";
  j += ",\"rssi\":"; j += String(on ? (int)WiFi.RSSI() : 0);
  j += ",\"ip\":\""; j += on ? WiFi.localIP().toString() : String("-"); j += "\"";
  j += ",\"persona\":\""; j += PERSONA.name; j += "\"";
  j += ",\"character\":"; j += String(characterStyle);
  j += ",\"mood\":\""; j += MOOD_NAMES[mood]; j += "\"";
  j += ",\"screen\":"; j += String(screenMode);
  j += ",\"city\":\""; j += wxName; j += "\"";
  j += ",\"up\":"; j += String((unsigned long)(millis() / 1000));
  j += ",\"wx\":\"";
  if (wxValid) { j += String(wxTemp, 1); j += "C (feels "; j += String((int)lroundf(wxFeels)); j += "C), "; j += wxText(wxCode); }
  else j += wxErr[0] ? wxErr : "n/a";
  j += "\"";
  j += ",\"tx\":\""; j += String(tiltX, 2); j += "\"";
  j += ",\"ty\":\""; j += String(tiltY, 2); j += "\"";
  j += ",\"mt\":\""; j += mpuOk ? String(mpuTemp, 1) : String("n/a"); j += "\"";
  j += ",\"pets\":"; j += String(pets);
  j += ",\"shakes\":"; j += String(shakes);
  j += ",\"sessions\":"; j += String(focusSessions);
  j += ",\"gf\":\""; j += gfName; j += "\"";
  { char bd[8] = "", an[8] = "";
    if (gfBdMon) sprintf(bd, "%02d-%02d", gfBdMon, gfBdDay);
    if (gfAnMon) sprintf(an, "%02d-%02d", gfAnMon, gfAnDay);
    j += ",\"bd\":\""; j += bd; j += "\",\"an\":\""; j += an; j += "\""; }
  j += ",\"heap\":"; j += String((unsigned long)ESP.getFreeHeap());
  j += ",\"cycle\":"; j += autoCycle ? "true" : "false";
  j += ",\"night\":"; j += nightEnabled ? "true" : "false";
  j += ",\"sound\":"; j += soundOn ? "true" : "false";
  j += ",\"tick\":"; j += tickOn ? "true" : "false";
  j += ",\"swing\":"; j += swingOn ? "true" : "false";
  j += ",\"defaultAnimOn\":"; j += defaultAnimOn ? "true" : "false";
  j += ",\"defaultAnimScene\":"; j += String(defaultAnimScene);
  j += ",\"t24\":"; j += use24h ? "true" : "false";
  j += ",\"brief\":"; j += briefingOn ? "true" : "false";
  j += ",\"health\":"; j += healthOn ? "true" : "false";
  j += ",\"tgtok\":"; j += tgToken[0] ? "true" : "false";
  j += ",\"tgchat\":"; j += tgChat[0] ? "true" : "false";
  j += ",\"tgcid\":\""; j += tgChat; j += "\"";
  j += ",\"touch\":"; j += (digitalRead(TOUCH_PIN) == TOUCH_ACTIVE_LEVEL) ? "true" : "false";
  j += ",\"drive\":"; j += driveEnabled ? "true" : "false";
  j += ",\"dmode\":\""; j += driveModeNameLow(); j += "\"";
  j += ",\"tof\":"; j += String(tofOk ? tofMM : -1);
  j += ",\"maxspd\":"; j += String(driveMax);
  j += ",\"batv\":\""; j += (USE_BATT_ADC && battV > 1.0f) ? String(battV, 2) : String("n/a"); j += "\"";
  j += ",\"sr\":\""; j += sunriseS; j += "\",\"ss\":\""; j += sunsetS; j += "\"";
  j += ",\"z\":[";
  for (int i = 0; i < 2; i++) {
    if (i) j += ",";
    j += "{\"n\":\""; j += zoneName[i]; j += "\",\"o\":"; j += String((int)zoneOff[i]); j += "}";
  }
  j += "],\"fc\":[";
  if (wxValid) {
    for (int i = 0; i < 3; i++) {
      if (i) j += ",";
      j += "{\"d\":\""; j += (i == 0) ? "TODAY" : (tok ? DAYS3[(ti.tm_wday + i) % 7] : "NEXT"); j += "\"";
      j += ",\"hi\":"; j += String((int)lroundf(dMax[i]));
      j += ",\"lo\":"; j += String((int)lroundf(dMin[i]));
      j += ",\"r\":"; j += String(dRain[i]);
      j += ",\"c\":\""; j += wxText(dCode[i]); j += "\"}";
    }
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleMood() {
  if (server.hasArg("value")) {
    int i = findMood(server.arg("value"));
    if (i >= 0) {
      poke();
      dismissBig();
      setMood(i, 60000);
      setScreen(SCR_BUDDY);
      showMsg(moodMsg(i), 3500);
    }
  }
  server.send(200, "text/plain", "OK");
}

void handlePersona() {
  if (server.hasArg("value")) setPersona(server.arg("value").toInt());
  server.send(200, "text/plain", "OK");
}

void handleCharacter() {
  if (server.hasArg("value")) {
    int v = server.arg("value").toInt();
    if (v >= 0 && v <= 3) {
      characterStyle = (uint8_t)v;
      saveMain(); poke(); setScreen(SCR_BUDDY);
      setMood(M_SURPRISED, 900);
      showMsg(v == 0 ? "Buddy is back!" : v == 1 ? "Boo! Ghost mode" : v == 2 ? "Cozmo mode!" : "Hello! New look", 1800);
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleScreen() {
  if (server.hasArg("value")) { poke(); dismissBig(); setScreen(constrain(server.arg("value").toInt(), 0, SCR_COUNT - 1)); }
  server.send(200, "text/plain", "OK");
}

void handleNext()   { poke(); dismissBig(); setScreen(screenMode + 1); server.send(200, "text/plain", "OK"); }
void handlePet()    { poke(); dismissBig(); setScreen(SCR_BUDDY); onPet(); server.send(200, "text/plain", "OK"); }
void handleStop()   { pauseTimer(); server.send(200, "text/plain", "OK"); }
void handleResume() { resumeTimer(); server.send(200, "text/plain", "OK"); }
void handleReset()  { resetTimer(); setScreen(SCR_FOCUS); server.send(200, "text/plain", "OK"); }

void handleStart() {
  if (server.hasArg("minutes")) { poke(); startTimer(server.arg("minutes").toInt()); }
  server.send(200, "text/plain", "OK");
}

void handleSw() {
  String c = server.arg("cmd");
  poke();
  if (c == "toggle") toggleStopwatch();
  else if (c == "reset") resetStopwatch();
  setScreen(SCR_STOPWATCH);
  server.send(200, "text/plain", "OK");
}

void handleRandom() {
  const uint8_t moods[] = {M_HAPPY, M_LOVE, M_COOL, M_DANCE, M_SLEEPY, M_SURPRISED, M_DIZZY, M_SILLY, M_WINK, M_SHY};
  poke();
  dismissBig();
  uint8_t pick = moods[random(0, 10)];
  setMood(pick, 8000);
  setScreen(SCR_BUDDY);
  showMsg(moodMsg(pick), 3500);
  server.send(200, "text/plain", "OK");
}

void handleToggle() {
  String n = server.arg("name");
  if (n == "cycle") autoCycle = !autoCycle;
  else if (n == "night") nightEnabled = !nightEnabled;
  else if (n == "sound") soundOn = !soundOn;
  else if (n == "tick") tickOn = !tickOn;
  else if (n == "swing") swingOn = !swingOn;
  else if (n == "t24") use24h = !use24h;
  else if (n == "brief") briefingOn = !briefingOn;
  else if (n == "health") healthOn = !healthOn;
  else if (n == "drive") setDriveEnabled(!driveEnabled);
  saveMain();
  server.send(200, "text/plain", "OK");
}

void handleWeather() {
  nextWeatherFetch = millis();
  server.send(200, "text/plain", "OK");
}

void handleSay() {
  if (server.hasArg("text")) {
    int mi = server.hasArg("mood") ? findMood(server.arg("mood")) : -1;
    sayText(server.arg("text"), mi);
  }
  server.send(200, "text/plain", "OK");
}

void handleDrive() {
  if (!driveEnabled) { server.send(200, "text/plain", "LOCKED"); return; }
  manualX = constrain(server.arg("x").toInt(), -100, 100);
  manualY = constrain(server.arg("y").toInt(), -100, 100);
  manualStamp = millis();
  manualHold = 600;
  poke();
  if (driveMode != DM_MANUAL) setDriveMode(DM_MANUAL);
  server.send(200, "text/plain", "OK");
}

void handleMode() {
  String n = server.arg("name");
  n.toLowerCase();
  poke();
  if (n == "stop") setDriveMode(DM_STOP);
  else if (n == "follow") setDriveMode(DM_FOLLOW);
  else if (n == "wander" || n == "roam") setDriveMode(DM_WANDER);
  else if (n == "manual") {
    manualX = manualY = 0;
    manualStamp = millis();
    manualHold = 600;
    setDriveMode(DM_MANUAL);
  }
  server.send(200, "text/plain", "OK");
}

void handleSpeed() {
  driveMax = constrain(server.arg("max").toInt(), 20, 100);
  saveMain();
  server.send(200, "text/plain", "OK");
}

void handleBeep() {
  soundOn = true;
  saveMain();
  chime();
  server.send(200, "text/plain", "OK");
}

void handleDance() {
  int id = server.arg("id").toInt();
  startDance(id);
  server.send(200, "text/plain", "OK");
}

bool sceneOn() { return (long)(sceneUntil - millis()) > 0; }

// 0 birds, 1 cat, 2 sunrise, 3 sunset, 4 moon, 5 laugh, 6 star eyes, 7 yummy
void playScene(int id, bool quiet) {
  if (id < 0 || id > 19) return;
  scene = (uint8_t)id;
  sceneStart = millis();
  sceneUntil = sceneStart + 8000UL;
  nextScene = sceneUntil + 1UL;
  msgUntil = 0;
  pendingMood = -1;
  if (gameId) gameId = 0;
  setScreen(SCR_BUDDY);
  if (quiet || !sfxBegin()) return;
  if (id == 0 || id == 2) for (int i = 0; i < 4; i++) { sGlide(2200, 3200, 70, 0); sRest(60); sGlide(3000, 2400, 60, 0); sRest(180); }
  else if (id == 1) { sGlide(700, 1100, 180, 1); sGlide(1100, 600, 420, 2); }
  else if (id == 5) sfxLaugh();
  else { sTone(784, 150); sTone(1047, 150); sTone(1319, 300); }
}

// 0 morning, 1 day, 2 evening, 3 night. Uses the city's sunrise / sunset (6:00 / 18:00 until weather arrives).
static uint8_t dayPeriod(int mins) {
  int h, m, rise = 360, set = 1080;
  if (sscanf(sunriseS, "%d:%d", &h, &m) == 2) rise = h * 60 + m;
  if (sscanf(sunsetS, "%d:%d", &h, &m) == 2) set = h * 60 + m;
  if (mins >= rise - 30 && mins < rise + 180) return 0;
  if (mins >= rise + 180 && mins < set - 45) return 1;
  if (mins >= set - 45 && mins < set + 30) return 2;
  return 3;
}

void updateScenes() {
  static uint8_t lastPeriod = 255;
  static unsigned long nextTimeScene = 0;
  unsigned long now = millis();
  if (defaultAnimOn && screenMode == SCR_BUDDY) return;
  if (gameId || scareDir || screenMode != SCR_BUDDY || nightNow || faceDown || songActive || sceneOn() || bigActive() || msgActive() ||
      nsKind != NS_NONE || remAlertActive || timerRunning || driveMode != DM_STOP) return;
  struct tm ti;
  if (!getTime(ti)) return;
  uint8_t per = dayPeriod(ti.tm_hour * 60 + ti.tm_min);
  static const uint8_t timeScene[4] = {2, 0, 3, 4};        // sunrise, birds, sunset, moon
  if (per != lastPeriod || (long)(now - nextTimeScene) >= 0) {
    bool changed = per != lastPeriod;
    lastPeriod = per;
    nextTimeScene = now + 300000UL;                        // greet again every 5 minutes
    nextScene = now + random(60000, 120000);
    playScene(timeScene[per], !changed || per == 3);        // sound only when the time of day changes
  } else if ((long)(now - nextScene) >= 0) {
    nextScene = now + random(60000, 120000);
    static const uint8_t any[] = {1, 5, 6, 7, 8, 9, 10, 11, 12, 15, 16, 17, 18, 19};
    playScene(any[random(0, 14)], true);
  }
}

static void drawBird(int x, int y, int flap) {
  display.drawLine(x - 6, y - flap, x, y, SH110X_WHITE);
  display.drawLine(x, y, x + 6, y - flap, SH110X_WHITE);
}

static void drawStar(int x, int y, int r, float a) {
  for (int i = 0; i < 5; i++) {                       // five-point star
    float p = a + i * 1.2566f - 1.5708f, q = p + 2.5133f;
    display.drawLine(x + cosf(p) * r, y + sinf(p) * r, x + cosf(q) * r, y + sinf(q) * r, SH110X_WHITE);
  }
}

void drawKidScene(unsigned long e) {
  int b = (int)(fabsf(sinf(e / 200.0f)) * 5);
  if (scene == 8) {                                   // rocket
    int y = 40 - (int)((e / 45) % 70);
    display.fillRoundRect(56, y, 16, 26, 7, SH110X_WHITE);
    display.fillCircle(64, y + 10, 4, SH110X_BLACK);
    display.fillTriangle(56, y + 16, 48, y + 28, 56, y + 26, SH110X_WHITE);
    display.fillTriangle(72, y + 16, 80, y + 28, 72, y + 26, SH110X_WHITE);
    display.fillTriangle(59, y + 27, 69, y + 27, 64, y + 32 + b * 2, SH110X_WHITE);
    for (int i = 0; i < 10; i++) display.drawFastVLine((i * 41 + 7) % 128, (i * 23 + e / 12) % 64, 3, SH110X_WHITE);
  } else if (scene == 9) {                            // fish and bubbles
    for (int i = 0; i < 2; i++) {
      int x = (int)((e / (20 + i * 9) + i * 70) % 160) - 16, y = 18 + i * 26;
      display.fillRoundRect(x - 10, y - 7, 22, 14, 7, SH110X_WHITE);
      display.fillTriangle(x - 8, y, x - 18, y - 7 + b, x - 18, y + 7 - b, SH110X_WHITE);
      display.fillCircle(x + 6, y - 2, 2, SH110X_BLACK);
    }
    for (int i = 0; i < 6; i++) display.drawCircle(12 + i * 21, 63 - (int)((e / 30 + i * 19) % 68), 2 + i % 2, SH110X_WHITE);
  } else if (scene == 10) {                           // balloons
    for (int i = 0; i < 5; i++) {
      int x = 14 + i * 25 + (int)(sinf(e / 300.0f + i) * 4), y = 74 - (int)((e / (28 + i * 4) + i * 17) % 90);
      if (i % 2) display.drawCircle(x, y, 9, SH110X_WHITE); else display.fillCircle(x, y, 9, SH110X_WHITE);
      display.drawLine(x, y + 9, x - 3, y + 22, SH110X_WHITE);
    }
  } else if (scene == 11) {                           // funny cross-eyed face
    int m = (int)(sinf(e / 180.0f) * 7);
    display.drawCircle(40, 22, 14, SH110X_WHITE); display.drawCircle(88, 22, 14, SH110X_WHITE);
    display.fillCircle(46 + m / 2, 22, 5, SH110X_WHITE); display.fillCircle(82 - m / 2, 22, 5, SH110X_WHITE);
    display.drawFastHLine(44, 43, 40, SH110X_WHITE);
    display.fillRoundRect(58 + m, 43, 14, 14 + b, 6, SH110X_WHITE);
    display.setCursor(2, 55); display.print("BLEH!");
  } else if (scene == 12) {                           // man slips on a banana
    int x = (int)(e / 30); if (x > 62) x = 62;
    bool fell = x >= 62;
    display.drawFastHLine(0, 56, 128, SH110X_WHITE);
    display.drawLine(70, 55, 80, 52, SH110X_WHITE); display.drawLine(80, 52, 88, 55, SH110X_WHITE);
    if (!fell) {
      display.drawCircle(x, 24, 6, SH110X_WHITE); display.drawLine(x, 30, x, 44, SH110X_WHITE);
      display.drawLine(x, 44, x - 6 + b, 55, SH110X_WHITE); display.drawLine(x, 44, x + 6 - b, 55, SH110X_WHITE);
      display.drawLine(x - 8, 34 + b, x + 8, 39 - b, SH110X_WHITE);
    } else {
      display.drawCircle(42, 49, 6, SH110X_WHITE); display.drawLine(48, 50, 66, 50, SH110X_WHITE);
      display.drawLine(66, 50, 74, 36 + b, SH110X_WHITE); display.drawLine(66, 50, 80, 42 - b, SH110X_WHITE);
      for (int i = 0; i < 3; i++) drawStar(32 + i * 13, 30 + (i % 2) * 6, 4, e / 200.0f);
      drawCentered("OOPS!", 6, 2);
    }
  } else if (scene == 13) {                           // twinkle star + rhyme
    drawStar(64, 24, 15 + b, sinf(e / 500.0f) * 0.3f);
    display.fillCircle(58, 22, 1, SH110X_WHITE); display.fillCircle(70, 22, 1, SH110X_WHITE);
    display.drawFastHLine(60, 28, 9, SH110X_WHITE);
    for (int i = 0; i < 6; i++) drawStar(i < 3 ? 10 + i * 9 : 92 + (i - 3) * 13, 8 + (i * 13) % 30, ((e / 300 + i) % 2) ? 5 : 3, 0);
    static const char* const L[] = {"Twinkle twinkle", "little star", "How I wonder", "what you are"};
    drawCentered(L[(e / 2000) % 4], 55, 1);
  } else {                                            // birthday: cake + face with party hat
    display.drawCircle(27, 34, 13, SH110X_WHITE);
    display.fillTriangle(16, 25, 38, 25, 27, 3 + b / 2, SH110X_WHITE);
    display.fillCircle(27, 3 + b / 2, 3, SH110X_WHITE);
    display.fillCircle(22, 32, 2, SH110X_WHITE); display.fillCircle(32, 32, 2, SH110X_WHITE);
    display.drawLine(21, 39, 27, 43, SH110X_WHITE); display.drawLine(27, 43, 33, 39, SH110X_WHITE);
    display.fillRect(62, 36, 54, 17, SH110X_WHITE); display.fillRect(72, 27, 34, 9, SH110X_WHITE);
    for (int x = 66; x < 114; x += 9) display.fillCircle(x, 43, 2, SH110X_BLACK);
    for (int i = 0; i < 3; i++) {
      int x = 79 + i * 10;
      display.drawFastVLine(x, 20, 7, SH110X_WHITE);
      display.fillCircle(x, 16 + ((e / 150 + i) % 2), 2, SH110X_WHITE);
    }
    for (int i = 0; i < 8; i++) display.drawPixel((i * 29 + 44) % 128, (i * 11 + e / 40) % 22, SH110X_WHITE);
    drawCentered("HAPPY BIRTHDAY!", 56, 1);
  }
}

void drawScene() {
  unsigned long e = millis() - sceneStart;
  float p = (e % 6000UL) / 6000.0f;  // wrap scene progress so sunrise/sunset/moon also loop forever
  int flap = (int)(sinf(e / 90.0f) * 4);
  if (scene > 14) { drawFunScene(e); return; }
  if (scene > 7) { drawKidScene(e); return; }
  if (scene == 0) {                                   // birds over a tree
    for (int i = 0; i < 4; i++)
      drawBird((int)((e / (18 + i * 4) + i * 37) % 150) - 10, 10 + i * 9 + (int)(sinf(e / 300.0f + i) * 3), i % 2 ? flap : -flap);
    display.fillRect(108, 42, 4, 22, SH110X_WHITE);
    display.fillCircle(110, 38, 11, SH110X_WHITE);
    display.drawFastHLine(0, 63, 128, SH110X_WHITE);
    struct tm ti;
    if (getTime(ti) && ti.tm_hour >= 12 && ti.tm_hour < 17) drawCentered("GOOD AFTERNOON", 54, 1);
  } else if (scene == 1) {                            // cat: blinks, tail swings
    display.fillCircle(64, 26, 17, SH110X_WHITE);
    display.fillTriangle(48, 20, 50, 2, 62, 11, SH110X_WHITE);
    display.fillTriangle(80, 20, 78, 2, 66, 11, SH110X_WHITE);
    display.fillRoundRect(48, 40, 32, 24, 10, SH110X_WHITE);
    if (e % 2200 < 160) { display.drawFastHLine(53, 24, 8, SH110X_BLACK); display.drawFastHLine(67, 24, 8, SH110X_BLACK); }
    else { display.fillCircle(57, 24, 3, SH110X_BLACK); display.fillCircle(71, 24, 3, SH110X_BLACK); }
    display.fillTriangle(61, 31, 67, 31, 64, 34, SH110X_BLACK);
    for (int k = -3; k <= 3; k += 6) { display.drawLine(44, 32, 24, 32 + k, SH110X_WHITE); display.drawLine(84, 32, 104, 32 + k, SH110X_WHITE); }
    int tx = 100 + (int)(sinf(e / 250.0f) * 8);
    for (int d = 0; d < 3; d++) display.drawLine(79, 58 + d, tx, 42 + d, SH110X_WHITE);
    display.setCursor(2, 4); display.print((e / 900) % 2 ? "meow~" : "purr..");
  } else if (scene == 2 || scene == 3) {              // sunrise / sunset over a river
    float k = scene == 2 ? p : 1 - p;
    int y = 60 - (int)(k * 38);
    display.fillCircle(64, y, 12, SH110X_WHITE);
    for (int i = 0; i < 8; i++) {
      float a = i * 0.785f + e / 900.0f;
      display.drawLine(64 + cosf(a) * 16, y + sinf(a) * 16, 64 + cosf(a) * 21, y + sinf(a) * 21, SH110X_WHITE);
    }
    display.fillRect(0, 46, 128, 18, SH110X_BLACK);
    display.drawFastHLine(0, 46, 128, SH110X_WHITE);
    for (int i = 0; i < 6; i++) display.drawFastHLine((int)(i * 23 + e / 60) % 118, 50 + (i % 2) * 3, 9, SH110X_WHITE);
    drawBird(18 + e / 200, 14, flap); drawBird(34 + e / 200, 20, -flap);
    drawCentered(scene == 2 ? "GOOD MORNING" : "GOOD EVENING", 56, 1);
  } else if (scene == 4) {                            // moon rising with stars
    int y = 56 - (int)(p * 38);
    display.fillCircle(92, y, 13, SH110X_WHITE);
    display.fillCircle(98, y - 4, 11, SH110X_BLACK);
    for (int i = 0; i < 14; i++) {
      int x = (i * 37 + 9) % 126, sy = (i * 17 + 3) % 42;
      if ((e / 250 + i) % 5) display.drawPixel(x, sy, SH110X_WHITE);
      else { display.drawFastHLine(x - 2, sy, 5, SH110X_WHITE); display.drawFastVLine(x, sy - 2, 5, SH110X_WHITE); }
    }
    display.fillRect(0, 50, 128, 14, SH110X_BLACK);
    display.fillTriangle(0, 55, 30, 44, 70, 55, SH110X_WHITE);
    drawCentered("GOOD NIGHT", 56, 1);
  } else {                                            // emotion faces
    int b = (int)(fabsf(sinf(e / 140.0f)) * 4);
    if (scene == 5) {                                 // laugh
      for (int x = 36; x <= 92; x += 56) { display.drawLine(x - 9, 12 - b, x + 3, 19 - b, SH110X_WHITE); display.drawLine(x + 3, 19 - b, x - 9, 26 - b, SH110X_WHITE); x += 0; }
      display.fillRoundRect(42, 34 - b, 44, 18 + b, 9, SH110X_WHITE);
      drawCentered("HA HA HA", 56, 1);
    } else if (scene == 6) {                          // star eyes
      for (int x = 36; x <= 92; x += 56)
        for (int i = 0; i < 8; i++) { float a = i * 0.785f + e / 400.0f; int r = i % 2 ? 7 : 15; display.drawLine(x, 22, x + cosf(a) * r, 22 + sinf(a) * r, SH110X_WHITE); }
      display.fillRoundRect(48, 42, 32, 6 + b, 4, SH110X_WHITE);
      drawCentered("WOW!", 56, 1);
    } else {                                          // yummy
      display.fillCircle(40, 20, 7, SH110X_WHITE); display.fillCircle(88, 20, 7, SH110X_WHITE);
      display.drawFastHLine(46, 38, 36, SH110X_WHITE);
      display.fillRoundRect(66 + (int)(sinf(e / 160.0f) * 6), 39, 12, 12, 5, SH110X_WHITE);
      drawCentered("YUMMY!", 56, 1);
    }
  }
}

// small full-body Buddy + time + info; they trade places every 8 s (or on tap)
void drawMini() {
  unsigned long m = millis();
  bool right = ((m / 8000) % 2) ^ miniFlip;
  static float bx = 2;
  bx += ((right ? 84 : 2) - bx) * 0.18f;                      // smooth slide
  int x = (int)bx, b = (m / 400) % 2;                         // bob
  bool moving = fabsf((right ? 84 : 2) - bx) > 3;
  bool blink = m % 3200 < 140;

  display.drawFastVLine(x + 21, 2 + b, 4, SH110X_WHITE);
  display.fillCircle(x + 21, 2 + b, 2, SH110X_WHITE);
  display.drawRoundRect(x + 6, 6 + b, 31, 23, 7, SH110X_WHITE);   // head
  for (int e = 0; e < 2; e++) {
    int ex = x + 15 + e * 13;
    if (blink || mood == M_SLEEPY) display.drawFastHLine(ex - 3, 15 + b, 6, SH110X_WHITE);
    else if (mood == M_LOVE || mood == M_ILY) drawHeart(ex, 14 + b, 2);
    else display.fillCircle(ex, 15 + b, 3, SH110X_WHITE);
  }
  if (mood == M_SAD || mood == M_CRY || mood == M_ANGRY) display.drawFastHLine(x + 17, 23 + b, 9, SH110X_WHITE);
  else { display.drawLine(x + 17, 22 + b, x + 21, 25 + b, SH110X_WHITE); display.drawLine(x + 21, 25 + b, x + 25, 22 + b, SH110X_WHITE); }
  display.fillRoundRect(x + 12, 31 + b, 19, 17, 5, SH110X_WHITE); // body
  display.fillCircle(x + 21, 38 + b, 3, SH110X_BLACK);
  int wave = (m / 250) % 2 ? -7 : -2;
  display.drawLine(x + 11, 35 + b, x + 3, 43 + b, SH110X_WHITE);
  display.drawLine(x + 31, 35 + b, x + 40, 33 + b + wave, SH110X_WHITE);   // waving hand
  int step = moving ? ((m / 120) % 2 ? 3 : -3) : 0;
  display.drawLine(x + 17, 48 + b, x + 17 - step, 55, SH110X_WHITE);
  display.drawLine(x + 25, 48 + b, x + 25 + step, 55, SH110X_WHITE);
  display.drawFastHLine(x + 13 - step, 56, 6, SH110X_WHITE);
  display.drawFastHLine(x + 24 + step, 56, 6, SH110X_WHITE);

  int cx = 85 - (int)((bx - 2) * 42.0f / 82.0f);              // centre of the info side
  struct tm ti;
  char t[8] = "--:--", line[16] = "SYNCING";
  if (getTime(ti)) {
    int h = use24h ? ti.tm_hour : (ti.tm_hour % 12 ? ti.tm_hour % 12 : 12);
    sprintf(t, "%02d:%02d", h, ti.tm_min);
    uint8_t page = (m / 3000) % 3;
    if (page == 0) sprintf(line, "%s %02d/%02d", DAYS3[ti.tm_wday], ti.tm_mday, ti.tm_mon + 1);
    else if (page == 1 && wxValid) snprintf(line, sizeof(line), "%dC %s", (int)lroundf(wxTemp), wxText(wxCode));
    else snprintf(line, 14, "%s", wxName);
  }
  line[13] = 0;                                               // 13 characters fit beside the body
  display.setTextSize(2);
  display.setCursor(cx - 30, 14); display.print(t);
  display.setTextSize(1);
  display.setCursor(cx - (int)strlen(line) * 3, 38); display.print(line);
}

static void cozmoEye(int x, int y, int w, int h) {
  display.fillRoundRect(x - w / 2, y - h / 2, w, h, h < 14 ? h / 2 : 7, SH110X_WHITE);
}

void drawFunScene(unsigned long e) {
  int b = (int)(fabsf(sinf(e / 180.0f)) * 6);
  if (scene == 15) {                                  // Cozmo style eyes
    int st = (e / 1600) % 5;                          // look, happy, angry, sad, surprised
    int dx = st == 0 ? (int)(sinf(e / 260.0f) * 14) : 0;
    int h = (e % 1900 < 120) ? 4 : (st == 4 ? 40 : 30), wd = st == 4 ? 32 : 36;
    for (int i = 0; i < 2; i++) {
      int x = 40 + i * 48 + dx;
      cozmoEye(x, 30, wd, h);
      if (st == 1) display.fillCircle(x, 30 + h / 2 + 12, 20, SH110X_BLACK);
      if (st == 2 || st == 3) {
        bool innerLow = st == 2;
        int lx = x - 20, rx = x + 20, top = 30 - h / 2 - 1;
        bool rightDeep = (i == 0) == innerLow;
        display.fillTriangle(lx, top, rx, top, rightDeep ? rx : lx, top + 14, SH110X_BLACK);
      }
    }
  } else if (scene == 16) {                           // toys: ball and yo-yo
    int x = (int)(e / 22) % 90; if ((e / 1980) % 2) x = 90 - x;
    display.drawCircle(x + 9, 52 - b * 6, 8, SH110X_WHITE);
    display.drawFastHLine(x + 1, 52 - b * 6, 17, SH110X_WHITE);
    int y = 14 + (int)(fabsf(sinf(e / 400.0f)) * 36);
    display.drawFastVLine(112, 0, y, SH110X_WHITE);
    display.fillCircle(112, y, 8, SH110X_WHITE); display.fillCircle(112, y, 3, SH110X_BLACK);
    display.drawFastHLine(0, 62, 128, SH110X_WHITE);
  } else if (scene == 17) {                           // toy train
    int x = (int)(e / 20) % 220 - 90;
    for (int c = 0; c < 3; c++) {
      int cx = x + c * 30;
      display.fillRoundRect(cx, 36, 26, 16, 3, SH110X_WHITE);
      display.fillRect(cx + 6, 40, 8, 6, SH110X_BLACK);
      display.drawCircle(cx + 6, 55, 4, SH110X_WHITE); display.drawCircle(cx + 20, 55, 4, SH110X_WHITE);
    }
    display.fillRect(x + 76, 26, 6, 10, SH110X_WHITE);
    for (int i = 0; i < 3; i++) display.drawCircle(x + 74 - i * 14, 20 - i * 5 - b / 2, 3 + i, SH110X_WHITE);
    display.drawFastHLine(0, 60, 128, SH110X_WHITE);
    drawCentered("CHOO CHOO!", 2, 1);
  } else if (scene == 18) {                           // dancing ghost character
    int x = 64 + (int)(sinf(e / 300.0f) * 30), y = 26 - b;
    display.fillCircle(x, y, 18, SH110X_WHITE); display.fillRect(x - 18, y, 37, 22, SH110X_WHITE);
    for (int i = 0; i < 4; i++) display.fillTriangle(x - 18 + i * 9, y + 22, x - 9 + i * 9, y + 22, x - 14 + i * 9 + ((e / 200) % 2) * 3, y + 30, SH110X_WHITE);
    display.fillCircle(x - 7, y - 2, 4, SH110X_BLACK); display.fillCircle(x + 7, y - 2, 4, SH110X_BLACK);
    display.fillCircle(x, y + 10, 3 + b / 3, SH110X_BLACK);
  } else {                                            // robot dance crew
    for (int i = 0; i < 3; i++) {
      int x = 22 + i * 42, up = ((e / 280 + i) % 2) ? 1 : -1, y = up > 0 ? 0 : 4;
      display.drawRoundRect(x - 9, 8 + y, 19, 15, 3, SH110X_WHITE);
      display.fillCircle(x - 4, 15 + y, 2, SH110X_WHITE); display.fillCircle(x + 4, 15 + y, 2, SH110X_WHITE);
      display.fillRect(x - 6, 25 + y, 13, 17, SH110X_WHITE);
      display.drawLine(x - 7, 28 + y, x - 17, 28 + y - 10 * up, SH110X_WHITE);
      display.drawLine(x + 7, 28 + y, x + 17, 28 + y + 10 * up, SH110X_WHITE);
      display.drawLine(x - 3, 42 + y, x - 6 - up * 3, 56, SH110X_WHITE);
      display.drawLine(x + 3, 42 + y, x + 6 - up * 3, 56, SH110X_WHITE);
    }
  }
}

void updateScare() {
  if (!mpuOk || songActive || faceDown || screenMode != SCR_BUDDY || driveMode != DM_STOP) { scareDir = 0; return; }
  // Keep the verified horizontal reaction and add front-up => look DOWN.
  float hx = tiltX * TILT_SIGN;
  int8_t d = 0;
  if (fabsf(hx) > 0.35f && fabsf(hx) >= fabsf(tiltY)) d = hx < 0 ? -1 : 1;
  else if (tiltY < -0.35f) d = 2;       // Sensor X positive / robot front up
  else if (tiltY > 0.35f) d = -2;
  if (d) {
    if (d != scareDir) { poke(); beep(d < 0 ? 500 : 700, 120); }
    scareDir = d;
    scareUntil = millis() + 900;
  } else if (scareDir && (long)(millis() - scareUntil) >= 0) scareDir = 0;
}

void drawScared() {
  unsigned long m = millis();
  int j = (m / 60) % 2 ? 1 : -1;
  int pupilX = (scareDir == -1 ? -9 : (scareDir == 1 ? 9 : 0));
  int pupilY = (scareDir == 2 ? 9 : (scareDir == -2 ? -9 : 0));
  for (int i = 0; i < 2; i++) {
    int x = 38 + i * 52 + j;
    display.fillCircle(x, 25, 18, SH110X_WHITE);
    display.fillCircle(x + pupilX, 25 + pupilY, 6, SH110X_BLACK);
    display.drawLine(x - 12, 4 + i * 4, x + 12, 8 - i * 4, SH110X_WHITE);
  }
  display.drawCircle(64 + j, 51, 6, SH110X_WHITE);
  int sx = scareDir == -1 ? 119 : 8, sy = 10 + (m / 40) % 30;
  display.fillCircle(sx, sy, 3, SH110X_WHITE); display.fillTriangle(sx - 3, sy, sx + 3, sy, sx, sy - 7, SH110X_WHITE);
  display.setCursor(scareDir == -1 ? 2 : 104, 55); display.print("EEK!");
}

void drawGameHub() {
  if (!gameId) {
    static const char* names[] = {"CATCH STAR", "JUMP RUN", "TAP RUSH", "LEVEL BALL"};
    unsigned long now = millis();
    if (fabsf(tiltX) < 0.16f) gameMenuTiltLatched = false;
    if (!gameMenuTiltLatched && now - gameMenuMoveAt > 180) {
      if (tiltX > 0.30f) { gameMenuSelected = (gameMenuSelected + 1) % 4; gameMenuArmed = false; gameMenuMoveAt = now; gameMenuTiltLatched = true; beep(1250, 25); }
      else if (tiltX < -0.30f) { gameMenuSelected = (gameMenuSelected + 3) % 4; gameMenuArmed = false; gameMenuMoveAt = now; gameMenuTiltLatched = true; beep(1250, 25); }
    }
    drawCentered("GAME HUB", 1, 1);
    for (uint8_t i = 0; i < 4; ++i) {
      int y = 13 + i * 11;
      display.drawRoundRect(8, y, 112, 10, 2, i == gameMenuSelected ? SH110X_WHITE : SH110X_BLACK);
      display.setCursor(14, y + 1); display.print(i == gameMenuSelected ? ">" : " "); display.print(names[i]);
    }
    display.setCursor(2, 59); display.print("TILT: MOVE  TAP: PLAY");
    return;
  }
  drawGame();
}

void gameHubTap() {
  if (!mpuOk || !mpuDataValid) { showNotice("MPU not ready", 1300); return; }
  startGame(gameMenuSelected + 1);
}

void startGame(int id) {
  if (id < 1 || id > 4) return;
  gameId = id; sceneUntil = 0; msgUntil = 0;
  setScreen(SCR_GRAVITY);
  gx_ = 64; gItemX = id == 1 ? random(6, 122) : 128; gItemY = 0;
  gJump = gVel = 0; gScore = 0; gLives = 3; gOverAt = 0;
  levelBallX = 64.0f; levelBallY = 32.0f; levelBallVX = levelBallVY = 0.0f;
  gGameStartedAt = millis(); gTapX = random(18, 110); gTapY = random(22, 48);
  gEndChoicePlay = true; gPlayerWon = false; gLast = millis();
  soundStop(); beep(880, 55);
}

void drawGame() {
  unsigned long m = millis();
  float dt = (m - gLast) / 1000.0f; if (dt > 0.08f) dt = 0.08f; if (dt < 0.001f) dt = 0.001f;
  gLast = m;
  if (gOverAt) {
    char t[22]; sprintf(t, "SCORE %d", gScore);
    drawCentered(gPlayerWon ? "YOU WIN!" : "GAME OVER", 5, 2);
    drawCentered(t, 27, 1);
    display.drawRoundRect(3, 46, 58, 14, 3, gEndChoicePlay ? SH110X_WHITE : SH110X_BLACK);
    display.drawRoundRect(67, 46, 58, 14, 3, !gEndChoicePlay ? SH110X_WHITE : SH110X_BLACK);
    display.setCursor(10, 50); display.print(gEndChoicePlay ? ">PLAY" : " PLAY");
    display.setCursor(76, 50); display.print(!gEndChoicePlay ? ">EXIT" : " EXIT");
    if (tiltX > 0.22f) gEndChoicePlay = true; else if (tiltX < -0.22f) gEndChoicePlay = false;
    return;
  }
  if (gameId == 1) { // Catch Star: tilt basket left/right
    gx_ = constrain(gx_ + tiltX * 160.0f * dt, 10.0f, 118.0f);
    gItemY += (24 + gScore * 3) * dt;
    if (gItemY >= 54) {
      if (fabsf(gItemX - gx_) < 13) { gScore++; beep(1500, 35); }
      else { gLives--; beep(300, 100); }
      gItemY = 0; gItemX = random(6, 122);
    }
    drawStar((int)gItemX, (int)gItemY, 5, m / 200.0f);
    display.fillRoundRect((int)gx_ - 11, 56, 22, 7, 3, SH110X_WHITE);
    display.setCursor(2, 2); display.print("CATCH STAR");
    for (int i = 0; i < gLives; i++) drawHeart(122 - i * 10, 5, 2);
    if (gLives <= 0) { gOverAt = m; gPlayerWon = gScore >= 5; }
  } else if (gameId == 2) { // Jump Run: tap to jump
    if (digitalRead(TOUCH_PIN) == TOUCH_ACTIVE_LEVEL && gJump <= 0.5f) { gVel = 145.0f; beep(1100, 30); }
    gJump += gVel * dt; gVel -= 300.0f * dt;
    if (gJump < 0) { gJump = 0; gVel = 0; }
    gItemX -= (45 + gScore * 3) * dt;
    if (gItemX < -8) { gItemX = 128; gScore++; beep(1200, 30); }
    if (gItemX < 28 && gItemX + 7 > 14 && gJump < 12) { gOverAt = m; gPlayerWon = gScore >= 5; }
    int y = 44 - (int)gJump;
    display.fillRoundRect(14, y, 14, 12, 4, SH110X_WHITE); display.fillCircle(24, y + 4, 2, SH110X_BLACK);
    display.drawFastVLine(18, y + 12, 5, SH110X_WHITE); display.drawFastVLine(25, y + 12, 5, SH110X_WHITE);
    display.fillRect((int)gItemX, 49, 7, 12, SH110X_WHITE); display.drawFastHLine(0, 62, 128, SH110X_WHITE);
    display.setCursor(2, 2); display.print("JUMP RUN  TAP!"); display.setCursor(111, 2); display.print(gScore);
  } else if (gameId == 3) { // Tap Rush: hit target 10 times in 15 seconds
    unsigned long elapsed = m - gGameStartedAt;
    unsigned long left = elapsed >= 15000UL ? 0 : 15 - elapsed / 1000UL;
    display.setCursor(2, 4); display.print("TAP RUSH  TIME:"); display.print(left);
    display.drawCircle(gTapX, gTapY, 9, SH110X_WHITE); display.fillCircle(gTapX, gTapY, 4, SH110X_WHITE);
    display.setCursor(2, 57); display.print("TARGETS: "); display.print(gScore); display.print(" / 10");
    if (left == 0) { gOverAt = m; gPlayerWon = gScore >= 10; }
  } else if (gameId == 4) { // Level Ball: roll a ball around the OLED playfield using 2-axis gravity
    // tiltX = Sensor Y, tiltY = -Sensor X (the user's fixed screen-axis mapping)
    const float left = 7.0f, right = 120.0f, top = 15.0f, bottom = 56.0f;
    levelBallVX += constrain(tiltX, -1.0f, 1.0f) * 185.0f * dt;
    levelBallVY += constrain(tiltY, -1.0f, 1.0f) * 185.0f * dt;
    levelBallVX *= 0.985f;
    levelBallVY *= 0.985f;
    levelBallX += levelBallVX * dt;
    levelBallY += levelBallVY * dt;
    if (levelBallX < left) { levelBallX = left; levelBallVX = fabsf(levelBallVX) * 0.72f; }
    if (levelBallX > right) { levelBallX = right; levelBallVX = -fabsf(levelBallVX) * 0.72f; }
    if (levelBallY < top) { levelBallY = top; levelBallVY = fabsf(levelBallVY) * 0.72f; }
    if (levelBallY > bottom) { levelBallY = bottom; levelBallVY = -fabsf(levelBallVY) * 0.72f; }
    display.setCursor(2, 3); display.print("LEVEL BALL");
    display.drawRoundRect(2, 13, 124, 47, 5, SH110X_WHITE);
    display.drawCircle(64, 36, 3, SH110X_WHITE);
    display.drawCircle((int)levelBallX, (int)levelBallY, 5, SH110X_WHITE);
    display.fillCircle((int)levelBallX - 1, (int)levelBallY - 1, 2, SH110X_WHITE);
    display.setCursor(2, 62); display.print("TILT TO ROLL");
    if (m - gGameStartedAt >= 30000UL) { gOverAt = m; gPlayerWon = true; }
  }
}

void handleGame() {
  poke();
  int id = server.arg("id").toInt();
  if (songActive) songStop();
  if ((id == 1 || id == 4) && (!mpuOk || !mpuDataValid)) { server.send(200, "text/plain", "NO MPU"); return; }
  if (id >= 1 && id <= 4) startGame(id); else gameId = 0;
  server.send(200, "text/plain", "OK");
}

void handleScene() {
  poke();
  if (songActive) songStop();
  playScene(server.arg("id").toInt(), false);
  server.send(200, "text/plain", "OK");
}

void handleDefaultAnim() {
  int id = server.hasArg("id") ? server.arg("id").toInt() : -1;
  if (id < 0) {
    defaultAnimOn = false;
    sceneUntil = 0;
    sceneStart = millis();
  } else if (id <= 19) {
    defaultAnimScene = (uint8_t)id;
    defaultAnimOn = true;
    scene = defaultAnimScene;
    sceneStart = millis();
    sceneUntil = 0;
    nextScene = millis() + 60000UL;
    setScreen(SCR_BUDDY);
    poke();
    if (songActive) songStop();
  } else { server.send(400, "text/plain", "BAD ID"); return; }
  saveMain();
  server.send(200, "text/plain", "OK");
}

void handleShutdown() {
  driveStop(); songActive = false; soundStop();
  saveMain();
  offAt = millis() + 2500;
  server.send(200, "text/plain", "OK");
}

void handleFactory() {
  if (server.arg("confirm") != "YES") { server.send(200, "text/plain", "NO"); return; }
  driveStop();
  for (int i = 0; i < EE_SIZE; i++) EEPROM.write(i, 0xFF);
  EEPROM.commit();
  server.send(200, "text/plain", "OK");
  delay(600);
  ESP.restart();
}

void handleSong() {
  int id = server.arg("id").toInt();
  poke();
  if (id < 0) { if (songActive) songStop(); }
  else songStart(id);
  server.send(200, "text/plain", "OK");
}

void handleLove() {
  poke();
  iLoveYou();
  server.send(200, "text/plain", "OK");
}

void handleJoke() {
  poke();
  tellJoke();
  server.send(200, "text/plain", "OK");
}

// Bangladesh culture pack. OLED uses its built-in Latin font, so text is
// intentionally Banglish; Bangla Unicode is available in the phone dashboard.
void playBanglaCulture(int id) {
  const char* oledLines[] = {
    "Shubho Noboborsho!", "Amar Bhaiyer Rokte", "Joy Bangla! Bijoy!",
    "Eid Mubarak!", "Cha ar adda?", "Bhat kheyechen?",
    "Bangladesh! Bangladesh!", "Jam e atke achi!"
  };
  id = constrain(id, 0, 7);
  poke();
  setScreen(SCR_BUDDY);
  setMood(M_HAPPY, 5000);
  showBig(oledLines[id], 4200);
  chirpHappy();
}

void handleCulture() {
  int id = server.hasArg("id") ? server.arg("id").toInt() : random(0, 8);
  playBanglaCulture(id);
  server.send(200, "text/plain", "Bangladesh culture moment!");
}



void handleSetLoc() {
  String lat = server.arg("lat"), lon = server.arg("lon");
  if (numLike(lat) && numLike(lon)) {
    strncpy(wxLat, lat.c_str(), 11); wxLat[11] = 0;
    strncpy(wxLon, lon.c_str(), 11); wxLon[11] = 0;
    String nm = server.arg("name");
    if (nm.length()) { cleanCopy(nm, wxName, 12); }
    for (char* p = wxName; *p; p++) *p = toupper(*p);
    saveLoc();
    wxValid = false;
    nextWeatherFetch = millis();
    server.send(200, "text/plain", "OK");
  } else {
    server.send(200, "text/plain", "BAD");
  }
}

void handleSetZone() {
  int i = server.arg("i").toInt();
  if (i >= 0 && i < 2) {
    String n = server.arg("name");
    cleanCopy(n, zoneName[i], 11);
    for (char* p = zoneName[i]; *p; p++) *p = toupper(*p);
    zoneOff[i] = constrain(server.arg("min").toInt(), -720, 840);
    saveZones();
  }
  server.send(200, "text/plain", "OK");
}

void handleSetTime() {
  if (server.hasArg("epoch")) {
    time_t e = (time_t)server.arg("epoch").toInt();
    bool soft = server.hasArg("soft");
    if (e > 1700000000 && (!soft || time(nullptr) < 100000)) {
      struct timeval tv = { e, 0 };
      settimeofday(&tv, nullptr);
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleRemList() {
  String j = "[";
  bool first = true;
  for (int i = 0; i < 8; i++) {
    if (!(rems[i].flags & 0x80)) continue;
    if (!first) j += ",";
    first = false;
    j += "{\"i\":" + String(i) + ",\"h\":" + String(rems[i].hour) + ",\"m\":" + String(rems[i].min) +
         ",\"d\":" + String(rems[i].days ? rems[i].days : 0x7F) + ",\"t\":\"" + String(rems[i].text) +
         "\",\"on\":" + String((rems[i].flags & 1) ? 1 : 0) + ",\"once\":" + String((rems[i].flags & 2) ? 1 : 0) + "}";
  }
  j += "]";
  server.send(200, "application/json", j);
}

void handleRemAdd() {
  char clean[21];
  cleanCopy(server.arg("text"), clean, 21);
  if (!clean[0]) strcpy(clean, "Reminder");
  int idx = addReminder(server.arg("h").toInt(), server.arg("m").toInt(),
                        (uint8_t)(server.arg("days").toInt() & 0x7F), clean, server.arg("once") == "1");
  server.send(200, "text/plain", idx >= 0 ? "OK" : "FULL");
}

void handleRemDel() {
  int i = server.arg("i").toInt();
  if (i >= 0 && i < 8) { rems[i].flags = 0; saveReminders(); }
  server.send(200, "text/plain", "OK");
}

void handleRemToggle() {
  int i = server.arg("i").toInt();
  if (i >= 0 && i < 8 && (rems[i].flags & 0x80)) { rems[i].flags ^= 0x01; saveReminders(); }
  server.send(200, "text/plain", "OK");
}

void handleTgSave() {
  String t = server.arg("token");
  String c = server.arg("chat");
  t.trim(); c.trim();
  if (t.length() && t.length() < 47) {
    strncpy(tgToken, t.c_str(), 47); tgToken[47] = 0;
    tgSynced = false;
    tgOffset = 0;
    tgClient.stop();
  }
  if (c.length() < 15) { strncpy(tgChat, c.c_str(), 15); tgChat[15] = 0; }
  saveTg();
  server.send(200, "text/plain", "OK");
}

void handleTgTest() {
  tgNotify("Hello from Desk Buddy! Telegram is working.");
  server.send(200, "text/plain", "OK");
}

void handleRestart() {
  server.send(200, "text/plain", "Restarting");
  restartAt = millis() + 800;
}

void handleGf() {
  if (server.hasArg("name")) setGfName(server.arg("name"));
  if (server.hasArg("bd")) parseMD(server.arg("bd"), gfBdMon, gfBdDay);
  if (server.hasArg("an")) parseMD(server.arg("an"), gfAnMon, gfAnDay);
  saveGf();
  server.send(200, "text/plain", "OK");
}

void handleGfShow() {
  gfShowByKey(server.arg("k"));
  server.send(200, "text/plain", "OK");
}

void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/generate_204", HTTP_GET, handleRoot);
  server.on("/hotspot-detect.html", HTTP_GET, handleRoot);
  server.on("/connecttest.txt", HTTP_GET, handleRoot);
  server.on("/ncsi.txt", HTTP_GET, handleRoot);
  server.on("/fwlink", HTTP_GET, handleRoot);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/wifi", HTTP_GET, handleWifiPage);
  server.on("/wifi/scan", HTTP_GET, handleWifiScan);
  server.on("/wifi/status", HTTP_GET, handleWifiStatus);
  server.on("/wifi/save", HTTP_GET, handleWifiSave); // backward compatibility
  server.on("/wifi/save", HTTP_POST, handleWifiSave);
  server.on("/mood", HTTP_GET, handleMood);
  server.on("/persona", HTTP_GET, handlePersona);
  server.on("/character", HTTP_GET, handleCharacter);
  server.on("/screen", HTTP_GET, handleScreen);
  server.on("/next", HTTP_GET, handleNext);
  server.on("/pet", HTTP_GET, handlePet);
  server.on("/start", HTTP_GET, handleStart);
  server.on("/stop", HTTP_GET, handleStop);
  server.on("/resume", HTTP_GET, handleResume);
  server.on("/reset", HTTP_GET, handleReset);
  server.on("/sw", HTTP_GET, handleSw);
  server.on("/random", HTTP_GET, handleRandom);
  server.on("/toggle", HTTP_GET, handleToggle);
  server.on("/weather", HTTP_GET, handleWeather);
  server.on("/say", HTTP_GET, handleSay);
  server.on("/setloc", HTTP_GET, handleSetLoc);
  server.on("/setzone", HTTP_GET, handleSetZone);
  server.on("/settime", HTTP_GET, handleSetTime);
  server.on("/rem/list", HTTP_GET, handleRemList);
  server.on("/rem/add", HTTP_GET, handleRemAdd);
  server.on("/rem/del", HTTP_GET, handleRemDel);
  server.on("/rem/toggle", HTTP_GET, handleRemToggle);
  server.on("/restart", HTTP_GET, handleRestart);
  server.on("/drive", HTTP_GET, handleDrive);
  server.on("/beep", HTTP_GET, handleBeep);
  server.on("/mode", HTTP_GET, handleMode);
  server.on("/speed", HTTP_GET, handleSpeed);
  server.on("/song", HTTP_GET, handleSong);
  server.on("/scene", HTTP_GET, handleScene);
  server.on("/defaultanim", HTTP_GET, handleDefaultAnim);
  server.on("/shutdown", HTTP_GET, handleShutdown);
  server.on("/factory", HTTP_GET, handleFactory);
  server.on("/dance", HTTP_GET, handleDance);
  server.on("/love", HTTP_GET, handleLove);
  server.on("/joke", HTTP_GET, handleJoke);
  server.on("/culture", HTTP_GET, handleCulture);
  server.on("/gf", HTTP_GET, handleGf);
  server.on("/gfshow", HTTP_GET, handleGfShow);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web server started!");
}

// ======================= 1-SECOND TICK =======================

void tick1s() {
  struct tm ti;
  bool ok = getTime(ti);

  bool wasNight = nightNow;
  nightNow = nightEnabled && ok && (ti.tm_hour >= 23 || ti.tm_hour < 6);
  if (nightNow != wasNight) oledContrast(nightNow ? 1 : 200);

  // turn the setup hotspot off once the buddy has been online for 2 minutes
  if (apMode && WiFi.status() == WL_CONNECTED && curSsid()[0]) {
    if (++apOffCount >= 600) { stopSetupAP(); apOffCount = 0; }
  } else {
    apOffCount = 0;
  }

  if (!ok) return;

  checkReminders(ti);   // custom reminders also fire at night

  // her birthday / anniversary: surprise once that day (first tick after 08:00, also if booted later)
  if (gfName[0] && ti.tm_hour >= 8 && ti.tm_hour < 22 && lastSpecialDay != ti.tm_yday) {
    int mon = ti.tm_mon + 1, day = ti.tm_mday;
    if (gfBdMon == mon && gfBdDay == day) { lastSpecialDay = ti.tm_yday; nsBegin(NS_BDAY); }
    else if (gfAnMon == mon && gfAnDay == day) { lastSpecialDay = ti.tm_yday; nsBegin(NS_ANNIV); }
  }

  if (nightNow || nsKind != NS_NONE) return;

  if (ti.tm_min == 0 && ti.tm_hour != lastChimeHour) {
    lastChimeHour = ti.tm_hour;
    char b[24];
    char tb[8];
    fmtTime(ti.tm_hour, 0, tb);
    sprintf(b, "It's %s!", tb);
    showMsg(b, 5000);
    setMood(M_DANCE, 6000);
    chime();
  }

  if (healthOn) {
    int key = ti.tm_hour * 100 + ti.tm_min;
    if (key != lastReminderKey && ti.tm_sec < 3) {
      if (ti.tm_min == 30) {
        lastReminderKey = key;
        showMsg("Drink some water!", 7000);
        setMood(M_HAPPY, 7000);
        chirpHappy();
      } else if (ti.tm_min == 50) {
        lastReminderKey = key;
        showMsg("Stretch! Rest eyes", 7000);
        setMood(M_SURPRISED, 4000);
        chirpHappy();
      }
    }
  }

  // morning weather briefing
  if (briefingOn && wxValid && ti.tm_hour == BRIEFING_HOUR && ti.tm_min == BRIEFING_MIN &&
      lastBriefDay != ti.tm_yday) {
    lastBriefDay = ti.tm_yday;
    char b[44];
    sprintf(b, "Today %d/%dC Rain %d%%", (int)lroundf(dMax[0]), (int)lroundf(dMin[0]), dRain[0]);
    showMsg(b, 12000);
    setMood(M_HAPPY, 8000);
    setScreen(SCR_BUDDY);
    tgNotify(String("Good morning! ") + fcText(0));
    chirpHappy();
  }
}

// ======================= SETUP / LOOP =======================

bool holdForSetup() {
  if (digitalRead(TOUCH_PIN) != TOUCH_ACTIVE_LEVEL) return false;
  display.clearDisplay();
  drawCentered("KEEP HOLDING", 16, 1);
  drawCentered("for WiFi setup...", 30, 1);
  display.display();
  unsigned long s = millis();
  while (digitalRead(TOUCH_PIN) == TOUCH_ACTIVE_LEVEL && millis() - s < 2500) delay(20);
  return digitalRead(TOUCH_PIN) == TOUCH_ACTIVE_LEVEL;
}

void setup() {
  Serial.begin(115200);
  randomSeed(analogRead(A0) + micros());

  pinMode(TOUCH_PIN, INPUT);
#if USE_BUZZER
  pinMode(BUZZER_PIN, OUTPUT);
#endif
  pinMode(SERVO_L_PIN, OUTPUT);
  pinMode(SERVO_R_PIN, OUTPUT);
  digitalWrite(SERVO_L_PIN, LOW);
  digitalWrite(SERVO_R_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

#if OLED_IS_SH1106
  if (!display.begin(0x3C, true)) {
#else
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
#endif
    Serial.println("OLED NOT FOUND!");
    while (true) delay(100);
  }
  display.setRotation(0);
  display.setTextWrap(false);
  oledContrast(200);
  display.setTextColor(SH110X_WHITE);
  display.clearDisplay();
  display.display();

  loadAll();
  startupAnimation();
  mpuOk = mpuInit();
  if (mpuOk) calibrateMpuFlat();
  tof.setTimeout(100);
  tofOk = tof.init();
  if (tofOk) { tof.setMeasurementTimingBudget(33000); tof.startContinuous(); }

  // WiFi is kept for the web dashboard, but never delays or writes status to boot OLED.
  bool online = connectWiFi();

  configTime(TZ_OFFSET_SECONDS, 0, "pool.ntp.org", "time.google.com");

  if (online) {
    if (MDNS.begin(HOSTNAME)) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }
  } else {
    startSetupAP();
  }
  screenMode = SCR_BUDDY;
  gameId = 0; gameMenuSelected = 0;
  setupWebServer();

  unsigned long now = millis();
  lastInteraction = now;
  nextBlink = now + 2000;
  nextDrift = now + 15000;
  nextIdleMsg = now + 30000;
  nextSwing = now + 30000;
  nextWeatherFetch = now + 6000;
  nextTgPoll = now + 12000;
  lastCycle = now;
  eyeOpen = 0.0f;

  Serial.println("DESK BUDDY READY!");
}

void loop() {
  server.handleClient();
  if (apMode) dns.processNextRequest();
  if (mdnsOn) MDNS.update();
  unsigned long now = millis();

  if (restartAt && (long)(now - restartAt) >= 0) ESP.restart();

  if (offAt) {                                   // say bye, blank the screen, deep sleep
    if ((long)(now - offAt) >= 0) { display.clearDisplay(); display.display(); ESP.deepSleep(0); }
    else { display.clearDisplay(); display.setTextColor(SH110X_WHITE); drawCentered("BYE BYE!", 18, 2); drawCentered("- _ -  zzz", 44, 1); display.display(); }
    return;
  }

  updateTouch();

  if (mpuOk && now - lastMotion >= 20) {
    lastMotion = now;
    updateMotion();
  } else if (!mpuOk && (long)(now - mpuRetryAt) >= 0) {
    mpuRetryAt = now + 3000;
    if (mpuInit()) {
      mpuOk = true;
      calibrateMpuFlat();
      Serial.println("MPU6050 RECOVERED");
    }
  }

  updateTimer();
  updateReminderAlert();
  updateMood();
  updateSwing();
  updateDreamMode();
  updateScare();
  updateScenes();
  updateNameShow();
  updateTof();
  updateDrive();
  updateDance();
  updateBattery();
  updateSound();

  if (now - lastTick >= 1000) {
    lastTick = now;
    tick1s();
  }

  if (now - lastWiFiCheck > 30000) {
    lastWiFiCheck = now;
    if (WiFi.status() != WL_CONNECTED && curSsid()[0] && !wifiConnectPending) {
      WiFi.disconnect();
      WiFi.begin(curSsid(), curPass());
    }
  }

  if (wifiConnectPending && WiFi.status() == WL_CONNECTED) {
    wifiConnectPending = false;
    wifiConnectFailed = false;
  } else if (wifiConnectPending && now - wifiConnectStart > 25000) {
    wifiConnectPending = false;
    wifiConnectFailed = true;
    WiFi.disconnect(false);
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (!mdnsOn && MDNS.begin(HOSTNAME)) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }

    // Check immediately after WiFi becomes available, then every 60 seconds.
    if (!otaCheckedThisConnection ||
        (unsigned long)(now - lastOtaCheck) >= OTA_CHECK_INTERVAL_MS) {
      otaCheckedThisConnection = true;
      lastOtaCheck = now;
      checkForUpdate();
    }

    // Weather/forecast/world-clock services are disabled in this build.

  } else {
    otaCheckedThisConnection = false;
  }

  if ((long)(now - nextIdleMsg) >= 0) {
    nextIdleMsg = now + random(35000, 80000);
    if (screenMode == SCR_BUDDY && !msgActive() && !bigActive() && idleStage() == 0 && !nightNow && !faceDown) {
      if (gfName[0] && nsKind == NS_NONE && random(0, 100) < 35) gfIdleMsg();
      else showMsg(PERSONA.idleMsg[random(0, PERSONA.idleN)], 4000);
    }
  }

  if (autoCycle && !timerRunning && !remAlertActive && nsKind == NS_NONE && screenMode != SCR_BUDDY_SELECT && now - lastCycle > 8000) {
    cycleIdx = (cycleIdx + 1) % 6;
    setScreen(CYCLE_LIST[cycleIdx]);
  }

  if (now - lastFrame >= FRAME_MS) {
    lastFrame = now;
    animationFrame++;
    renderFrame();
  }
}