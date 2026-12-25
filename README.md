# Dokira: an ESP32-S3 Desk Companion with a Phone App

**ESP32-S3 • GC9A01 round TFT • MPU6050 IMU • FreeRTOS • LittleFS • Wi-Fi web app • C/C++ (Arduino)**

Dokira is a pair of animated eyes on a 1.28-inch round display. It reacts to how you handle it:

- **Shake it:** it gets angry.
- **Spin it:** it gets dizzy.
- **Tilt it:** the eyes look that way.
- **Leave it still:** it falls asleep.

It also has five modes, plays GIFs you upload, shows messages and calendar reminders, and is controlled from a phone web app that the ESP32 serves itself. There is no app store and no cloud.

- **Project page, with video clips of every reaction:** https://bg0710.github.io/projects/dokira.html
- **Technical report:** [`docs/Dokira_Technical_Report.pdf`](docs/Dokira_Technical_Report.pdf)

![Dokira prototype](media/photos/prototype.jpg)

| | | |
|:-:|:-:|:-:|
| ![Clock mode](media/photos/clock.jpg) | ![Love mode](media/photos/love.jpg) | ![Focus timer](media/photos/focus_timer.jpg) |
| Clock | Love | Motivation (25-min focus ring) |
| ![Music mode](media/photos/music_eq.jpg) | ![GIF playback](media/photos/gif_playback.jpg) | ![Boot logo](media/photos/boot_logo.jpg) |
| Music (equaliser ring) | A GIF uploaded from the phone | Boot screen |

---

## Features

- **Flicker-free rendering:** every frame is drawn into one 240 × 240, 16-bit sprite (115 KB) and pushed to the display in one transfer. The eyes are drawn procedurally (rounded 84 px eyes, highlight, pupil), eased every frame, and blink at random intervals. Text uses anti-aliased fonts.
- **Motion reactions (MPU6050 over I²C, gyro bias calibrated at boot):**

  | Gesture | Rule | Reaction |
  |---|---|---|
  | Shake | 3 jerk spikes > 1.2 g within 700 ms | Angry, then calming |
  | Spin | Gyro > 300 °/s for 0.7 s continuously | Dizzy (eyes roll, stars, sweat) |
  | Tilt | Smoothed gravity vector vs. a rest pose captured at boot | Eyes and face follow the tilt; they re-centre when it's held still |
  | Still 60 s | No jerk > 0.15 g or rotation > 30 °/s | Sleepy, then asleep (Zzz); moving it wakes it |
  | Bobbing | Gentle jerks 300–1000 ms apart | In Music mode the beat locks to your tempo |

- **Five modes:**
  - **Normal:** blinks, looks around, follows tilt, sleeps when left alone.
  - **Music:** an equaliser ring, floating notes, and a 112 BPM beat or your bobbing tempo.
  - **Love:** heart-eyes, blush and floating hearts.
  - **Motivation:** a 25-minute focus ring, a pep talk every 30 s, and confetti at the end.
  - **Clock:** time, date and a seconds ring.
- **One-button control:**

  | Press | Action |
  |---|---|
  | Tap | Next mode (also dismisses a reminder, or stops a GIF or message) |
  | Double tap | Poke |
  | Triple tap | Tilt-to-look on/off |
  | Hold 1.5 s | Sleep / wake |

- **Phone web app** at `http://dokira.local`:
  - **Networking:** joins your Wi-Fi and also runs its own access point (`Dokira`). A captive-portal DNS pops up the app when you join, and mDNS provides the `dokira.local` name.
  - **API:** a 22-endpoint JSON REST API for modes, reactions, messages, GIFs, config, reminders, time and Wi-Fi setup.
  - **Live mirror:** the app redraws Dokira's current face as SVG every 3 s.
- **GIFs from flash:**
  - **Storage:** a custom partition table gives about 12.9 MB of LittleFS on the 16 MB module.
  - **Upload:** GIFs are streamed to flash in chunks from the phone.
  - **Playback:** decoded with AnimatedGIF straight into the sprite.
  - **Built-in:** four GIFs are compiled into the firmware.
- **Calendar reminders:**
  - **Sources:** up to 5 private iCal links (Google, iCloud, Outlook) plus 24 reminders of your own.
  - **Streaming parser:** calendar files are read as they download rather than loaded whole. The parser handles repeating events, excluded dates, moved occurrences and cancelled events, and keeps the next 48 hours.
  - **No stalls:** sync runs every 15 minutes as a FreeRTOS task on the second core, with a mutex around the shared event list, so the animation never stalls.

## Hardware

| Part | Connection |
|---|---|
| ESP32-S3 WROOM-1 N16R8 (16 MB flash) | USB |
| GC9A01A 1.28″ 240 × 240 round TFT | SPI: SCL→36, SDA→35, DC→5, CS→10, RST→3V3, VCC→3V3 |
| MPU6050 | I²C: SDA→8, SCL→9 (address 0x68), VCC→3V3 |
| Push-button | GPIO 4 → GND (internal pull-up) |

GPIO 35/36 are shared with the module's octal PSRAM, so **PSRAM must be disabled**.

## Repository structure

```
firmware/dokira_app/
  dokira_app.ino     firmware: motion, modes, rendering, Wi-Fi, web API, GIF player, calendar sync, reminders
  app.html           phone app source
  app_html.h         phone app embedded in the firmware (generated from app.html)
  dokira_types.h     shared structs (calendars, reminders, events)
  dokira_gifs.h      4 built-in GIFs
  dokira_fonts.h     smooth fonts (Playfair Display, Jost — SIL OFL 1.1)
  dokira_logo.h      boot logo alpha mask
  dokira_icon.h      home-screen icon
  partitions.csv     16 MB layout: 3 MB app, ~12.9 MB LittleFS
  SETUP.md           full build, first-boot and troubleshooting guide
tools/
  make_gifs.py       draws the built-in GIFs
  make_fonts.py      converts TTF fonts to TFT_eSPI smooth-font data
media/
  photos/, clips/    photos and short clips of the device and app
docs/
  Dokira_Technical_Report.pdf   technical report for this version (LaTeX source in report_source/)
docs/first-prototype/
  technical report and diagrams of the first version (display, IMU and LittleFS frames, before the Wi-Fi app)
```

## Build

1. In Arduino IDE, install **TFT_eSPI**, **AnimatedGIF** (Larry Bank) and **ArduinoJson** 7.x.
2. In TFT_eSPI's `User_Setup.h`, enable `LOAD_GLCD`, `LOAD_FONT2`, `LOAD_FONT4` and `SMOOTH_FONT`.
3. Choose these board settings:
   - Board: **ESP32S3 Dev Module**
   - PSRAM: **Disabled**
   - Flash: **16 MB**
   - Partition scheme: any with SPIFFS. The sketch's own `partitions.csv` replaces it.
4. Open `firmware/dokira_app/dokira_app.ino` and upload. Keep Dokira still while it boots (gyro calibration).
5. On your phone, join the Wi-Fi network **Dokira-Setup**, pick your home Wi-Fi in the app, then open `http://dokira.local`.

See [`firmware/dokira_app/SETUP.md`](firmware/dokira_app/SETUP.md) for the full guide, calendar links and troubleshooting.

## Author

**Bhargab Gogoi**, M.Tech Smart Electric Grid, NIT Warangal · [Portfolio](https://bg0710.github.io) · [LinkedIn](https://www.linkedin.com/in/bg07/)
