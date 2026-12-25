# Dokira Connected — setup

Firmware + phone app for Dokira (ESP32-S3, GC9A01A round display, MPU6050, 1 button).

## What's in this folder

| File | What it is |
|---|---|
| `dokira_app.ino` | The firmware: motion reactions, the 4 modes, WiFi, phone app server, GIF player, calendar sync, reminders |
| `app_html.h` | The phone app, built into the firmware (generated from `app.html`) |
| `app.html` | Source of the phone app. If you edit it, regenerate `app_html.h` (see below) |
| `dokira_gifs.h` | 4 built-in GIFs (heartbeat, cyber_loading, rain, hello) |
| `dokira_fonts.h`, `dokira_logo.h`, `dokira_icon.h` | Smooth fonts, boot logo mask and home-screen icon (generated) |
| `dokira_types.h` | Shared structs for calendars, reminders and events |
| `partitions.csv` | 16 MB flash layout: 3 MB firmware, ~12.9 MB LittleFS |

The generator scripts for the GIFs and fonts are in [`../../tools`](../../tools).

## 1. Install libraries (Arduino IDE → Library Manager)

- **TFT_eSPI** (you already have it)
- **AnimatedGIF** by Larry Bank
- **ArduinoJson** by Benoit Blanchon (version 7.x)

WiFi, WebServer, LittleFS, HTTPClient, Preferences, DNSServer and ESPmDNS come with the ESP32 board package.

## 2. TFT_eSPI fonts

In your TFT_eSPI `User_Setup.h`, make sure these lines are present (not commented out):

```cpp
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT7   // optional: 7-segment digits for the clock
#define SMOOTH_FONT
```

Without them, messages, reminders and the boot screen show no text.

## 3. Board settings (Tools menu)

- Board: **ESP32S3 Dev Module**
- PSRAM: **Disabled** (GPIO 35/36 are used by the display)
- Flash Size: **16MB (128Mb)** (your module is N16R8)
- Partition Scheme: **8M with spiffs (3MB APP/1.5MB SPIFFS)**. The sketch folder's own `partitions.csv` replaces this layout automatically and gives about 12.9 MB for GIFs; the menu choice only sets the 3 MB firmware size limit.

Changing the partition layout erases saved GIFs and settings. The first boot after the change formats the storage, which can take up to a minute.

If you ever use a board with less than 16 MB of flash, delete `partitions.csv` from the folder and pick a partition scheme in the Tools menu instead.

## 4. First boot

1. Upload. Keep Dokira still for a second while it boots (gyro calibration).
2. The screen says **Join WiFi: Dokira-Setup**. On your iPhone, join that WiFi.
   The setup page should pop up by itself. If it doesn't, open Safari and go to `192.168.4.1`.
3. Settings → Scan → pick your WiFi → enter the password → **Save & restart**.
4. Dokira restarts and shows its address on screen.
   Put your phone back on the same WiFi and open **http://dokira.local** (or the IP address shown).
5. iPhone: Share → **Add to Home Screen**. It now opens like an app.

Android: same steps in Chrome. If `dokira.local` doesn't open, use the IP address.

You can also use your phone's hotspot as Dokira's WiFi.

**To change Dokira's WiFi later:** hold its button while plugging it in (or pressing RESET). It starts in setup mode again.

**Dokira's own WiFi:** Dokira always broadcasts a WiFi called **Dokira** (password `dokira123`). Join it from your phone and open `http://192.168.4.1` to use the app anywhere. Calendar links sync only while Dokira is also on a WiFi with internet.

**College / hostel WiFi** usually blocks devices from talking to each other, so the app can't reach Dokira there. Use your phone's hotspot (iPhone: turn on Maximize Compatibility).

## 5. Calendars

Reminders tab → Calendars → **Add a calendar**. Paste the calendar's private iCal link:

- **Google:** calendar.google.com on a computer → Settings → pick the calendar → Integrate calendar → *Secret address in iCal format*
- **iCloud:** iPhone Calendar → Calendars → (i) next to the calendar → Public Calendar → Share Link
- **Outlook:** outlook.com → Settings → Calendar → Shared calendars → Publish a calendar → ICS link

Each calendar has its own on/off switch, so you choose what Dokira shows.
Dokira checks your calendars every 15 minutes (tap Sync to check now) and looks 48 hours ahead.

Calendar limits:
- Times with a time zone (TZID) are treated as your own time zone.
- "Every 2nd Monday of the month"-style rules only show the first date.

## 6. Button

| Press | Action |
|---|---|
| Tap | Next mode. Also dismisses a reminder, or stops a GIF or message |
| Double tap | Poke |
| Triple tap | Tilt-to-look on/off |
| Hold 1.5 s | Sleep / wake |

## Editing the app

After changing `app.html`, regenerate the header:

```bash
python3 -c "h=open('app.html').read(); open('app_html.h','w').write('#pragma once\n#include <Arduino.h>\nconst char APP_HTML[] PROGMEM = R\"rawliteral(' + h + ')rawliteral\";\n')"
```

## Troubleshooting

- **"Storage FAILED" in Serial Monitor:** pick a partition scheme with SPIFFS (step 3).
- **GIF colours look scrambled:** set `GIF_SWAP = false` near the top of the sketch.
- **GIF only shows its centre:** it's bigger than 240×240. Resize it (e.g. ezgif.com/resize) before uploading.
- **Calendar says HTTP 404:** the link was copied incompletely, or the calendar's sharing was turned off.
- **Reminders don't fire:** open the app once so Dokira gets the time, and check Settings → Device → Time.
