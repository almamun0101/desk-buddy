DeskBuddy v4.3 – iPhone Input + Sleep Dream Update

Files:
- DeskBuddy_v4_3_IPHONE_DREAM_UPDATE.ino
- web_pages.h

Keep both files in the same Arduino sketch folder and open the .ino file.

Changes:
- All dashboard and WiFi setup text inputs/selects/textareas use minimum 16px font-size to prevent iPhone Safari focus zoom.
- During idle sleep mode, Buddy occasionally shows a short dream message or plays one of the built-in buzzer melodies with OLED face-bounce animation.
- Dream events do not reset the idle timer or leave the Buddy screen.
- Night quiet-hours, active timers, reminders, drive mode, face-down and held states suppress dream events.

Note:
The current hardware sound output is a buzzer, so songs are electronic melodies, not human voice singing. Spoken voice requires a compatible audio playback/speech module and speaker.


BANGLADESH CULTURE PACK (v4.5 patch)
------------------------------------
New local HTTP endpoint:
  http://buddy.local/culture
  http://buddy.local/culture?id=0..7

Telegram commands:
  /culture          Random Bangladesh culture moment
  /bangla           Same as /culture
  /bangla 0         Pohela Boishakh greeting
  /bangla 1         Ekushey / Language Martyrs tribute
  /bangla 2         Victory Day greeting
  /bangla 3         Eid greeting
  /bangla 4         Cha and adda
  /bangla 5         Dhakaiya-style greeting
  /bangla 6         Bangladesh cricket cheer
  /bangla 7         Dhaka traffic joke

The ESP8266 OLED font in this project is a built-in Latin font and does not
render Bangla Unicode glyphs. Therefore the OLED messages use Banglish /
English transliteration. Telegram and the phone browser can display Bangla
Unicode normally. This patch adds the firmware endpoint and Telegram commands;
it does not add a new dashboard button.


DESKBUDDY v4.6 - BANGLA CULTURE + RINGTONES
-------------------------------------------
The Home tab now includes:
- Bangla culture buttons (Pohela Boishakh, Ekushey, Victory Day, Eid,
  Cha Adda, Bangla greetings, cricket and Dhaka traffic).
- Bangla songs / patriotic ringtone choices:
  * Amar Sonar Bangla - short buzzer-friendly instrumental motif.
  * Joy Bangla! - original patriotic fanfare (not a recording of a song).

Use the Home tab in the DeskBuddy web dashboard. These options call the
existing /culture endpoint and the expanded /song endpoint; Telegram is
not required.

Audio note:
- These are synthesized buzzer tones, not vocal recordings or MP3 audio.
- A passive buzzer gives the best melody output. An active buzzer may only
  click/beep and cannot reproduce pitches accurately.
- The national anthem selection is a short simplified melody for the buzzer,
  not a full arrangement.


DESKBUDDY v4.7 - AMAR SONAR BANGLA EXPERIENCE
--------------------------------------------
- The Amar Sonar Bangla ringtone now uses smoother legato pitch transitions.
- Buddy changes expression with the anthem phrases: Love -> Happy -> Dance -> ILY.
- A waving Bangladesh flag artwork appears on the OLED while this ringtone plays.
- Sound timing and animation remain non-blocking; the existing 25 FPS display loop is retained.

Note: The OLED is monochrome, so the flag artwork is rendered in monochrome shapes.
The buzzer plays a synthesized instrumental motif, not a vocal recording. A passive
buzzer is required for accurate pitches; an active buzzer cannot play melodies smoothly.


DESKBUDDY v4.8
--------------
- One tap now does the job of the screen you are on; pet/moods only on Buddy screen.
- Buddy messages and mood sounds no longer appear on other screens.
- 6 on-screen dance styles with arms, feet and music bars.
- Full screen waving flag for Amar Sonar Bangla.
- Dashboard: new look, screen help card.
- Buzzer anthem notes are unchanged (short simplified motif, not checked against official notation).

v4.9: phone audio player removed; city search for weather (phone needs internet); smoother app animations.

v5.0: 8 OLED animation scenes (app buttons, plus automatic silent ones by time of day); duplicate anthem card removed.

v5.1: kid/funny scenes, star rhyme and birthday cake with their songs, shut down (deep sleep) and factory reset.

v5.2: automatic time-of-day animations from the city's sunrise/sunset; app header greeting.

v5.3: weather uses plain HTTP, shows the error reason, retries every 30 s after a failure.

v5.4: default WiFi "SweetHome 2"; touch sensor moved to D5.

v5.5: Mini Buddy screen (small body, time, date/weather/city; sides swap every 8 s or on tap).

v5.6: 5 new scenes, Funny/Hero/Baby personalities, Catch and Jump games, tilt left/right scared reaction.

v6.0: app has 3 themes, moving background, smart suggestion card, 3 phone games.

DESKBUDDY v6.1 - SCREEN-ISOLATED CONTROLS + LEVEL + BUDDY SELECTOR
-----------------------------------------------------------------
- MPU6050 is still sampled on every screen, but lift/shake/freefall/tilt
  reactions and automatic Buddy mood updates run only on the Buddy screen.
- Weather, Forecast and World Clock are removed from the OLED screen cycle;
  weather fetching is disabled in this firmware build.
- Double-tap advances through the user-facing screens without Weather,
  Forecast or World Clock.
- Long-press on Buddy opens the Buddy Selector. Tilt left/right to preview
  the seven personalities; tap once to select. Each personality retains the
  existing mood/expression animation system.
- The Level screen opens in the large bubble-level view. The bubble uses
  approximate flat offsets measured for the chip-down / pins-rear mounting.
  The display shows LEVEL 0 / FLAT when the readings are close to zero.
- On the Focus screen while stopped, tilt left/right adjusts by 1 minute;
  tilt up/down adjusts by 5 minutes. A tap starts/pauses the timer.
- On Reminders, tilt left/right changes the visible reminder page.

Hardware / calibration note:
The MPU flat offsets are starting values, not a factory calibration. Place
DeskBuddy on a genuinely level surface and check the bubble. If it does not
center, adjust levelZeroX and levelZeroY near the runtime-state declarations.
The previously supplied Front-Down reading duplicated the Flat reading, so
that direction was not independently verified. Confirm axis directions on
your physical unit before relying on the Level as a measuring instrument.

Build note:
This archive contains one Arduino .ino file plus web_pages.h in the same
sketch folder. It has not been compiled against your locally installed
ESP8266 board package and libraries in this environment; compile in Arduino
IDE and share the first error block if your installed library versions differ.


V6.2 - ALWAYS-ON DEFAULT SCREEN ANIMATION
- Settings > Default Screen Animation lets you select any of the 20 built-in OLED scenes.
- Selected animation runs continuously on the Buddy home screen and is saved in EEPROM, so it remains selected after restart.
- Choose "Off — show normal emotion face" to restore the normal animated emotion face.
- The selected home animation is not interrupted by automatic mood swings or random/time-based scenes.
- Games and modal alerts/messages can temporarily take screen priority; the selected animation resumes afterwards.


V6.3 - MPU6050 AXIS FIX + GRAVITY BALL + PERSONAS
------------------------------------------------
- Keeps the user's exact chip-down / pins-rear physical axis mapping:
  Screen X = Sensor Y; Screen Y = -Sensor X.
- Uses supplied flat calibration X=0.38, Y=0.48, Z=-9.54 m/s^2
  converted to g for the MPU6050 +/-2g accelerometer scale.
- MPU initialization now verifies WHO_AM_I and configures clock, DLPF,
  and accelerometer range. Failed reads are ignored; repeated failures
  mark the sensor unavailable instead of injecting false zero readings.
- Adds a 2-axis Gravity Ball game with acceleration, damping, and
  bouncing against all four OLED borders. Dashboard: Games > Gravity Ball.
- Adds Ghost and Ozmo selectable personalities to the existing Buddy Selector.
- Gravity Ball and Catch require a valid MPU6050 sample.

Calibration note: the supplied X/Y/Z values are used as the flat reference.
If the physical unit's reported axes or sign differ from the stated mapping,
verify wiring/orientation before changing any axis constants.


V6.4 UPDATE
- Gravity Ball is now a standalone OLED screen, not a game.
- Removed game controls/cards and the Network OLED screen.
- Boot shows only the BUDDY boot animation; MPU6050 settles for 1.3s then flat-calibrates.
- WiFi remains available for the web dashboard but does not show boot status or block for a long connection wait.
- Physical axes remain fixed: Screen X = Sensor Y; Screen Y = -Sensor X.
- Front-up tilt produces the scared face looking down; left/right reactions are retained.


V6.5 changes:
- Removed phone mini-games from dashboard. Gravity Ball remains its own OLED screen.
- Removed Telegram dashboard controls and background polling/notifications.
- Expanded character selector to Cheery, Sassy, Lazy, Nerdy, Funny, Hero, Baby, Ghost and Ozmo.
- Added emotion-specific OLED character silhouettes/accessories.
- Fixed animation priority so manually selected scenes override the persistent default animation for their playback window; scene timers restart cleanly on selection.


V6.6 UPDATE
- Removed Drive/Car dashboard tab and user screen navigation option (servo drive code remains dormant for compatibility).
- Removed Firmware Update controls and OTA web update entry points.
- Added Alarm & Reminders section (daily or one-time audible alerts).
- Added independent character appearance setting: Buddy, Ghost, Cozmo robot, Female.
- Character selection persists after reboot and does not replace the emotion/personality system.
- Emotion sounds replay when the same emotion is selected again; Happy/Sad and other mood sound patterns are retained.


V6.7 - GAME HUB (GRAVITY BALL REMOVED)
- Replaces the standalone Gravity Ball screen with a four-game hub.
- Games: Catch Star, Jump Run, Tap Rush, and Level Balance.
- Tilt left/right to select a game; tap to start. Tap to jump in Jump Run and tap the target in Tap Rush.
- Preserves the existing MPU6050 calibration and physical axis mapping.

V6.8 EXIT BEHAVIOR
- The game-over screen keeps an explicit EXIT choice.
- Choosing EXIT returns to the Game Hub game-selection options; it does not leave the Game Hub or return to the robot home screen.


V6.9 GAME HUB INPUT + LEVEL BALL UPDATE
- LEVEL BALANCE option replaced with LEVEL BALL mini-game.
- Level Ball uses both MPU6050 tilt axes and bounces off the OLED playfield border.
- Game Hub tilt moves the highlighted option.
- Single tap confirms/highlights the current option.
- Double tap opens/starts the highlighted game.
- Moving the selection with tilt clears the prior single-tap confirmation.
- The established MPU6050 mapping is preserved: screen X = Sensor Y; screen Y = -Sensor X.


V7.0 GAME HUB TAP BEHAVIOR
- Tilt left/right: move through Game Hub options.
- Single tap: immediately opens/starts the highlighted game.
- Double tap: exits Game Hub to the next available robot mode/screen (using the existing visible-screen order).
- Double tap does not start a game.


V7.0 maintenance package
------------------------
- Sketch filename and folder name now match for Arduino IDE.
- Removed unreachable, unregistered legacy OTA handler and dormant updater
  implementation. The V7.0 UI/README had already removed firmware update
  controls; leaving the unused updater code created dead code and retained
  an insecure TLS setInsecure() update path.
- Removed a duplicate gameId initialization in setup().
- Kept web_pages.h alongside the sketch.

Build validation:
- Static source review completed.
- This package was NOT compiled in this environment because the ESP8266
  Arduino core and required libraries/board toolchain were not installed.
- Compile with ESP8266 core 3.x and the libraries listed above. If Arduino IDE
  reports an error, send the first complete error block and selected board
  settings.
