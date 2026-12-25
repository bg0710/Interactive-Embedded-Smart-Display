// =====================================================
// DOKIRA — CONNECTED  (motion brain + modes + phone app)
// ESP32-S3  |  GC9A01A ROUND DISPLAY (240×240)  |  MPU6050  |  1 BUTTON
//
// PHONE APP  (iPhone Safari / Android Chrome)  →  http://dokira.local
//   control modes + reactions · custom text · GIF library + upload
//   calendars (Google / iCloud / Outlook iCal links) · manual reminders
//   First boot: join WiFi "Dokira-Setup" and pick your home WiFi.
//
// LIBRARIES (Library Manager): TFT_eSPI, AnimatedGIF (Larry Bank), ArduinoJson (v7)
// BOARD: ESP32S3 Dev Module · Partition Scheme with SPIFFS/FATFS ≥ 1.5 MB · PSRAM disabled
//
// MODES (tap the button to cycle)  NORMAL → MUSIC → LOVE → MOTIVATION
//   NORMAL      blink, look around, tilt-to-look, auto-sleep
//   MUSIC       Groove → Hype → Spin → Chill. Bounces to a beat; bob Dokira
//               to a song and it locks onto YOUR tempo
//   LOVE        Dreamy → Heart-eyes → Shy (blush) → Float, heartbeat pulse
//   MOTIVATION  focus timer ring (FOCUS_MINUTES), pep-talk every PUMP_EVERY,
//               celebration with confetti when the session completes
//
// REACTIONS (work on top of every mode, then return to it)
//   IDLE      blink + look around; TILT → eyes look toward the tilt
//   SHAKE     → ANGRY (held while shaking) → CALMING → IDLE
//   SPIN      → DIZZY (eyes roll, stars, sweat) → CALMING → IDLE
//   STILL 60s → SLEEPY (droopy) → SLEEP (Zzz)
//   MOVE while auto-asleep → WAKE (startled, looks around) → IDLE
//   SHAKE while asleep     → ANGRY ("you woke me up")
//
// BUTTON (GPIO 4 ─ button ─ GND, diagonal legs)
//   tap        → next mode  (wakes it if asleep, annoys it more if angry)
//   double tap → poke: NORMAL happy ^_^ | MUSIC hype | LOVE heart-eyes | MOTIVATION pep talk
//   triple tap → tilt-to-look ON/OFF (turning ON sets current pose as "straight")
//   hold 1.5s  → put to sleep (only button or shake wakes it)
//
// TEXT (motivation mode) needs fonts in TFT_eSPI User_Setup.h:
//   #define LOAD_GLCD   and   #define LOAD_FONT2
//
// WIRING
//   Display  VCC→3V3  GND→G  SCL→36  SDA→35  DC→5  CS→10  RST→3V3
//   MPU6050  VCC→3V3  GND→G  SCL→9   SDA→8   (AD0, XDA, XCL, INT open)
//   Button   one leg→GPIO 4, diagonal leg→G
// =====================================================

// File system + web server MUST come before TFT_eSPI (TFT_eSPI hides fs::File / fs::FS)
#include <FS.h>
#include <LittleFS.h>
using fs::FS;
using fs::File;
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <AnimatedGIF.h>
#include <time.h>
#include <sys/time.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <Wire.h>
#include "dokira_types.h"
#include "dokira_gifs.h"
#include "dokira_logo.h"
#include "dokira_icon.h"
#include "dokira_fonts.h"
#include "app_html.h"

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);

// =====================================================
// PINS
// =====================================================

#define I2C_SDA   8
#define I2C_SCL   9
#define MPU_ADDR  0x68
#define BTN_PIN   4

// =====================================================
// TUNING
// =====================================================

const bool  FULL_SEQUENCE  = false;   // shake: ANGRY→DIZZY→ANNOYED→CALMING
const bool  DEBUG_SENSOR   = false;   // print jerk / gyro / tilt to Serial
const bool  DEBUG_TILT     = false;   // print raw accel + tilt

// shake
const float JERK_THRESHOLD = 1.2f;    // g change between samples = one spike
const int   SPIKES_NEEDED  = 3;
const unsigned long SPIKE_WINDOW = 700;
const unsigned long SPIKE_GAP    = 60;
const unsigned long ANGRY_MIN    = 2500;
const unsigned long ANGRY_HOLD   = 3500;   // after the LAST shake

// spin
const float SPIN_DPS = 300.0f;             // rotation speed that counts as spinning
const unsigned long SPIN_TIME  = 700;      // must spin continuously this long
const unsigned long DIZZY_MIN  = 3000;
const unsigned long DIZZY_HOLD = 2000;     // after the LAST spin

// tilt-to-look  (flip these if eyes look the wrong way)
const bool  SWAP_XY  = false;
const bool  INVERT_X = false;
const bool  INVERT_Y = false;
const float TILT_GAIN_X = 45.0f;           // px per unit tilt (~0.5 at 30°)
const float TILT_GAIN_Y = 25.0f;
const float FACE_SHIFT  = 1.2f;            // whole face moves this × tilt (0 = pupils only)
const float MOUTH_SHIFT = 0.6f;            // mouth follows less → slight depth/parallax

// sleep
const float MOTION_JERK = 0.15f;           // anything above = "moving"
const float MOTION_DPS  = 30.0f;
const unsigned long SLEEP_AFTER = 60000;   // still this long → sleepy
const unsigned long SLEEPY_DUR  = 5000;    // droopy before fully asleep

// other phase timings
const unsigned long ANNOYED_DUR = 3000;
const unsigned long CALMING_DUR = 3000;
const unsigned long WAKE_DUR    = 1400;
const unsigned long HAPPY_DUR   = 1800;

// music
const float BPM_DEFAULT = 112.0f;          // tempo when you're not bobbing it
const float BOB_JERK    = 0.35f;           // gentle bob = one beat (shake is 1.2)

// motivation
const unsigned long FOCUS_MINUTES = 25;    // focus ring length (try 1 for testing)
const unsigned long PUMP_EVERY    = 30000; // pep talk interval (ms)
const char* PEP_TALK[] = { "YOU GOT THIS", "KEEP GOING", "STAY FOCUSED",
                           "ONE MORE STEP", "PROUD OF YOU", "ALMOST THERE" };
const int PEP_COUNT = 6;

// GIF colours look scrambled? flip this
const bool GIF_SWAP = true;

// button
const unsigned long DEBOUNCE   = 25;
const unsigned long LONG_PRESS = 1500;
const unsigned long DOUBLE_GAP = 350;

// =====================================================
// PHASES  (enum at top — Arduino prototype pre-scan)
// =====================================================

enum Phase { ANGRY, DIZZY, ANNOYED, CALMING, IDLE, SLEEPY, SLEEP, WAKE, HAPPY };
enum Mode  { M_NORMAL, M_MUSIC, M_LOVE, M_MOTIV, M_CLOCK };
#define MODE_COUNT 5

// sub-phases inside each mode
enum { MU_GROOVE, MU_HYPE, MU_SPIN, MU_CHILL };
enum { LV_DREAMY, LV_HEARTEYES, LV_SHY, LV_FLOAT };
enum { MO_FOCUS, MO_PUMP, MO_CHEER };

const unsigned long MUSIC_SUB_DUR[] = { 8000, 6000, 6000, 8000 };
const unsigned long LOVE_SUB_DUR[]  = { 6000, 6000, 5000, 6000 };

int currentMode = M_NORMAL;
int modeSub     = 0;
unsigned long modeSubStart = 0;
unsigned long bannerUntil  = 0;     // mode icon shown after switching

// per-frame look flags (set by the active mode, reset every frame)
bool  happyEyes   = false;
bool  heartPupils = false;
float heartSize   = 14;
float blushAmt    = 0;
bool  faceDirect  = false;          // music: snap face to beat instead of easing

// music beat engine
unsigned long beatInterval = (unsigned long)(60000.0f / BPM_DEFAULT);
unsigned long lastBeat     = 0;
unsigned long lastBobTime  = 0;
unsigned long beatCount    = 0;
float beatEnv = 0;                  // 1.0 on the beat, decays
float eq[28];                       // rim equaliser bars

// overlays (phone app)
enum { OV_NONE, OV_TEXT, OV_GIF, OV_REMIND };
int  overlay = OV_NONE;
int  overlayBeforeRemind = OV_NONE;
char ovText[121] = "";
unsigned long ovTextUntil = 0;
unsigned long ovTextStart = 0;
char remTitle[64] = "", remSub[40] = "";
uint32_t remColor = 0x8CFFFF;
unsigned long remStart = 0;

// GIF player
AnimatedGIF gif;
bool gifOpen = false, gifBuiltin = false;
char gifName[40] = "";
int  gifOffX = 0, gifOffY = 0;
unsigned long gifNextFrame = 0;

// motivation
unsigned long focusStart = 0;
unsigned long lastPump   = 0;
int pepIndex = 0;

Phase currentPhase = IDLE;
unsigned long phaseStart     = 0;
unsigned long lastShakeTime  = 0;
unsigned long lastSpinTime   = 0;
unsigned long lastMotionTime = 0;
bool dizzyFromSpin = false;
bool manualSleep   = false;
bool tiltEnabled   = true;

// =====================================================
// EYE STATE
// =====================================================

float eyeOpen     = 1.0f;
float blinkMul    = 1.0f;
float displayOpen = 1.0f;

float pupilX = 0, pupilY = 0;
float targetPX = 0, targetPY = 0;

bool  blinking   = false;
bool  blinkClose = true;
unsigned long blinkTimer = 0;
unsigned long nextBlink  = 3000;
unsigned long lookTimer  = 0;

int   shakeX = 0, shakeY = 0;
float dizzyAngle  = 0;
float squiggleAmp = 0;

// =====================================================
// SENSOR STATE
// =====================================================

bool  mpuOK  = false;
bool  primed = false;
float prevAx = 0, prevAy = 0, prevAz = 0;
float gBiasX = 0, gBiasY = 0, gBiasZ = 0;

float fastX = 0, fastY = 0;      // smoothed gravity direction (normalised)
float restX = 0, restY = 0;      // "looking straight" pose (boot / double tap)
bool  recaptureRest = false;
float tiltX = 0, tiltY = 0;      // pupil offset from tilt (px)
float faceX = 0, faceY = 0;      // whole-face offset (px), smoothed
float faceTX = 0, faceTY = 0;    // target face offset

int   spikeCount = 0;
unsigned long firstSpikeTime = 0, lastSpikeTime = 0;
unsigned long spinStart = 0;

// =====================================================
// PARTICLES: smoke puffs, sweat, stars, Zzz
// =====================================================

struct Puff { float x, y, r, alpha; };
#define MAX_PUFFS 12
Puff puffs[MAX_PUFFS];
int  puffCount = 0;
unsigned long puffTimer = 0;

struct Sweat { float x, y, vy, alpha; };
Sweat sweats[2] = { { -30, -20, 0.8f, 1.0f }, { 32, -15, 1.0f, 0.7f } };

struct Star { float angle; float radius; float speed; };
Star stars[3] = { { 0.0f, 44, 1.2f }, { 2.1f, 48, -0.9f }, { 4.2f, 46, 1.0f } };

struct Zz { float x, y, s; };
#define MAX_ZZ 4
Zz zz[MAX_ZZ];
int zzCount = 0;
unsigned long zzTimer = 0;

struct Note  { float x, y, vx, vy, life; };
#define MAX_NOTES 8
Note notes[MAX_NOTES];
int  noteCount = 0;

struct HeartP { float x, y, vy, s, ph; };
#define MAX_HEARTS 8
HeartP hearts[MAX_HEARTS];
int  heartCount = 0;
unsigned long heartTimer = 0;

struct Conf { float x, y, vx, vy; uint8_t c; };
#define MAX_CONF 30
Conf confetti[MAX_CONF];
int  confCount = 0;

// =====================================================
// HELPERS
// =====================================================

inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return spr.color565(r, g, b); }
inline float lerpF(float a, float b, float f) { return a + (b - a) * f; }

// forward declarations (keeps the Arduino pre-scan happy)
void drawHeart(int cx, int cy, int s, uint16_t c);
void drawModeMouth(int mx, int my);
void onBeat();
void stopGif();
void stopOverlay();
void dismissReminder();
void updateOverlayFace();
void drawOverlay();
void updateClock();
void drawClockFx();
void drawNote(int x, int y, int s, uint16_t c);

void startBlink() { blinking = true; blinkClose = true; }

// ---------------- display fonts ----------------
// Smooth (anti-aliased) fonts when TFT_eSPI has SMOOTH_FONT on, built-in fonts otherwise.
const uint8_t* curFont = nullptr;

void plainFont(int n)
{
#ifdef SMOOTH_FONT
    if (curFont) { spr.unloadFont(); curFont = nullptr; }
#endif
    spr.setTextFont(n);
}

void textFont(const uint8_t* smooth, int fallback)
{
#ifdef SMOOTH_FONT
    if (curFont != smooth) { spr.loadFont(smooth); curFont = smooth; }
#else
    spr.setTextFont(fallback);
#endif
}

void enterPhase(Phase p)
{
    currentPhase = p;
    phaseStart   = millis();
    if (p == IDLE) { blinkTimer = millis(); nextBlink = random(1500, 3500); }
}

// =====================================================
// MODE ENGINE
// =====================================================

void setSub(int s) { modeSub = s; modeSubStart = millis(); }

void spawnNote()
{
    if (noteCount >= MAX_NOTES) return;
    bool left = random(2);
    notes[noteCount++] = { left ? (float)random(25, 55) : (float)random(185, 215),
                           150.0f, left ? -0.25f : 0.25f, -1.2f, 1.0f };
}

void onBeat()
{
    lastBeat = millis();
    beatEnv  = 1.0f;
    beatCount++;
    for (int i = 0; i < 28; i++) eq[i] = (float)random(3, 15);
    if (modeSub == MU_HYPE || (beatCount % 2 == 0 && modeSub != MU_CHILL) || beatCount % 4 == 0)
        spawnNote();
}

void setMode(int m)
{
    currentMode = m;
    setSub(0);
    bannerUntil = millis() + 1200;
    noteCount = 0; heartCount = 0; confCount = 0;
    lastBeat  = millis();
    focusStart = millis();
    lastPump   = millis();
    lastMotionTime = millis();
    const char* names[] = { "NORMAL", "MUSIC", "LOVE", "MOTIVATION", "CLOCK" };
    Serial.printf(">> MODE: %s\n", names[m]);
}

// =====================================================
// TRIGGERS
// =====================================================

void triggerShake()
{
    lastShakeTime  = millis();
    lastMotionTime = millis();
    manualSleep    = false;
    if (currentPhase == ANGRY) return;          // already angry → extend

    enterPhase(ANGRY);
    puffCount = 0; squiggleAmp = 0; dizzyAngle = 0;
    eyeOpen = 0.9f; blinking = false; blinkMul = 1.0f;
    Serial.println(">> SHAKE → ANGRY");
}

void triggerDizzy()
{
    lastSpinTime = millis();
    if (currentPhase == ANGRY || currentPhase == DIZZY) return;   // anger wins

    dizzyFromSpin = true;
    enterPhase(DIZZY);
    dizzyAngle = 0; blinking = false; blinkMul = 1.0f;
    Serial.println(">> SPIN → DIZZY");
}

void wakeUp()
{
    manualSleep    = false;
    lastMotionTime = millis();
    zzCount        = 0;
    enterPhase(WAKE);
    eyeOpen    = 0.3f;
    blinkMul   = 1.0f;
    blinking   = false;
    blinkTimer = millis();
    nextBlink  = 450;              // one quick startled blink
    Serial.println(">> WAKE");
}

void goSleepy(bool manual)
{
    manualSleep = manual;
    enterPhase(SLEEPY);
    Serial.println(manual ? ">> SLEEP (button)" : ">> SLEEPY (idle timeout)");
}

void triggerHappy()
{
    enterPhase(HAPPY);
    Serial.println(">> POKE → HAPPY");
}

// =====================================================
// MPU6050  (raw Wire)
// =====================================================

void mpuWrite(uint8_t reg, uint8_t val)
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

// reads accel (g) + gyro (deg/s) in one 14-byte burst
bool readMPU(float& ax, float& ay, float& az, float& gx, float& gy, float& gz)
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(MPU_ADDR, 14) != 14) return false;

    uint8_t b[14];
    for (int i = 0; i < 14; i++) b[i] = Wire.read();

    ax = (int16_t)((b[0]  << 8) | b[1])  / 4096.0f;   // ±8 g
    ay = (int16_t)((b[2]  << 8) | b[3])  / 4096.0f;
    az = (int16_t)((b[4]  << 8) | b[5])  / 4096.0f;
    // b[6], b[7] = temperature (unused)
    gx = (int16_t)((b[8]  << 8) | b[9])  / 16.4f;     // ±2000 °/s
    gy = (int16_t)((b[10] << 8) | b[11]) / 16.4f;
    gz = (int16_t)((b[12] << 8) | b[13]) / 16.4f;
    return true;
}

bool mpuInit()
{
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(400000);

    Wire.beginTransmission(MPU_ADDR);
    if (Wire.endTransmission() != 0) return false;

    mpuWrite(0x6B, 0x00);   // wake
    delay(50);
    mpuWrite(0x1A, 0x03);   // DLPF ~44 Hz
    mpuWrite(0x1B, 0x18);   // gyro  ±2000 °/s
    mpuWrite(0x1C, 0x10);   // accel ±8 g
    delay(50);

    // gyro bias calibration — keep Dokira still for ~0.3 s at boot
    float sx = 0, sy = 0, sz = 0, ax, ay, az, gx, gy, gz;
    int n = 0;
    for (int i = 0; i < 64; i++)
    {
        if (readMPU(ax, ay, az, gx, gy, gz)) { sx += gx; sy += gy; sz += gz; n++; }
        delay(4);
    }
    if (n > 0) { gBiasX = sx / n; gBiasY = sy / n; gBiasZ = sz / n; }
    Serial.printf("Gyro bias: %.1f %.1f %.1f dps\n", gBiasX, gBiasY, gBiasZ);
    return true;
}

// =====================================================
// SENSOR UPDATE  — shake, spin, tilt, activity
// =====================================================

void updateSensor()
{
    if (!mpuOK) return;

    float ax, ay, az, gx, gy, gz;
    if (!readMPU(ax, ay, az, gx, gy, gz)) return;
    gx -= gBiasX; gy -= gBiasY; gz -= gBiasZ;

    unsigned long now = millis();

    if (!primed)
    {
        float m = sqrtf(ax * ax + ay * ay + az * az);
        if (m < 0.1f) m = 1.0f;
        prevAx = ax; prevAy = ay; prevAz = az;
        fastX = restX = ax / m;
        fastY = restY = ay / m;
        primed = true;
        return;
    }

    float jerk = fabsf(ax - prevAx) + fabsf(ay - prevAy) + fabsf(az - prevAz);
    prevAx = ax; prevAy = ay; prevAz = az;
    float gyroMag = sqrtf(gx * gx + gy * gy + gz * gz);

    // ---------- TILT (gravity direction vs. rest pose captured at boot) ----------
    float mag = sqrtf(ax * ax + ay * ay + az * az);
    if (mag > 0.6f && mag < 1.4f)            // skip samples while being jerked around
    {
        fastX += (ax / mag - fastX) * 0.2f;
        fastY += (ay / mag - fastY) * 0.2f;
    }
    if (recaptureRest) { restX = fastX; restY = fastY; recaptureRest = false; }
    float dx = fastX - restX, dy = fastY - restY;
    if (SWAP_XY) { float t = dx; dx = dy; dy = t; }
    if (INVERT_X) dx = -dx;
    if (INVERT_Y) dy = -dy;
    tiltX = constrain(dx * TILT_GAIN_X, -18.0f, 18.0f);
    tiltY = constrain(dy * TILT_GAIN_Y, -10.0f, 10.0f);

    // ---------- ACTIVITY ----------
    bool moving = (jerk > MOTION_JERK) || (gyroMag > MOTION_DPS);
    if (moving) lastMotionTime = now;

    // ---------- SHAKE (several sharp spikes in a short window) ----------
    bool shakeNow = false;
    if (jerk > JERK_THRESHOLD && now - lastSpikeTime > SPIKE_GAP)
    {
        if (now - firstSpikeTime > SPIKE_WINDOW) { spikeCount = 0; firstSpikeTime = now; }
        spikeCount++;
        lastSpikeTime = now;
        if (spikeCount >= SPIKES_NEEDED) { shakeNow = true; spikeCount = 0; }
    }

    // ---------- SPIN (sustained rotation; shaking keeps reversing so it won't count) ----------
    bool spinNow = false;
    if (gyroMag > SPIN_DPS)
    {
        if (spinStart == 0) spinStart = now;
        if (now - spinStart > SPIN_TIME) spinNow = true;
    }
    else spinStart = 0;

    if (DEBUG_SENSOR)
        Serial.printf("jerk %.2f  gyro %.0f  tilt %.1f %.1f\n", jerk, gyroMag, tiltX, tiltY);

    static int tiltDbg = 0;
    if (DEBUG_TILT && ++tiltDbg % 10 == 0)
        Serial.printf("ax %.2f ay %.2f az %.2f | tiltX %.1f tiltY %.1f | phase %d tilt %s\n",
                      ax, ay, az, tiltX, tiltY, (int)currentPhase, tiltEnabled ? "ON" : "OFF");

    // ---------- MUSIC: bob it to a song → beat follows you ----------
    if (!shakeNow && currentMode == M_MUSIC && currentPhase == IDLE &&
        jerk > BOB_JERK && jerk < JERK_THRESHOLD && now - lastBobTime > 250)
    {
        unsigned long iv = now - lastBobTime;
        if (iv > 300 && iv < 1000) beatInterval = (unsigned long)(beatInterval * 0.6f + iv * 0.4f);
        lastBobTime = now;
        onBeat();
    }

    // ---------- DISPATCH ----------
    if (overlay == OV_GIF) return;
    if (shakeNow) { triggerShake(); return; }
    if (spinNow && now - lastShakeTime > 800) { triggerDizzy(); return; }

    bool asleep = (currentPhase == SLEEP || currentPhase == SLEEPY);
    if (asleep && moving && !manualSleep) wakeUp();
}

// =====================================================
// BUTTON  — tap / double tap / long press
// =====================================================

bool btnStable = HIGH, btnLastRead = HIGH, longFired = false;
unsigned long btnChangeT = 0, pressT = 0, releaseT = 0;
int tapCount = 0;

void onTap()
{
    lastMotionTime = millis();
    if (overlay == OV_REMIND) { dismissReminder(); return; }
    if (overlay == OV_GIF || overlay == OV_TEXT) { stopOverlay(); startBlink(); return; }
    if (currentPhase == SLEEP || currentPhase == SLEEPY) wakeUp();
    else if (currentPhase == ANGRY) lastShakeTime = millis();   // poking makes it angrier
    else
    {
        setMode((currentMode + 1) % MODE_COUNT);
        if (currentPhase != IDLE) enterPhase(IDLE);
        startBlink();
    }
}

void onDoubleTap()      // poke — each mode reacts its own way
{
    lastMotionTime = millis();
    if (currentPhase == SLEEP || currentPhase == SLEEPY) { wakeUp(); return; }
    if (currentPhase != IDLE && currentPhase != HAPPY) return;

    switch (currentMode)
    {
        case M_MUSIC: setSub(MU_HYPE); onBeat(); break;
        case M_LOVE:  setSub(LV_HEARTEYES);       break;
        case M_MOTIV: setSub(MO_PUMP); lastPump = millis(); pepIndex = random(PEP_COUNT); break;
        default:      triggerHappy();             break;
    }
}

void onTripleTap()
{
    lastMotionTime = millis();
    tiltEnabled = !tiltEnabled;
    if (tiltEnabled) recaptureRest = true;          // current pose = "looking straight"
    startBlink();                                   // little acknowledgement
    Serial.printf(">> TILT-LOOK %s\n", tiltEnabled ? "ON" : "OFF");
}

void onLongPress()
{
    if (overlay != OV_NONE) stopOverlay();
    if (currentPhase == SLEEP || currentPhase == SLEEPY) wakeUp();
    else goSleepy(true);
}

void updateButton()
{
    unsigned long now = millis();
    bool r = digitalRead(BTN_PIN);

    if (r != btnLastRead) { btnLastRead = r; btnChangeT = now; }

    if (now - btnChangeT > DEBOUNCE && r != btnStable)
    {
        btnStable = r;
        if (btnStable == LOW) { pressT = now; longFired = false; }
        else if (!longFired)  { tapCount++; releaseT = now; }
    }

    if (btnStable == LOW && !longFired && now - pressT > LONG_PRESS)
    {
        longFired = true;
        tapCount  = 0;
        onLongPress();
    }

    if (tapCount > 0 && btnStable == HIGH && now - releaseT > DOUBLE_GAP)
    {
        if      (tapCount == 1) onTap();
        else if (tapCount == 2) onDoubleTap();
        else                    onTripleTap();
        tapCount = 0;
    }
}

// =====================================================
// PARTICLE UPDATES
// =====================================================

void spawnPuff()
{
    if (puffCount >= MAX_PUFFS) return;
    Puff& p = puffs[puffCount++];
    p.x = random(80, 160); p.y = 20; p.r = 4; p.alpha = 0.85f;
}

void updatePuffs()
{
    for (int i = puffCount - 1; i >= 0; i--)
    {
        puffs[i].y -= 0.7f; puffs[i].r += 0.4f; puffs[i].alpha -= 0.013f;
        if (puffs[i].alpha <= 0) puffs[i] = puffs[--puffCount];
    }
}

void updateSweats()
{
    for (auto& s : sweats)
    {
        s.y += s.vy;
        if (s.y > 55) { s.y = -20; s.alpha = 0.7f + (float)random(0, 30) / 100.0f; }
    }
}

void updateZz()
{
    unsigned long now = millis();
    if (currentPhase == SLEEP && now - zzTimer > 900 && zzCount < MAX_ZZ)
    {
        zz[zzCount++] = { 168.0f, 78.0f, 6.0f };
        zzTimer = now;
    }
    for (int i = zzCount - 1; i >= 0; i--)
    {
        zz[i].x += 0.35f; zz[i].y -= 0.55f; zz[i].s += 0.06f;
        if (zz[i].y < 18) zz[i] = zz[--zzCount];
    }
}

// =====================================================
// LOOK + BLINK
// =====================================================

void updateLook()
{
    unsigned long now = millis();
    if (now - lookTimer > 1500)
    {
        targetPX = (float)random(-10, 10);
        targetPY = (float)random(-5, 5);
        lookTimer = now;
    }
}

void updateBlink()
{
    unsigned long now = millis();
    if (!blinking && now - blinkTimer > nextBlink) startBlink();

    if (blinking)
    {
        if (blinkClose)
        {
            blinkMul += (0.0f - blinkMul) * 0.30f;
            if (blinkMul < 0.06f) { blinkMul = 0; blinkClose = false; }
        }
        else
        {
            blinkMul += (1.0f - blinkMul) * 0.22f;
            if (blinkMul > 0.97f)
            {
                blinkMul = 1.0f; blinking = false;
                blinkTimer = now; nextBlink = random(2500, 6000);
            }
        }
    }
}

// =====================================================
// MODE BEHAVIOURS
// =====================================================

// ---------------- MUSIC ----------------
void updateMusic()
{
    unsigned long now = millis();
    if (now - modeSubStart > MUSIC_SUB_DUR[modeSub]) setSub((modeSub + 1) % 4);

    if (now - lastBeat >= beatInterval) onBeat();       // internal metronome
    beatEnv *= 0.86f;

    float prog  = constrain((now - lastBeat) / (float)beatInterval, 0.0f, 1.0f);
    float sway  = sin(PI * (beatCount + prog));         // left/right once per beat
    float slow  = sin(PI * (beatCount + prog) * 0.5f);  // half tempo
    faceDirect = true;

    switch (modeSub)
    {
        case MU_GROOVE:     // vibing, half-lidded, swaying
            eyeOpen  = lerpF(eyeOpen, 0.70f + beatEnv * 0.15f, 0.4f);
            faceTX   = sway * 10;
            faceTY   = -beatEnv * 4;
            targetPX = sway * 6; targetPY = 2;
            updateBlink();
            break;

        case MU_HYPE:       // full energy, big bounce, EQ ring, singing
            eyeOpen  = lerpF(eyeOpen, 0.95f + beatEnv * 0.2f, 0.5f);
            faceTX   = sway * 6;
            faceTY   = -beatEnv * 10;
            targetPX = 0; targetPY = -2;
            break;

        case MU_SPIN:       // eyes roll round, notes orbit
            eyeOpen  = lerpF(eyeOpen, 0.85f + beatEnv * 0.15f, 0.4f);
            faceTY   = -beatEnv * 5;
            targetPX = cos(now / 220.0f) * 10;
            targetPY = sin(now / 220.0f) * 6;
            break;

        case MU_CHILL:      // eyes closed ^ ^, slow sway at half tempo
        default:
            happyEyes = true;
            faceTX    = slow * 12;
            faceTY    = -beatEnv * 2;
            break;
    }
}

// ---------------- LOVE ----------------
float heartbeat()           // lub-dub envelope, 0..1
{
    unsigned long t = millis() % 900;
    if (t < 120)             return 1.0f - t / 120.0f;
    if (t > 180 && t < 300)  return 0.7f * (1.0f - (t - 180) / 120.0f);
    return 0;
}

void spawnHeart()
{
    if (heartCount >= MAX_HEARTS) return;
    hearts[heartCount++] = { (float)random(50, 190), 205.0f, -(float)random(6, 11) / 10.0f,
                             (float)random(5, 9), (float)random(0, 628) / 100.0f };
}

void updateLove()
{
    unsigned long now = millis();
    if (now - modeSubStart > LOVE_SUB_DUR[modeSub]) setSub((modeSub + 1) % 4);
    float hb = heartbeat();

    switch (modeSub)
    {
        case LV_DREAMY:     // soft gaze up and away, floating hearts
            eyeOpen  = lerpF(eyeOpen, 0.72f, 0.05f);
            targetPX = -6 + sin(now / 1500.0f) * 2;
            targetPY = -6;
            faceTY   = sin(now / 900.0f) * 3;
            if (now - heartTimer > 900) { spawnHeart(); heartTimer = now; }
            updateBlink();
            break;

        case LV_HEARTEYES:  // pupils become pulsing hearts
            eyeOpen     = lerpF(eyeOpen, 1.0f, 0.1f);
            heartPupils = true;
            heartSize   = 13 + hb * 5;
            targetPX = 0; targetPY = 0;
            faceTY   = -hb * 3;
            if (now - heartTimer > 450) { spawnHeart(); heartTimer = now; }
            break;

        case LV_SHY:        // looks away, blushes, peeks back now and then
        {
            eyeOpen  = lerpF(eyeOpen, 0.58f, 0.06f);
            blushAmt = lerpF(blushAmt, 1.0f, 0.15f);    // overrides the decay
            bool peek = (now - modeSubStart) % 1800 < 350;
            targetPX = peek ? 0 : 10;
            targetPY = peek ? 0 : 7;
            faceTX   = peek ? 0 : 8;
            faceTY   = 4;
            updateBlink();
            break;
        }

        case LV_FLOAT:      // drifting in the air, hearts orbit
        default:
            eyeOpen  = lerpF(eyeOpen, 0.85f, 0.05f);
            faceTX   = cos(now / 1200.0f) * 6;
            faceTY   = sin(now / 600.0f) * 8;
            targetPX = cos(now / 1200.0f) * 4;
            targetPY = -2;
            updateBlink();
            break;
    }
}

// ---------------- MOTIVATION ----------------
float focusProgress()
{
    return constrain((millis() - focusStart) / (float)(FOCUS_MINUTES * 60000UL), 0.0f, 1.0f);
}

void spawnConfetti()
{
    while (confCount < MAX_CONF)
        confetti[confCount++] = { (float)random(40, 200), (float)random(-40, 0),
                                  (float)random(-10, 11) / 10.0f, (float)random(10, 25) / 10.0f,
                                  (uint8_t)random(5) };
}

void updateMotiv()
{
    unsigned long now = millis();
    unsigned long t   = now - modeSubStart;

    switch (modeSub)
    {
        case MO_FOCUS:      // determined, steady gaze, calm breathing
            eyeOpen  = lerpF(eyeOpen, 0.72f, 0.05f);
            targetPX = 0; targetPY = 2;
            faceTY   = sin(now / 1300.0f) * 2;
            updateBlink();
            if (focusProgress() >= 1.0f) { setSub(MO_CHEER); spawnConfetti(); Serial.println(">> SESSION DONE"); }
            else if (now - lastPump > PUMP_EVERY) { setSub(MO_PUMP); lastPump = now; pepIndex = (pepIndex + 1) % PEP_COUNT; }
            break;

        case MO_PUMP:       // double nod + sparkle + pep talk
            eyeOpen  = lerpF(eyeOpen, 1.05f, 0.15f);
            targetPX = 0; targetPY = 0;
            faceTY   = t < 900 ? fabsf(sin(t / 150.0f)) * 8 : 0;
            if (t > 3500) setSub(MO_FOCUS);
            break;

        case MO_CHEER:      // celebration
        default:
            happyEyes = true;
            faceTY    = -fabsf(sin(t / 130.0f)) * 9;
            if (t % 1500 < 30) spawnConfetti();
            if (t > 6000) { focusStart = now; lastPump = now; setSub(MO_FOCUS); }
            break;
    }
}

// ---------------- mode particles ----------------
void updateModeParticles()
{
    for (int i = noteCount - 1; i >= 0; i--)
    {
        notes[i].x += notes[i].vx; notes[i].y += notes[i].vy; notes[i].life -= 0.012f;
        if (notes[i].life <= 0 || notes[i].y < 15) notes[i] = notes[--noteCount];
    }
    for (int i = heartCount - 1; i >= 0; i--)
    {
        hearts[i].y += hearts[i].vy; hearts[i].ph += 0.08f;
        if (hearts[i].y < 20) hearts[i] = hearts[--heartCount];
    }
    for (int i = confCount - 1; i >= 0; i--)
    {
        confetti[i].x += confetti[i].vx; confetti[i].y += confetti[i].vy;
        if (confetti[i].y > 235) confetti[i] = confetti[--confCount];
    }
    for (int i = 0; i < 28; i++) eq[i] = lerpF(eq[i], 2.0f, 0.12f);
}

// =====================================================
// PHASE TRANSITIONS
// =====================================================

void updatePhase()
{
    unsigned long now     = millis();
    unsigned long elapsed = now - phaseStart;

    switch (currentPhase)
    {
        case ANGRY:
            if (elapsed > ANGRY_MIN && now - lastShakeTime > ANGRY_HOLD)
            {
                dizzyFromSpin = false;
                enterPhase(FULL_SEQUENCE ? DIZZY : CALMING);
            }
            break;

        case DIZZY:
            if (elapsed > DIZZY_MIN && now - lastSpinTime > DIZZY_HOLD)
                enterPhase(dizzyFromSpin ? CALMING : ANNOYED);
            break;

        case ANNOYED: if (elapsed > ANNOYED_DUR) enterPhase(CALMING); break;
        case CALMING: if (elapsed > CALMING_DUR) enterPhase(IDLE);    break;
        case WAKE:    if (elapsed > WAKE_DUR)    enterPhase(IDLE);    break;
        case HAPPY:   if (elapsed > HAPPY_DUR)   enterPhase(IDLE);    break;
        case SLEEPY:  if (elapsed > SLEEPY_DUR)  enterPhase(SLEEP);   break;

        case IDLE:
            if (currentMode == M_NORMAL && overlay == OV_NONE && now - lastMotionTime > SLEEP_AFTER) goSleepy(false);
            break;

        case SLEEP:
        default:
            break;
    }
}

// =====================================================
// PHASE BEHAVIOUR
// =====================================================

void updateBehaviour()
{
    faceTX = 0; faceTY = 0;          // face re-centres unless IDLE tilt sets it
    happyEyes = false; heartPupils = false; faceDirect = false;
    blushAmt  = lerpF(blushAmt, 0.0f, 0.08f);
    unsigned long now     = millis();
    unsigned long elapsed = now - phaseStart;

    switch (currentPhase)
    {
        case ANGRY:
            eyeOpen  = lerpF(eyeOpen, 0.55f, 0.06f);
            shakeX   = random(-5, 5);
            shakeY   = random(-2, 3);
            targetPX = lerpF(targetPX, 0, 0.08f);
            targetPY = lerpF(targetPY, 4, 0.08f);
            if (now - puffTimer > 320) { spawnPuff(); puffTimer = now; }
            break;

        case DIZZY:
            eyeOpen = lerpF(eyeOpen, 0.65f, 0.05f);
            shakeX  = (int)(sin(now / 120.0f) * 3.5f);
            shakeY  = (int)(cos(now /  90.0f) * 2.0f);
            targetPX = cos(now / 150.0f) * 9.0f;        // eyes roll in circles
            targetPY = sin(now / 150.0f) * 5.0f;
            dizzyAngle += 0.06f;
            if (dizzyAngle > 6.28318f) dizzyAngle -= 6.28318f;
            for (auto& s : stars) s.angle += s.speed * 0.03f;
            updateSweats();
            break;

        case ANNOYED:
            eyeOpen     = lerpF(eyeOpen, 0.45f, 0.05f);
            squiggleAmp = lerpF(squiggleAmp, 1.0f, 0.04f);
            if (random(100) < 3) { shakeX = random(-3, 3); shakeY = random(-2, 2); }
            else                 { shakeX = (int)(shakeX * 0.8f); shakeY = (int)(shakeY * 0.8f); }
            updateSweats();
            break;

        case CALMING:
            eyeOpen     = lerpF(eyeOpen, 0.85f, 0.025f);
            squiggleAmp = lerpF(squiggleAmp, 0.0f, 0.05f);
            shakeX = (int)(shakeX * 0.9f);
            shakeY = (int)(shakeY * 0.9f);
            updateLook();
            break;

        case SLEEPY:
            // heavy lids that nod, slow blinks, pupils drift down
            eyeOpen  = lerpF(eyeOpen, 0.35f + 0.10f * sin(now / 700.0f), 0.03f);
            targetPX = lerpF(targetPX, 0, 0.05f);
            targetPY = lerpF(targetPY, 6, 0.05f);
            shakeX = 0; shakeY = 0;
            updateBlink();
            break;

        case SLEEP:
            eyeOpen  = lerpF(eyeOpen, 0.0f, 0.08f);
            blinkMul = 1.0f; blinking = false;
            shakeX = 0; shakeY = 0;
            break;

        case WAKE:
            // startled: snap wide open, quick blink, dart around "where am I?"
            eyeOpen = lerpF(eyeOpen, elapsed < 900 ? 1.15f : 1.0f, 0.25f);
            if (now - lookTimer > 250)
            {
                targetPX = (float)random(-16, 17);
                targetPY = (float)random(-7, 8);
                lookTimer = now;
            }
            shakeX = 0; shakeY = 0;
            updateBlink();
            break;

        case HAPPY:
            eyeOpen = lerpF(eyeOpen, 1.0f, 0.1f);
            shakeX  = 0;
            shakeY  = -(int)(fabsf(sin(elapsed / 120.0f)) * 5);   // little bounce
            break;

        case IDLE:
        default:
            squiggleAmp = lerpF(squiggleAmp, 0.0f, 0.04f);
            shakeX = 0; shakeY = 0;

            if (overlay == OV_TEXT || overlay == OV_REMIND) { updateOverlayFace(); break; }
            if      (currentMode == M_MUSIC) { updateMusic(); break; }
            else if (currentMode == M_LOVE)  { updateLove();  break; }
            else if (currentMode == M_MOTIV) { updateMotiv(); break; }
            else if (currentMode == M_CLOCK) { updateClock(); break; }

            eyeOpen = lerpF(eyeOpen, 1.0f, 0.03f);

            if (tiltEnabled && mpuOK && (fabsf(tiltX) > 2.0f || fabsf(tiltY) > 2.0f))
            {
                targetPX  = tiltX;      // pupils look toward the tilt
                targetPY  = tiltY;
                faceTX    = tiltX * FACE_SHIFT;   // whole face leans that way too
                faceTY    = tiltY * FACE_SHIFT;
                lookTimer = now;        // pause random glances while tilted
            }
            else updateLook();

            updateBlink();
            break;
    }

    updatePuffs();
    updateZz();
    updateModeParticles();

    if (faceDirect) { faceX = lerpF(faceX, faceTX, 0.5f); faceY = lerpF(faceY, faceTY, 0.5f); }
    else            { faceX += (faceTX - faceX) * 0.12f; faceY += (faceTY - faceY) * 0.12f; }

    displayOpen = constrain(eyeOpen * blinkMul, 0.02f, 1.2f);
    pupilX += (targetPX - pupilX) * 0.10f;
    pupilY += (targetPY - pupilY) * 0.10f;
}

// =====================================================
// DRAW: EYES  (locked spec: 84px cyan oval, taper, highlight, blue pupil)
// =====================================================

void drawEye(int cx, bool leftEye)
{
    int eyeW = 84;
    int eyeH = max(4, (int)(92 * displayOpen));
    int y    = 108 + (int)faceY;

    uint16_t eyeColor;
    switch (currentPhase)
    {
        case ANGRY:   eyeColor = rgb(255, 160, 140); break;
        case DIZZY:   eyeColor = rgb(200, 255, 220); break;
        case ANNOYED: eyeColor = rgb(180, 230, 255); break;
        default:      eyeColor = rgb(140, 255, 255); break;
    }
    uint16_t pupilColor = rgb(0, 140, 255);

    spr.fillSmoothRoundRect(cx - eyeW / 2, y - eyeH / 2, eyeW, eyeH,
                            min(38, eyeH / 2), eyeColor, TFT_BLACK);
    spr.fillRoundRect(cx - eyeW / 2, y + eyeH / 8, eyeW, eyeH / 3, 12, eyeColor);

    if (leftEye)
        spr.fillTriangle(cx + eyeW/2, y - eyeH/2, cx + eyeW/2, y + eyeH/2,
                         cx + eyeW/2 - 14, y + eyeH/2 - 8, TFT_BLACK);
    else
        spr.fillTriangle(cx - eyeW/2, y - eyeH/2, cx - eyeW/2, y + eyeH/2,
                         cx - eyeW/2 + 14, y + eyeH/2 - 8, TFT_BLACK);

    if (displayOpen > 0.15f)
        spr.fillEllipse(cx, y - eyeH / 5, eyeW / 3, eyeH / 7, rgb(200, 255, 255));

    if (displayOpen > 0.30f)
    {
        int px = cx + (int)pupilX;
        int py = y  + (int)pupilY + 8;
        if (heartPupils)
        {
            drawHeart(px, py, (int)heartSize, rgb(255, 70, 140));
            spr.fillCircle(px - 5, py - 6, 3, TFT_WHITE);
            return;
        }
        spr.fillEllipse(px, py, 13, 16, pupilColor);

        if (currentPhase == DIZZY)
        {
            for (int ring = 1; ring <= 3; ring++) spr.drawCircle(px, py, ring * 4, TFT_WHITE);
            int arm = 6;
            float ca = cos(dizzyAngle), sa = sin(dizzyAngle);
            spr.drawWideLine(px + (int)(ca*arm), py + (int)(sa*arm),
                             px - (int)(ca*arm), py - (int)(sa*arm), 2, TFT_WHITE, pupilColor);
        }
        spr.fillCircle(px + 4, py - 4, 3, TFT_WHITE);
    }

    if (currentPhase == ANNOYED && squiggleAmp > 0.2f)
    {
        uint16_t veinCol = rgb(255, 60, 60);
        int sx = leftEye ? cx + eyeW/2 - 10 : cx - eyeW/2 + 10;
        int sy = y - eyeH/2 - 4;
        for (int i = 0; i < 4; i++)
        {
            int ox = (i % 2 == 0) ? 3 : -3;
            spr.drawWideLine(sx + ox, sy + i*6, sx - ox, sy + i*6 + 6, 2, veinCol, TFT_BLACK);
        }
    }
}

// happy ^ ^ eyes
void drawHappyEye(int cx)
{
    uint16_t c = rgb(140, 255, 255);
    int y = 112 + (int)faceY;
    spr.drawWideLine(cx - 32, y + 14, cx, y - 16, 10, c, TFT_BLACK);
    spr.drawWideLine(cx, y - 16, cx + 32, y + 14, 10, c, TFT_BLACK);
}

void drawSleepEyes()
{
    uint16_t c = rgb(130, 255, 255);
    int ox = (int)faceX, oy = (int)faceY;
    for (int i = 0; i < 5; i++)
    {
        spr.drawWideLine(42 + ox,  120 + i + oy, 105 + ox, 124 + i + oy, 3, c, TFT_BLACK);
        spr.drawWideLine(135 + ox, 124 + i + oy, 198 + ox, 120 + i + oy, 3, c, TFT_BLACK);
    }
}

// =====================================================
// DRAW: MOUTH
// =====================================================

void drawMouth()
{
    int mx = 120 + (int)(faceX * MOUTH_SHIFT);
    int my = 165 + (int)(faceY * MOUTH_SHIFT);
    uint16_t angryCol = rgb(255, 110, 90);
    uint16_t greyCol  = rgb(170, 170, 170);
    uint16_t softCol  = rgb(80, 80, 80);
    unsigned long now = millis();

    switch (currentPhase)
    {
        case ANGRY:
        {
            float e = constrain((now - phaseStart) / 800.0f, 0.0f, 1.0f);
            int depth = (int)(12 * e);
            spr.drawWideLine(mx - 22, my, mx, my + depth, 5, angryCol, TFT_BLACK);
            spr.drawWideLine(mx, my + depth, mx + 22, my, 5, angryCol, TFT_BLACK);
            if (e > 0.6f)
            {
                spr.fillRoundRect(mx - 14, my + 2, 10, 8, 2, TFT_WHITE);
                spr.fillRoundRect(mx -  2, my + 2, 10, 8, 2, TFT_WHITE);
                spr.fillRoundRect(mx + 10, my + 2,  8, 8, 2, TFT_WHITE);
            }
            break;
        }
        case DIZZY:
        {
            int pts[][2] = { {mx-24,my+5},{mx-16,my-6},{mx-8,my+6},{mx,my},
                             {mx+8,my-6},{mx+16,my+6},{mx+24,my+5} };
            for (int i = 0; i < 6; i++)
                spr.drawWideLine(pts[i][0], pts[i][1], pts[i+1][0], pts[i+1][1], 5, greyCol, TFT_BLACK);
            break;
        }
        case ANNOYED:
        {
            int tw = (int)(sin(now / 80.0f) * squiggleAmp * 3);
            spr.drawWideLine(mx - 20, my + tw, mx + 20, my - tw, 5, greyCol, TFT_BLACK);
            break;
        }
        case CALMING:
        {
            float p = constrain((now - phaseStart) / 2000.0f, 0.0f, 1.0f);
            int depth = (int)(6 * p);
            spr.drawWideLine(mx - 18, my, mx, my - depth, 4, softCol, TFT_BLACK);
            spr.drawWideLine(mx, my - depth, mx + 18, my, 4, softCol, TFT_BLACK);
            break;
        }
        case SLEEPY:
            spr.drawWideLine(mx - 12, my, mx + 12, my, 4, softCol, TFT_BLACK);
            break;

        case SLEEP:
        {
            int r = 4 + (int)(sin(now / 900.0f) * 1.5f);   // slow breathing
            spr.drawCircle(mx, my, r, softCol);
            spr.drawCircle(mx, my, r - 1, softCol);
            break;
        }
        case WAKE:
            spr.fillCircle(mx, my, 8, greyCol);           // surprised "o"
            spr.fillCircle(mx, my, 5, TFT_BLACK);
            break;

        case HAPPY:
            spr.drawWideLine(mx - 24, my - 4, mx, my + 8, 5, rgb(140, 255, 255), TFT_BLACK);
            spr.drawWideLine(mx, my + 8, mx + 24, my - 4, 5, rgb(140, 255, 255), TFT_BLACK);
            break;

        case IDLE:
        default:
            drawModeMouth(mx, my);
            break;
    }
}

void smileLine(int mx, int my, int halfW, int depth, int w, uint16_t c)
{
    spr.drawWideLine(mx - halfW, my, mx, my + depth, w, c, TFT_BLACK);
    spr.drawWideLine(mx, my + depth, mx + halfW, my, w, c, TFT_BLACK);
}

void drawModeMouth(int mx, int my)
{
    uint16_t softCol = rgb(80, 80, 80);
    uint16_t cyan    = rgb(140, 255, 255);
    uint16_t pink    = rgb(255, 150, 200);
    unsigned long now = millis();

    switch (currentMode)
    {
        case M_MUSIC:
            if (modeSub == MU_HYPE)                        // singing "O" opens on the beat
            {
                int r = 5 + (int)(beatEnv * 6);
                spr.fillCircle(mx, my, r, cyan);
                spr.fillCircle(mx, my, max(1, r - 3), TFT_BLACK);
            }
            else smileLine(mx, my - 4, 18, modeSub == MU_CHILL ? 4 : 7, 4, cyan);
            break;

        case M_LOVE:
            if (modeSub == LV_SHY)                         // tiny wobbly mouth
            {
                int w = (int)(sin(now / 120.0f) * 2);
                spr.drawWideLine(mx - 8, my + w, mx, my - w, 3, pink, TFT_BLACK);
                spr.drawWideLine(mx, my - w, mx + 8, my + w, 3, pink, TFT_BLACK);
            }
            else smileLine(mx, my - 4, 18, 7, 4, pink);
            break;

        case M_MOTIV:
            if (modeSub == MO_CHEER)                       // big open smile D
            {
                spr.fillCircle(mx, my - 2, 13, cyan);
                spr.fillRect(mx - 14, my - 16, 28, 14, TFT_BLACK);
            }
            else if (modeSub == MO_PUMP) smileLine(mx, my - 4, 22, 9, 5, cyan);
            else                                           // determined flat line
            {
                spr.drawWideLine(mx - 16, my, mx + 16, my, 4, softCol, TFT_BLACK);
                spr.drawWideLine(mx + 16, my, mx + 20, my - 3, 4, softCol, TFT_BLACK);
            }
            break;

        case M_CLOCK:
            break;

        default:                                           // NORMAL gentle smile
            spr.drawWideLine(mx - 18, my, mx, my - 5, 4, softCol, TFT_BLACK);
            spr.drawWideLine(mx, my - 5, mx + 18, my, 4, softCol, TFT_BLACK);
            break;
    }
}

// =====================================================
// DRAW: FX
// =====================================================

void drawAngerLines()
{
    uint16_t col = rgb(255, 80, 60);
    int lines[][4] = { {10,20,2,8},{230,20,238,8},{5,55,-5,38},
                       {235,55,245,38},{15,200,4,215},{225,200,236,215} };
    for (auto& l : lines) spr.drawWideLine(l[0], l[1], l[2], l[3], 2, col, TFT_BLACK);
}

void drawStar5(int cx, int cy, int outerR, int innerR, uint16_t col)
{
    for (int i = 0; i < 5; i++)
    {
        float a1 = -1.5708f + i * 1.2566f;
        float a2 = a1 + 0.6283f;
        spr.drawWideLine(cx, cy, cx + (int)(cos(a1)*outerR), cy + (int)(sin(a1)*outerR), 2, col, TFT_BLACK);
        spr.drawWideLine(cx, cy, cx + (int)(cos(a2)*innerR), cy + (int)(sin(a2)*innerR), 1, col, TFT_BLACK);
    }
}

void drawDizzyStars()
{
    for (auto& s : stars)
    {
        int sx = 120 + (int)(cos(s.angle) * s.radius);
        int sy =  54 + (int)(sin(s.angle) * s.radius);
        drawStar5(sx, sy, 7, 3, rgb(255, 230, 50));
        spr.fillCircle(sx, sy, 2, rgb(255, 255, 120));
    }
}

void drawSweat()
{
    uint16_t col = rgb(120, 200, 255);
    for (auto& sw : sweats)
    {
        int sx = 120 + (int)sw.x;
        int sy = 108 + (int)sw.y;
        spr.fillEllipse(sx, sy + 3, 5, 7, col);
        spr.fillTriangle(sx, sy - 7, sx - 4, sy, sx + 4, sy, col);
    }
}

void drawPuffs()
{
    uint16_t c = rgb(255, 160, 140);
    for (int i = 0; i < puffCount; i++)
        spr.drawCircle((int)puffs[i].x, (int)puffs[i].y, (int)puffs[i].r, c);
}

// "Z" drawn with lines — no font needed
void drawZ(int x, int y, int s, uint16_t c)
{
    spr.drawWideLine(x,     y,     x + s, y,     2, c, TFT_BLACK);
    spr.drawWideLine(x + s, y,     x,     y + s, 2, c, TFT_BLACK);
    spr.drawWideLine(x,     y + s, x + s, y + s, 2, c, TFT_BLACK);
}

void drawZz()
{
    uint16_t c = rgb(130, 255, 255);
    for (int i = 0; i < zzCount; i++) drawZ((int)zz[i].x, (int)zz[i].y, (int)zz[i].s, c);
}

void drawBgTint()
{
    if (currentPhase == ANGRY)
        for (int y = 0; y < 240; y += 16) spr.drawFastHLine(0, y, 240, rgb(60, 0, 0));
    else if (currentPhase == DIZZY)
    {
        spr.drawCircle(120, 120, 118, rgb(40, 0, 60));
        spr.drawCircle(120, 120,  80, rgb(30, 0, 50));
    }
}

// =====================================================
// DRAW: MODE FX
// =====================================================

void drawHeart(int cx, int cy, int s, uint16_t c)
{
    int r = max(2, s / 2);
    spr.fillCircle(cx - r + 1, cy - r / 3, r, c);
    spr.fillCircle(cx + r - 1, cy - r / 3, r, c);
    spr.fillTriangle(cx - 2 * r + 1, cy, cx + 2 * r - 1, cy, cx, cy + 2 * r, c);
}

void drawNote(int x, int y, int s, uint16_t c)
{
    spr.fillEllipse(x, y, s * 6 / 10 + 1, s * 45 / 100 + 1, c);
    int sx = x + s * 55 / 100;
    spr.drawWideLine(sx, y, sx, y - 2 * s, 2, c, TFT_BLACK);
    spr.drawWideLine(sx, y - 2 * s, sx + s, y - s * 14 / 10, 2, c, TFT_BLACK);
}

void drawSparkle(int x, int y, int r, uint16_t c)
{
    spr.drawWideLine(x - r, y, x + r, y, 2, c, TFT_BLACK);
    spr.drawWideLine(x, y - r, x, y + r, 2, c, TFT_BLACK);
    spr.drawWideLine(x - r / 2, y - r / 2, x + r / 2, y + r / 2, 1, c, TFT_BLACK);
    spr.drawWideLine(x - r / 2, y + r / 2, x + r / 2, y - r / 2, 1, c, TFT_BLACK);
}

void drawEqRing()
{
    for (int i = 0; i < 28; i++)
    {
        float a = i * (TWO_PI / 28.0f);
        float len = eq[i] * (0.4f + beatEnv * 0.6f) + 2;
        int x0 = 120 + (int)(cos(a) * 102), y0 = 120 + (int)(sin(a) * 102);
        int x1 = 120 + (int)(cos(a) * (102 + len)), y1 = 120 + (int)(sin(a) * (102 + len));
        uint8_t m = (uint8_t)(i * 255 / 27);
        spr.drawWideLine(x0, y0, x1, y1, 3, rgb(m, 255 - m / 2, 255), TFT_BLACK);
    }
}

void drawMusicFx()
{
    if (modeSub == MU_HYPE) drawEqRing();
    if (modeSub == MU_SPIN)
    {
        float base = millis() / 700.0f;
        for (int i = 0; i < 4; i++)
        {
            float a = base + i * HALF_PI;
            drawNote(120 + (int)(cos(a) * 96) - 4, 120 + (int)(sin(a) * 96) + 6, 6, rgb(200, 150, 255));
        }
    }
    for (int i = 0; i < noteCount; i++)
    {
        uint8_t v = (uint8_t)(notes[i].life * 255);
        drawNote((int)notes[i].x, (int)notes[i].y, 6, rgb(v * 3 / 4, v, 255));
    }
}

void drawLoveFx()
{
    for (int i = 0; i < heartCount; i++)
        drawHeart((int)(hearts[i].x + sin(hearts[i].ph) * 6), (int)hearts[i].y,
                  (int)hearts[i].s, rgb(255, 90, 160));

    if (modeSub == LV_FLOAT)
    {
        float base = millis() / 900.0f;
        for (int i = 0; i < 5; i++)
        {
            float a = base + i * (TWO_PI / 5);
            drawHeart(120 + (int)(cos(a) * 98), 120 + (int)(sin(a) * 98), 6, rgb(255, 120, 180));
        }
    }
}

void drawBlush()
{
    if (blushAmt < 0.05f) return;
    uint8_t g = (uint8_t)(110 - 60 * blushAmt);
    uint16_t c = rgb((uint8_t)(255 * blushAmt), (uint8_t)(g * blushAmt), (uint8_t)(170 * blushAmt));
    int y = 150 + (int)faceY;
    spr.fillEllipse(64  + (int)faceX, y, 16, 6, c);
    spr.fillEllipse(176 + (int)faceX, y, 16, 6, c);
}

void drawFocusRing()
{
    const int SEG = 60;
    int done = (int)(focusProgress() * SEG);
    for (int i = 0; i < SEG; i++)
    {
        float a = -HALF_PI + i * (TWO_PI / SEG);           // start at 12 o'clock
        int x0 = 120 + (int)(cos(a) * 108), y0 = 120 + (int)(sin(a) * 108);
        int x1 = 120 + (int)(cos(a) * 115), y1 = 120 + (int)(sin(a) * 115);
        uint16_t c;
        if (i < done) { uint8_t g = (uint8_t)(180 + 75 * i / SEG); c = rgb(60, g, 255 - i * 3); }
        else c = rgb(25, 35, 45);
        spr.drawWideLine(x0, y0, x1, y1, 3, c, TFT_BLACK);
    }
}

void drawMotivFx()
{
    drawFocusRing();

    textFont(FONT_SANS_S, 2);
    spr.setTextDatum(MC_DATUM);

    if (modeSub == MO_FOCUS)
    {
        unsigned long left = FOCUS_MINUTES * 60000UL - min((unsigned long)(millis() - focusStart), FOCUS_MINUTES * 60000UL);
        char buf[16];
        snprintf(buf, sizeof(buf), "%lu min", (left + 59999UL) / 60000UL);
        spr.setTextColor(rgb(90, 110, 120));
        spr.drawString(buf, 120, 205);
    }
    else if (modeSub == MO_PUMP)
    {
        unsigned long t = millis() - modeSubStart;
        uint16_t gold = rgb(255, 220, 120);
        int s = 5 + (int)(fabsf(sin(t / 120.0f)) * 4);
        drawSparkle(28  + (int)faceX, 70 + (int)faceY, s, gold);
        drawSparkle(212 + (int)faceX, 70 + (int)faceY, s, gold);
        textFont(FONT_SERIF_M, 2);
        spr.setTextColor(gold);
        spr.drawString(PEP_TALK[pepIndex], 120, 202);
    }
    else
    {
        uint16_t cols[5] = { rgb(255,90,120), rgb(255,220,80), rgb(120,255,160), rgb(120,200,255), rgb(220,140,255) };
        for (int i = 0; i < confCount; i++)
            spr.fillRect((int)confetti[i].x, (int)confetti[i].y, 4, 6, cols[confetti[i].c]);
        textFont(FONT_SERIF_M, 2);
        spr.setTextColor(rgb(255, 220, 120));
        spr.drawString("Session done", 120, 202);
    }
}

void drawModeBanner()
{
    if (millis() > bannerUntil) return;
    int x = 120, y = 30;
    switch (currentMode)
    {
        case M_MUSIC: drawNote(x - 4, y + 8, 7, rgb(200, 150, 255)); break;
        case M_LOVE:  drawHeart(x, y, 9, rgb(255, 80, 150));          break;
        case M_MOTIV: drawSparkle(x, y, 9, rgb(255, 220, 120));       break;
        case M_CLOCK:
            spr.drawCircle(x, y, 10, rgb(140, 255, 255));
            spr.drawCircle(x, y, 9, rgb(140, 255, 255));
            spr.drawWideLine(x, y, x, y - 6, 2, rgb(140, 255, 255), TFT_BLACK);
            spr.drawWideLine(x, y, x + 5, y + 2, 2, rgb(140, 255, 255), TFT_BLACK);
            break;
        default:
            spr.drawCircle(x, y, 9, rgb(140, 255, 255));
            spr.fillCircle(x - 3, y - 2, 1, rgb(140, 255, 255));
            spr.fillCircle(x + 3, y - 2, 1, rgb(140, 255, 255));
            spr.drawWideLine(x - 4, y + 3, x + 4, y + 3, 1, rgb(140, 255, 255), TFT_BLACK);
            break;
    }
}

// =====================================================
// DRAW FRAME
// =====================================================

void drawFrame()
{
    spr.fillSprite(TFT_BLACK);

    drawBgTint();
    if (currentPhase == ANGRY) drawAngerLines();
    drawPuffs();
    if (currentPhase == DIZZY) drawDizzyStars();
    if (currentPhase == ANNOYED || currentPhase == DIZZY) drawSweat();
    drawZz();

    bool modeActive = (currentPhase == IDLE);
    bool ovFace = modeActive && (overlay == OV_TEXT || overlay == OV_REMIND);
    if (modeActive && !ovFace)
    {
        if      (currentMode == M_MUSIC) drawMusicFx();
        else if (currentMode == M_LOVE)  drawLoveFx();
        else if (currentMode == M_MOTIV) drawMotivFx();
        else if (currentMode == M_CLOCK) drawClockFx();
    }

    if (currentPhase == HAPPY || (modeActive && happyEyes))
    {
        drawHappyEye(74  + (int)faceX);
        drawHappyEye(166 + (int)faceX);
    }
    else
    {
        if (displayOpen < 0.10f) drawSleepEyes();
        if (displayOpen >= 0.04f)
        {
            drawEye(74  + shakeX + (int)faceX, true);
            drawEye(166 + shakeX + (int)faceX, false);
        }
    }

    if (ovFace) drawOverlay();
    else { drawBlush(); drawMouth(); }
    drawModeBanner();
    spr.pushSprite(0, shakeY < 0 ? shakeY : 0);
}

// =====================================================
// ███  CONNECTED FEATURES  ███
// WiFi + setup portal, phone app API, GIF player,
// custom text, calendar sync (iCal) + reminders
// =====================================================

// ---------------- small helpers ----------------
inline uint16_t hexTo565(uint32_t c) { return rgb((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF); }

uint32_t fnv1a(const char* s)
{
    uint32_t h = 2166136261u;
    while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; }
    return h;
}

uint32_t parseHexColor(const char* s)
{
    if (!s) return 0x8CFFFF;
    if (*s == '#') s++;
    return (uint32_t)strtoul(s, nullptr, 16) & 0xFFFFFF;
}

bool timeValid()        { return time(nullptr) > 1700000000; }
uint32_t nowUtc()       { return (uint32_t)time(nullptr); }

// days since 1970-01-01 for a civil date (Howard Hinnant's algorithm)
int64_t daysFromCivil(int y, int m, int d)
{
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

void civilFromDays(int64_t z, int& y, int& m, int& d)
{
    z += 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const int64_t doe = z - era * 146097;
    const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int64_t mp  = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1);
    m = (int)(mp < 10 ? mp + 3 : mp - 9);
    y = (int)(yoe + era * 400 + (m <= 2));
}

inline int64_t floorDiv(int64_t a, int64_t b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }
inline int weekdayOf(int64_t day) { return (int)(((day % 7) + 7 + 4) % 7); }   // 0 = Sunday

int daysInMonth(int y, int m)
{
    static const int dm[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return dm[m - 1];
}

// ---------------- config ----------------
CalCfg cals[MAX_CALS];
int    calCount = 0;

Manual manual[MAX_MANUAL];
int    manualCount = 0;

int tzOffsetMin = 330;      // minutes east of UTC (IST default; the app sends your phone's)
int leadMin     = 10;       // remind this many minutes before
int remindSecs  = 60;       // how long a reminder stays on screen
bool clock24    = false;    // clock mode: 24-hour time

SemaphoreHandle_t calMutex;

// ---------------- occurrences ----------------
Occ calOcc[MAX_OCC];  int calOccCount = 0;      // published (guarded by calMutex)
Occ tmpOcc[MAX_OCC];  int tmpOccCount = 0;      // being built by the sync task
Override overrides[24]; int overrideCount = 0;

void addTmpOcc(const Occ& o)
{
    if (tmpOccCount < MAX_OCC) { tmpOcc[tmpOccCount++] = o; return; }
    int latest = 0;                                   // full → keep the soonest ones
    for (int i = 1; i < MAX_OCC; i++) if (tmpOcc[i].startUtc > tmpOcc[latest].startUtc) latest = i;
    if (o.startUtc < tmpOcc[latest].startUtc) tmpOcc[latest] = o;
}

void sortOcc(Occ* a, int n)
{
    for (int i = 1; i < n; i++)
    {
        Occ k = a[i]; int j = i - 1;
        while (j >= 0 && a[j].startUtc > k.startUtc) { a[j + 1] = a[j]; j--; }
        a[j + 1] = k;
    }
}

// =====================================================
// iCal (.ics) STREAMING PARSER
// Handles: line folding, VEVENT, SUMMARY, DTSTART (UTC / local / all-day),
// RRULE (DAILY, WEEKLY+BYDAY, MONTHLY, YEARLY, INTERVAL, COUNT, UNTIL),
// EXDATE, RECURRENCE-ID overrides, cancelled events.
// TZID times are treated as your local time zone.
// =====================================================

int numAt(const char* s, int n) { int v = 0; for (int i = 0; i < n; i++) { if (s[i] < '0' || s[i] > '9') return -1; v = v * 10 + (s[i] - '0'); } return v; }

// → local wall-clock seconds
bool parseIcsDate(const char* val, int64_t& localSec, bool& allDay)
{
    size_t L = strlen(val);
    if (L < 8) return false;
    int y = numAt(val, 4), mo = numAt(val + 4, 2), d = numAt(val + 6, 2);
    if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > 31) return false;
    int h = 0, mi = 0, s = 0;
    allDay = true;
    if (L >= 15 && val[8] == 'T')
    {
        h = numAt(val + 9, 2); mi = numAt(val + 11, 2); s = numAt(val + 13, 2);
        if (h < 0 || mi < 0 || s < 0) return false;
        allDay = false;
    }
    localSec = daysFromCivil(y, mo, d) * 86400LL + h * 3600 + mi * 60 + s;
    if (val[L - 1] == 'Z') localSec += tzOffsetMin * 60LL;
    return true;
}

class IcsParser : public Stream
{
public:
    virtual ~IcsParser() {}
    uint8_t cal = 0;
    int64_t winStart = 0, winEnd = 0;     // local seconds
    int     events = 0;

    void reset(uint8_t c, int64_t ws, int64_t we)
    {
        cal = c; winStart = ws; winEnd = we; events = 0;
        line = ""; logical = ""; inEvent = false; inAlarm = false;
    }

    size_t write(uint8_t c) override
    {
        if (c == '\r') return 1;
        if (c == '\n') { physical(line); line = ""; }
        else if (line.length() < 400) line += (char)c;
        return 1;
    }
    size_t write(const uint8_t* b, size_t n) override { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
    int available() override { return 0; }
    int read() override      { return -1; }
    int peek() override      { return -1; }
    void flush() override    {}

    void finish() { if (line.length()) physical(line); line = ""; if (logical.length()) process(logical); logical = ""; }

private:
    String line, logical;
    bool   inEvent = false, inAlarm = false;
    String summary, dtstart, rrule, uid, recurId;
    bool   cancelled = false;
    int64_t exdates[10]; int exCount = 0;

    void physical(const String& l)
    {
        if (l.length() && (l[0] == ' ' || l[0] == '\t'))
        {
            if (logical.length() < 400) logical += l.substring(1);
            return;
        }
        if (logical.length()) process(logical);
        logical = l;
    }

    static String unescape(String v)
    {
        v.replace("\\,", ","); v.replace("\\;", ";"); v.replace("\\n", " "); v.replace("\\N", " "); v.replace("\\\\", "\\");
        return v;
    }

    void process(const String& L)
    {
        int colon = L.indexOf(':');
        if (colon < 0) return;
        String key = L.substring(0, colon), val = L.substring(colon + 1);
        int semi = key.indexOf(';');
        String name = semi >= 0 ? key.substring(0, semi) : key;
        name.toUpperCase();

        if (name == "BEGIN")
        {
            if (val == "VEVENT") { inEvent = true; inAlarm = false; summary = ""; dtstart = ""; rrule = ""; uid = ""; recurId = ""; cancelled = false; exCount = 0; }
            else if (val == "VALARM") inAlarm = true;
            return;
        }
        if (name == "END")
        {
            if (val == "VALARM") inAlarm = false;
            else if (val == "VEVENT" && inEvent) { inEvent = false; finalizeEvent(); }
            return;
        }
        if (!inEvent || inAlarm) return;

        if      (name == "SUMMARY")       summary = unescape(val);
        else if (name == "DTSTART")       dtstart = val;
        else if (name == "RRULE")         rrule = val;
        else if (name == "UID")           uid = val;
        else if (name == "RECURRENCE-ID") recurId = val;
        else if (name == "STATUS")        cancelled = (val == "CANCELLED");
        else if (name == "EXDATE")
        {
            int from = 0;
            while (from < (int)val.length() && exCount < 10)
            {
                int comma = val.indexOf(',', from);
                String one = comma < 0 ? val.substring(from) : val.substring(from, comma);
                int64_t ls; bool ad;
                if (parseIcsDate(one.c_str(), ls, ad)) exdates[exCount++] = ls;
                if (comma < 0) break;
                from = comma + 1;
            }
        }
    }

    bool excluded(int64_t ls)
    {
        for (int i = 0; i < exCount; i++) if (exdates[i] == ls) return true;
        return false;
    }

    void addOcc(int64_t ls, bool allDay, uint32_t uh, bool isRule)
    {
        int64_t endGuard = allDay ? ls + 86400 : ls;
        if (endGuard < winStart || ls > winEnd || excluded(ls)) return;
        Occ o;
        o.startUtc = (uint32_t)(ls - tzOffsetMin * 60LL);
        strlcpy(o.title, summary.length() ? summary.c_str() : "(no title)", sizeof(o.title));
        o.cal = cal; o.uid = uh; o.rule = isRule; o.allDay = allDay;
        addTmpOcc(o);
    }

    void finalizeEvent()
    {
        events++;
        int64_t start; bool allDay;
        if (!parseIcsDate(dtstart.c_str(), start, allDay)) return;
        uint32_t uh = fnv1a(uid.c_str());

        if (recurId.length())                      // this event replaces one instance of a series
        {
            int64_t rl; bool ad;
            if (parseIcsDate(recurId.c_str(), rl, ad) && overrideCount < 24)
                overrides[overrideCount++] = { uh, (uint32_t)(rl - tzOffsetMin * 60LL) };
            if (cancelled) return;
            addOcc(start, allDay, uh, false);
            return;
        }
        if (cancelled) return;
        if (!rrule.length()) { addOcc(start, allDay, uh, false); return; }
        expand(start, allDay, uh);
    }

    String part(const char* k)
    {
        String key = String(k) + "=";
        int i = rrule.indexOf(key);
        if (i < 0) return "";
        int e = rrule.indexOf(';', i);
        return e < 0 ? rrule.substring(i + key.length()) : rrule.substring(i + key.length(), e);
    }

    void expand(int64_t start, bool allDay, uint32_t uh)
    {
        String freq = part("FREQ");
        int interval = max(1, (int)part("INTERVAL").toInt());
        long count   = part("COUNT").toInt();
        int64_t until = INT64_MAX;
        String u = part("UNTIL");
        if (u.length()) { int64_t ul; bool ad; if (parseIcsDate(u.c_str(), ul, ad)) until = ad ? ul + 86399 : ul; }

        int64_t startDay = floorDiv(start, 86400);
        int64_t tod      = start - startDay * 86400;
        int64_t winDay   = floorDiv(winStart, 86400);
        int guard = 0;

        if (freq == "DAILY")
        {
            int64_t k0 = max((int64_t)0, (winDay - startDay) / interval - 1);
            for (int64_t k = k0; guard++ < 400; k++)
            {
                if (count && k >= count) break;
                int64_t occ = (startDay + k * interval) * 86400 + tod;
                if (occ > until || occ > winEnd) break;
                addOcc(occ, allDay, uh, true);
            }
        }
        else if (freq == "WEEKLY")
        {
            uint8_t mask = 0;
            String by = part("BYDAY");
            const char* names[] = { "SU","MO","TU","WE","TH","FR","SA" };
            for (int i = 0; i < 7; i++) if (by.indexOf(names[i]) >= 0) mask |= (1 << i);
            if (!mask) mask = 1 << weekdayOf(startDay);
            int perWeek = 0; for (int i = 0; i < 7; i++) if (mask & (1 << i)) perWeek++;

            int64_t weekStart = startDay - weekdayOf(startDay);
            int64_t w0 = max((int64_t)0, (winDay - weekStart) / 7 / interval - 1);
            long n = (long)(w0 * perWeek);
            bool stop = false;
            for (int64_t w = w0; !stop && guard++ < 200; w++)
            {
                int64_t base = weekStart + w * 7 * interval;
                for (int wd = 0; wd < 7; wd++)
                {
                    if (!(mask & (1 << wd))) continue;
                    int64_t day = base + wd;
                    if (day < startDay) continue;
                    if (count && n >= count) { stop = true; break; }
                    n++;
                    int64_t occ = day * 86400 + tod;
                    if (occ > until || occ > winEnd) { stop = true; break; }
                    addOcc(occ, allDay, uh, true);
                }
            }
        }
        else if (freq == "MONTHLY" || freq == "YEARLY")
        {
            bool yearly = (freq == "YEARLY");
            int sy, sm, sd; civilFromDays(startDay, sy, sm, sd);
            int wy, wm, wd; civilFromDays(winDay, wy, wm, wd);
            long diff = yearly ? (wy - sy) : ((wy - sy) * 12L + (wm - sm));
            long i0 = max(0L, diff / interval - 1);
            for (long i = i0; guard++ < 400; i++)
            {
                if (count && i >= count) break;
                long steps = i * interval;
                int y = sy, m = sm;
                if (yearly) y += steps;
                else { long mm = (sm - 1) + steps; y = sy + (int)(mm / 12); m = (int)(mm % 12) + 1; }
                if (sd > daysInMonth(y, m)) continue;          // e.g. 31st in a short month
                int64_t occ = daysFromCivil(y, m, sd) * 86400 + tod;
                if (occ > until || occ > winEnd) break;
                addOcc(occ, allDay, uh, true);
            }
        }
        else addOcc(start, allDay, uh, false);                 // unsupported → first instance only
    }
};

// =====================================================
// CALENDAR SYNC TASK  (runs on core 0 so animations keep going)
// =====================================================

volatile bool syncRequested = true;
char     syncStatus[120] = "Not synced yet";
uint32_t lastSyncUtc = 0;
unsigned long lastSyncMs = 0;

bool fetchCalendar(const char* rawUrl, IcsParser& p, String& err)
{
    String url = rawUrl; url.trim();
    if (url.startsWith("webcal://")) url = "https://" + url.substring(9);

    HTTPClient http;
    http.useHTTP10(true);                                     // no chunked encoding
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setTimeout(15000);

    WiFiClientSecure secure;
    WiFiClient plain;
    bool ok;
    if (url.startsWith("https://")) { secure.setInsecure(); ok = http.begin(secure, url); }
    else                            { ok = http.begin(plain, url); }
    if (!ok) { err = "bad link"; return false; }

    int code = http.GET();
    if (code != 200) { err = code < 0 ? String(http.errorToString(code)) : "HTTP " + String(code); http.end(); return false; }
    http.writeToStream(&p);
    p.finish();
    http.end();
    return true;
}

void doSync()
{
    static CalCfg local[MAX_CALS];
    int n;
    xSemaphoreTake(calMutex, portMAX_DELAY);
    n = calCount;
    memcpy(local, cals, sizeof(cals));
    xSemaphoreGive(calMutex);

    tmpOccCount = 0; overrideCount = 0;
    int64_t nowL = (int64_t)nowUtc() + tzOffsetMin * 60LL;
    IcsParser* p = new IcsParser();
    String report; int okCount = 0, enabled = 0;

    for (int i = 0; i < n; i++)
    {
        if (!local[i].on || !local[i].url[0]) continue;
        enabled++;
        p->reset(i, nowL - 3600, nowL + 48 * 3600LL);
        String err;
        if (fetchCalendar(local[i].url, *p, err)) okCount++;
        else report += String(local[i].name) + ": " + err + ". ";
        Serial.printf("[cal] %s → %s (%d events scanned)\n", local[i].name, err.length() ? err.c_str() : "ok", p->events);
    }
    delete p;

    // drop series instances that were moved/cancelled via RECURRENCE-ID
    for (int i = tmpOccCount - 1; i >= 0; i--)
        for (int k = 0; k < overrideCount; k++)
            if (tmpOcc[i].rule && tmpOcc[i].uid == overrides[k].uid && tmpOcc[i].startUtc == overrides[k].startUtc)
            { tmpOcc[i] = tmpOcc[--tmpOccCount]; break; }
    sortOcc(tmpOcc, tmpOccCount);

    xSemaphoreTake(calMutex, portMAX_DELAY);
    memcpy(calOcc, tmpOcc, sizeof(Occ) * tmpOccCount);
    calOccCount = tmpOccCount;
    xSemaphoreGive(calMutex);

    lastSyncUtc = nowUtc();
    if (!enabled) snprintf(syncStatus, sizeof(syncStatus), "No calendars added");
    else if (report.length()) snprintf(syncStatus, sizeof(syncStatus), "%d/%d OK. %s", okCount, enabled, report.c_str());
    else snprintf(syncStatus, sizeof(syncStatus), "OK: %d calendar%s, %d upcoming", okCount, okCount == 1 ? "" : "s", calOccCount);
}

void syncTask(void*)
{
    for (;;)
    {
        bool due = syncRequested || (millis() - lastSyncMs > 15UL * 60UL * 1000UL);
        if (due)
        {
            if (WiFi.status() == WL_CONNECTED && timeValid())
            {
                syncRequested = false;
                lastSyncMs = millis();
                snprintf(syncStatus, sizeof(syncStatus), "Syncing...");
                doSync();
            }
            else snprintf(syncStatus, sizeof(syncStatus), "Waiting for WiFi + time");
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// =====================================================
// UPCOMING (calendar + manual reminders)
// =====================================================

int expandManual(Occ* out, int maxN, uint32_t nowU)
{
    int n = 0;
    int64_t nowL  = (int64_t)nowU + tzOffsetMin * 60LL;
    int64_t today = floorDiv(nowL, 86400);
    for (int i = 0; i < manualCount && n < maxN; i++)
    {
        Manual& r = manual[i];
        if (!r.on) continue;
        int64_t tod = r.hh * 3600 + r.mm * 60;
        for (int dd = 0; dd < 3 && n < maxN; dd++)
        {
            int64_t day;
            if (r.days == 0) { if (dd) break; day = daysFromCivil(r.y, r.mo, r.d); }
            else { day = today + dd; if (!(r.days & (1 << weekdayOf(day)))) continue; }
            int64_t occ = day * 86400 + tod;
            if (occ < nowL - 3600 || occ > nowL + 48 * 3600LL) continue;
            Occ& o = out[n++];
            o.startUtc = (uint32_t)(occ - tzOffsetMin * 60LL);
            strlcpy(o.title, r.title, sizeof(o.title));
            o.cal = CAL_MANUAL; o.uid = fnv1a(r.title) ^ (i * 7919u); o.rule = false; o.allDay = false;
        }
    }
    return n;
}

int getUpcoming(Occ* out, int maxN)
{
    int n = 0;
    xSemaphoreTake(calMutex, portMAX_DELAY);
    for (int i = 0; i < calOccCount && n < maxN; i++) out[n++] = calOcc[i];
    if (timeValid()) n += expandManual(out + n, maxN - n, nowUtc());
    xSemaphoreGive(calMutex);
    sortOcc(out, n);
    return n;
}

uint32_t occColor(const Occ& o)
{
    if (o.cal == CAL_MANUAL || o.cal >= MAX_CALS) return 0x8CFFFF;
    return cals[o.cal].color;
}

const char* occCalName(const Occ& o)
{
    if (o.cal == CAL_MANUAL || o.cal >= MAX_CALS) return "Reminder";
    return cals[o.cal].name;
}

// =====================================================
// OVERLAYS: TEXT / REMINDER / GIF
// =====================================================

PendingRem remQueue[4];
int remQCount = 0;
uint32_t firedKeys[64];
int firedIdx = 0;

bool wasFired(uint32_t k) { for (int i = 0; i < 64; i++) if (firedKeys[i] == k) return true; return false; }
void markFired(uint32_t k) { firedKeys[firedIdx] = k; firedIdx = (firedIdx + 1) % 64; }

void queueReminder(const char* title, const char* sub, uint32_t color)
{
    if (remQCount >= 4) return;
    strlcpy(remQueue[remQCount].title, title, sizeof(remQueue[0].title));
    strlcpy(remQueue[remQCount].sub, sub, sizeof(remQueue[0].sub));
    remQueue[remQCount].color = color;
    remQCount++;
}

void showText(const char* txt, int secs)
{
    stopGif();
    strlcpy(ovText, txt, sizeof(ovText));
    ovTextUntil = secs > 0 ? millis() + secs * 1000UL : 0;
    ovTextStart = millis();
    overlay = OV_TEXT;
    if (currentPhase == SLEEP || currentPhase == SLEEPY) enterPhase(IDLE);
    lastMotionTime = millis();
}

void stopOverlay()
{
    stopGif();
    overlay = OV_NONE;
    ovText[0] = 0;
}

void showNextReminder()
{
    PendingRem r = remQueue[0];
    for (int i = 1; i < remQCount; i++) remQueue[i - 1] = remQueue[i];
    remQCount--;

    if (overlay != OV_REMIND) overlayBeforeRemind = overlay;
    strlcpy(remTitle, r.title, sizeof(remTitle));
    strlcpy(remSub, r.sub, sizeof(remSub));
    remColor = r.color;
    remStart = millis();
    overlay  = OV_REMIND;
    if (currentPhase != IDLE) enterPhase(IDLE);
    eyeOpen = 0.2f;                         // pops open
    lastMotionTime = millis();
    Serial.printf(">> REMINDER: %s (%s)\n", remTitle, remSub);
}

void dismissReminder()
{
    if (overlay != OV_REMIND) return;
    if (remQCount > 0) { showNextReminder(); return; }
    overlay = (overlayBeforeRemind == OV_GIF && gifOpen) ? OV_GIF :
              (overlayBeforeRemind == OV_TEXT ? OV_TEXT : OV_NONE);
    if (overlay == OV_GIF) { spr.fillSprite(TFT_BLACK); spr.setSwapBytes(GIF_SWAP); }
}

void checkReminders()
{
    static unsigned long last = 0;
    if (millis() - last < 1000) return;
    last = millis();

    if (overlay == OV_TEXT && ovTextUntil && millis() > ovTextUntil) stopOverlay();
    if (overlay == OV_REMIND && millis() - remStart > (unsigned long)remindSecs * 1000UL) dismissReminder();
    if (!timeValid()) return;

    static Occ list[64];
    int n = getUpcoming(list, 64);
    uint32_t now = nowUtc();
    for (int i = 0; i < n; i++)
    {
        Occ& o = list[i];
        if (o.allDay) continue;
        for (int type = 0; type < 2; type++)
        {
            if (type == 0 && leadMin == 0) continue;
            uint32_t t = type == 0 ? o.startUtc - leadMin * 60 : o.startUtc;
            if (now < t || now >= t + 120) continue;
            uint32_t key = o.uid ^ (o.startUtc * 2654435761u) ^ (type ? 0x5bd1e995u : 0);
            if (wasFired(key)) continue;
            markFired(key);

            int64_t l = (int64_t)o.startUtc + tzOffsetMin * 60LL;
            int hh = (int)((l / 3600) % 24), mm = (int)((l / 60) % 60);
            char sub[40];
            if (type == 0) snprintf(sub, sizeof(sub), "%02d:%02d, in %d min", hh, mm, leadMin);
            else           snprintf(sub, sizeof(sub), "%02d:%02d, starting now", hh, mm);
            queueReminder(o.title, sub, occColor(o));
        }
    }
    if (overlay != OV_REMIND && remQCount > 0) showNextReminder();
}

// ---------------- face behaviour while text / reminder is shown ----------------
void updateOverlayFace()
{
    unsigned long now = millis();
    shakeX = 0; shakeY = 0;
    if (overlay == OV_REMIND)
    {
        unsigned long t = now - remStart;
        eyeOpen  = lerpF(eyeOpen, 0.62f + 0.06f * fabsf(sin(t / 160.0f)), 0.2f);
        faceTY   = -38 - (t < 2500 ? fabsf(sin(t / 140.0f)) * 6 : 0);
        targetPX = 0; targetPY = 3;
    }
    else
    {
        eyeOpen = lerpF(eyeOpen, 0.58f, 0.08f);
        faceTY  = -38;
        updateLook();
        targetPX *= 0.6f; targetPY *= 0.4f;
    }
    updateBlink();
}

int bigFont() { return (tft.fontsLoaded() & (1 << 4)) ? 4 : 2; }

// splits txt into lines no wider than maxW (current font), returns line count
int wrapLines(const char* txt, int maxW, String* lines, int maxN)
{
    int n = 0;
    String cur, word;
    String s = String(txt) + " ";
    bool overflow = false;
    for (unsigned i = 0; i < s.length(); i++)
    {
        char c = s[i];
        if (c != ' ') { word += c; continue; }
        if (!word.length()) continue;
        String cand = cur.length() ? cur + " " + word : word;
        if (spr.textWidth(cand) <= maxW || !cur.length()) cur = cand;
        else { if (n < maxN) lines[n++] = cur; else overflow = true; cur = word; }
        word = "";
    }
    if (cur.length()) { if (n < maxN) lines[n++] = cur; else overflow = true; }
    if (overflow && n) lines[n - 1] += "...";
    return n;
}

// draws word-wrapped text centred on cy; returns the y of the block's bottom edge
int drawWrapped(const char* txt, const uint8_t* smooth, int fallback, int maxW, int cy, int maxLines, uint16_t col, int lineGap)
{
    textFont(smooth, fallback);
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(col);
    String lines[4];
    int n = wrapLines(txt, maxW, lines, min(maxLines, 4));
    int lineH = spr.fontHeight() + lineGap;
    int y0 = cy - (n - 1) * lineH / 2;
    for (int i = 0; i < n; i++) spr.drawString(lines[i], 120, y0 + i * lineH);
    return y0 + (n - 1) * lineH + lineH / 2;
}

// message: big serif if it fits in two lines, otherwise a smaller size
void drawMessage(const char* txt, uint16_t col, uint16_t accent)
{
    String probe[4];
    textFont(FONT_SERIF_L, 4);
    int bottom;
    if (spr.textWidth(txt) <= 214) bottom = drawWrapped(txt, FONT_SERIF_L, 4, 214, 150, 1, col, -6);   // one line
    else if (wrapLines(txt, 178, probe, 4) <= 2) bottom = drawWrapped(txt, FONT_SERIF_L, 4, 178, 156, 2, col, -6);
    else        bottom = drawWrapped(txt, FONT_SERIF_M, 2, 182, 160, 3, col, -4);
    if (bottom + 10 < 214) spr.drawWideLine(108, bottom + 8, 132, bottom + 8, 2, accent, TFT_BLACK);   // hairline accent
}

void drawBell(int cx, int cy, float wiggle, uint16_t c)
{
    int o = (int)(wiggle * 4);
    spr.fillCircle(cx + o, cy - 9, 3, c);
    spr.fillRoundRect(cx - 9 + o, cy - 8, 18, 15, 7, c);
    spr.fillRect(cx - 12 + o, cy + 3, 24, 4, c);
    spr.fillCircle(cx - o, cy + 10, 3, c);
}

void drawOverlay()
{
    if (overlay == OV_TEXT)
    {
        float f = constrain((millis() - ovTextStart) / 450.0f, 0.0f, 1.0f);      // soft fade-in
        drawMessage(ovText, rgb(234 * f, 247 * f, 249 * f), rgb(60 * f, 200 * f, 220 * f));
    }
    else if (overlay == OV_REMIND)
    {
        unsigned long t = millis() - remStart;
        uint16_t c = hexTo565(remColor);
        float pulse = 0.5f + 0.5f * sin(t / 250.0f);
        for (int r = 114; r < 120; r++)
            spr.drawCircle(120, 120, r, r < 114 + (int)(pulse * 6) ? c : TFT_BLACK);
        drawBell(120, 116, sin(t / 90.0f) * (t < 3000 ? 1.0f : 0.3f), c);
        drawWrapped(remTitle, FONT_SERIF_M, 2, 176, 162, 2, TFT_WHITE, -4);
        textFont(FONT_SANS_S, 2);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(rgb(150, 170, 180));
        spr.drawString(remSub, 120, 202);
    }
}


// =====================================================
// CLOCK MODE
// eyes up top, big time in the middle, date below, seconds ring
// =====================================================

int lastClockMinute = -1;

void updateClock()
{
    unsigned long now = millis();
    shakeX = 0; shakeY = 0;
    eyeOpen = lerpF(eyeOpen, 0.40f, 0.06f);
    faceTY  = -28;
    updateLook();
    targetPX *= 0.5f; targetPY *= 0.3f;

    if (timeValid())
    {
        int64_t l = (int64_t)nowUtc() + tzOffsetMin * 60LL;
        int minute = (int)((l / 60) % 60);
        if (minute != lastClockMinute)                 // a blink every new minute
        {
            if (lastClockMinute >= 0) startBlink();
            lastClockMinute = minute;
        }
        if (minute == 0 && (l % 60) < 3)               // little hop on the hour
            faceTY -= fabsf(sin(now / 120.0f)) * 6;
    }
    updateBlink();
}

void drawClockFx()
{
    uint16_t cy  = rgb(140, 255, 255);
    uint16_t dim = rgb(25, 35, 45);

    if (!timeValid())
    {
        drawWrapped("--:--", FONT_CLOCK, 4, 200, 146, 1, cy, 0);
        textFont(FONT_SANS_S, 2); spr.setTextDatum(MC_DATUM); spr.setTextColor(rgb(110, 125, 135));
        spr.drawString("open the app to set the time", 120, 190);
        return;
    }

    int64_t l   = (int64_t)nowUtc() + tzOffsetMin * 60LL;
    int64_t day = floorDiv(l, 86400);
    int sec  = (int)(l % 60);
    int mn   = (int)((l / 60) % 60);
    int hr   = (int)((l / 3600) % 24);
    int y, m, d; civilFromDays(day, y, m, d);

    // seconds ring: ticks fill up through the minute, the current second glows
    for (int i = 0; i < 60; i++)
    {
        float a = -HALF_PI + i * (TWO_PI / 60);
        int r0 = (i % 5 == 0) ? 105 : 108;
        int x0 = 120 + (int)(cos(a) * r0),  y0 = 120 + (int)(sin(a) * r0);
        int x1 = 120 + (int)(cos(a) * 115), y1 = 120 + (int)(sin(a) * 115);
        uint16_t c = (i == sec) ? TFT_WHITE : (i < sec ? rgb(40, 140, 170) : dim);
        spr.drawWideLine(x0, y0, x1, y1, i == sec ? 4 : 3, c, TFT_BLACK);
    }

    // time
    char t[8];
    int h = hr;
    if (!clock24) { h = hr % 12; if (h == 0) h = 12; }
    snprintf(t, sizeof(t), clock24 ? "%02d:%02d" : "%d:%02d", h, mn);

    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(cy);
#ifdef SMOOTH_FONT
    textFont(FONT_CLOCK, 4);
    int tw = spr.textWidth(t);
    if (clock24) spr.drawString(t, 120, 146);
    else
    {
        // small am/pm beside the digits, the pair stays centred
        const char* ap = hr < 12 ? "am" : "pm";
        textFont(FONT_SANS_S, 2);
        int aw = spr.textWidth(ap);
        int left = 120 - (tw + 6 + aw) / 2;
        textFont(FONT_CLOCK, 4);
        spr.setTextColor(cy);
        spr.drawString(t, left + tw / 2, 146);
        textFont(FONT_SANS_S, 2);
        spr.setTextColor(rgb(90, 190, 205));
        spr.drawString(ap, left + tw + 6 + aw / 2, 162);
    }
#else
    if (tft.fontsLoaded() & (1 << 7)) { spr.setTextFont(7); spr.setTextSize(1); spr.drawString(t, 120, 148); }
    else { spr.setTextFont(4); spr.setTextSize(2); spr.drawString(t, 120, 148); spr.setTextSize(1); }
#endif

    // date + am/pm
    static const char* WD[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static const char* MO[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
    char dt[24];
    snprintf(dt, sizeof(dt), "%s, %d %s", WD[weekdayOf(day)], d, MO[m - 1]);
    textFont(FONT_SANS_S, 2);
    spr.setTextColor(rgb(120, 140, 150));
    spr.drawString(dt, 120, 192);
}

// ---------------- GIF player (AnimatedGIF) ----------------
static File gifFile;
static uint16_t gifLine[512];

void* GIFOpenFile(const char* fname, int32_t* pSize)
{
    gifFile = LittleFS.open(fname, "r");
    if (!gifFile) return nullptr;
    *pSize = gifFile.size();
    return (void*)&gifFile;
}

void GIFCloseFile(void* h) { File* f = static_cast<File*>(h); if (f) f->close(); }

int32_t GIFReadFile(GIFFILE* pFile, uint8_t* pBuf, int32_t iLen)
{
    File* f = static_cast<File*>(pFile->fHandle);
    int32_t n = iLen;
    if ((pFile->iSize - pFile->iPos) < iLen) n = pFile->iSize - pFile->iPos;
    if (n <= 0) return 0;
    n = (int32_t)f->read(pBuf, n);
    pFile->iPos = f->position();
    return n;
}

int32_t GIFSeekFile(GIFFILE* pFile, int32_t pos)
{
    File* f = static_cast<File*>(pFile->fHandle);
    f->seek(pos);
    pFile->iPos = (int32_t)f->position();
    return pFile->iPos;
}

void GIFDraw(GIFDRAW* pDraw)
{
    int w = pDraw->iWidth;
    if (w > 512) w = 512;
    int y = pDraw->iY + pDraw->y + gifOffY;
    if (y < 0 || y >= 240 || w < 1) return;
    uint8_t*  s   = pDraw->pPixels;
    uint16_t* pal = pDraw->pPalette;
    int x0 = pDraw->iX + gifOffX;

    if (pDraw->ucDisposalMethod == 2)
    {
        for (int x = 0; x < w; x++) if (s[x] == pDraw->ucTransparent) s[x] = pDraw->ucBackground;
        pDraw->ucHasTransparency = 0;
    }

    if (pDraw->ucHasTransparency)             // draw only the opaque runs
    {
        uint8_t t = pDraw->ucTransparent;
        int x = 0;
        while (x < w)
        {
            while (x < w && s[x] == t) x++;
            int start = x, n = 0;
            while (x < w && s[x] != t) gifLine[n++] = pal[s[x++]];
            if (n) spr.pushImage(x0 + start, y, n, 1, gifLine);
        }
    }
    else
    {
        for (int x = 0; x < w; x++) gifLine[x] = pal[s[x]];
        spr.pushImage(x0, y, w, 1, gifLine);
    }
}

void stopGif()
{
    if (gifOpen) { gif.close(); gifOpen = false; }
    gifName[0] = 0;
    spr.setSwapBytes(false);
    if (overlay == OV_GIF) overlay = OV_NONE;
}

bool startGif(const char* name, bool builtin)
{
    stopGif();
    int ok = 0;
    if (builtin)
    {
        for (int i = 0; i < BUILTIN_GIF_COUNT; i++)
            if (!strcmp(name, BUILTIN_GIFS[i].name))
                ok = gif.open((uint8_t*)BUILTIN_GIFS[i].data, BUILTIN_GIFS[i].size, GIFDraw);
    }
    else
    {
        String path = String("/gifs/") + name;
        ok = gif.open(path.c_str(), GIFOpenFile, GIFCloseFile, GIFReadFile, GIFSeekFile, GIFDraw);
    }
    if (!ok) { Serial.printf("GIF open failed: %s\n", name); return false; }

    gifOpen = true; gifBuiltin = builtin;
    strlcpy(gifName, name, sizeof(gifName));
    gifOffX = (240 - gif.getCanvasWidth()) / 2;
    gifOffY = (240 - gif.getCanvasHeight()) / 2;
    spr.fillSprite(TFT_BLACK);
    spr.setSwapBytes(GIF_SWAP);
    ovText[0] = 0;
    overlay = OV_GIF;
    if (currentPhase != IDLE) enterPhase(IDLE);
    gifNextFrame = 0;
    Serial.printf(">> GIF: %s (%dx%d)\n", name, gif.getCanvasWidth(), gif.getCanvasHeight());
    return true;
}

void gifTick()
{
    if (!gifOpen) { overlay = OV_NONE; return; }
    if (millis() < gifNextFrame) return;
    int d = 0;
    int r = gif.playFrame(false, &d);
    spr.pushSprite(0, 0);
    if (r == 0) gif.reset();
    else if (r < 0) { stopGif(); return; }
    gifNextFrame = millis() + max(d, 20);
}

// =====================================================
// CONFIG  (LittleFS /config.json)
// =====================================================

bool fsOK = false;

void configToJson(JsonDocument& doc)
{
    doc["tz"] = tzOffsetMin;
    doc["lead"] = leadMin;
    doc["remindSecs"] = remindSecs;
    doc["clock24"] = clock24;
    JsonArray ca = doc["calendars"].to<JsonArray>();
    for (int i = 0; i < calCount; i++)
    {
        JsonObject c = ca.add<JsonObject>();
        char hex[8]; snprintf(hex, sizeof(hex), "#%06lX", (unsigned long)cals[i].color);
        c["name"] = cals[i].name; c["url"] = cals[i].url; c["color"] = hex; c["on"] = cals[i].on;
    }
    JsonArray ra = doc["reminders"].to<JsonArray>();
    for (int i = 0; i < manualCount; i++)
    {
        Manual& m = manual[i];
        JsonObject r = ra.add<JsonObject>();
        char tm[6]; snprintf(tm, sizeof(tm), "%02d:%02d", m.hh, m.mm);
        r["title"] = m.title; r["time"] = tm; r["on"] = m.on;
        JsonArray d = r["days"].to<JsonArray>();
        for (int k = 0; k < 7; k++) if (m.days & (1 << k)) d.add(k);
        if (m.days == 0) { char dt[11]; snprintf(dt, sizeof(dt), "%04d-%02d-%02d", m.y, m.mo, m.d); r["date"] = dt; }
        else r["date"] = "";
    }
}

void applyConfig(JsonDocument& doc)
{
    xSemaphoreTake(calMutex, portMAX_DELAY);
    tzOffsetMin = doc["tz"] | tzOffsetMin;
    leadMin     = constrain((int)(doc["lead"] | leadMin), 0, 120);
    remindSecs  = constrain((int)(doc["remindSecs"] | remindSecs), 10, 600);
    clock24     = doc["clock24"] | clock24;

    if (doc["calendars"].is<JsonArray>())
    {
        calCount = 0;
        for (JsonObject c : doc["calendars"].as<JsonArray>())
        {
            if (calCount >= MAX_CALS) break;
            CalCfg& k = cals[calCount++];
            strlcpy(k.name, c["name"] | "Calendar", sizeof(k.name));
            strlcpy(k.url, c["url"] | "", sizeof(k.url));
            k.color = parseHexColor(c["color"] | "#8CFFFF");
            k.on = c["on"] | true;
        }
    }
    if (doc["reminders"].is<JsonArray>())
    {
        manualCount = 0;
        for (JsonObject r : doc["reminders"].as<JsonArray>())
        {
            if (manualCount >= MAX_MANUAL) break;
            Manual& m = manual[manualCount];
            strlcpy(m.title, r["title"] | "Reminder", sizeof(m.title));
            const char* tm = r["time"] | "09:00";
            m.hh = constrain(atoi(tm), 0, 23);
            m.mm = strchr(tm, ':') ? constrain(atoi(strchr(tm, ':') + 1), 0, 59) : 0;
            m.days = 0;
            for (int d : r["days"].as<JsonArray>()) if (d >= 0 && d < 7) m.days |= (1 << d);
            const char* dt = r["date"] | "";
            m.y = 0; m.mo = 1; m.d = 1;
            if (m.days == 0)
            {
                if (strlen(dt) < 10) continue;               // one-off needs a date
                m.y = atoi(dt); m.mo = atoi(dt + 5); m.d = atoi(dt + 8);
            }
            m.on = r["on"] | true;
            manualCount++;
        }
    }
    xSemaphoreGive(calMutex);
}

void saveConfig()
{
    if (!fsOK) return;
    JsonDocument doc;
    configToJson(doc);
    File f = LittleFS.open("/config.json", "w");
    if (f) { serializeJson(doc, f); f.close(); }
}

void loadConfig()
{
    if (!fsOK || !LittleFS.exists("/config.json")) return;
    File f = LittleFS.open("/config.json", "r");
    JsonDocument doc;
    if (!deserializeJson(doc, f)) applyConfig(doc);
    f.close();
}

// =====================================================
// WIFI + SETUP PORTAL
// =====================================================

WebServer  server(80);
DNSServer  dns;
Preferences prefs;
bool   apMode = false;            // true only in first-time setup mode
String ipStr  = "";
String apIpStr = "192.168.4.1";
#define SETUP_SSID  "Dokira-Setup"
#define DIRECT_SSID "Dokira"
#define DIRECT_PASS "dokira123"

// ---------------- startup screen: logo + a few lines ----------------
// logo drawn from an 8-bit alpha mask, brightness scaled by fade (0..1)
void drawLogo(int cx, int cy, float fade)
{
    int x0 = cx - LOGO_W / 2, y0 = cy - LOGO_H / 2;
    for (int y = 0; y < LOGO_H; y++)
        for (int x = 0; x < LOGO_W; x++)
        {
            uint8_t a = pgm_read_byte(&LOGO_MASK[y * LOGO_W + x]);
            if (a < 8) continue;
            uint8_t v = (uint8_t)(a * fade);
            spr.drawPixel(x0 + x, y0 + y, spr.color565(v, v, v));
        }
}

String bootL1, bootL2, bootL3;

void bootFrame(float fade)
{
    spr.fillSprite(TFT_BLACK);
    drawLogo(120, bootL1.length() ? 92 : 118, fade);
    if (bootL1.length())
    {
        auto dimmed = [&](uint8_t r, uint8_t g, uint8_t b) { return spr.color565(r * fade, g * fade, b * fade); };
        textFont(FONT_SANS_S, 2);
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(dimmed(200, 210, 215)); spr.drawString(bootL1, 120, 134);
        spr.setTextColor(dimmed(140, 255, 255)); spr.drawString(bootL2, 120, 156);
        spr.setTextColor(dimmed(120, 140, 150)); spr.drawString(bootL3, 120, 178);
    }
    spr.pushSprite(0, 0);
}

void bootScreen(const char* l1, const char* l2, const char* l3)
{
    bootL1 = l1; bootL2 = l2; bootL3 = l3;
    bootFrame(1.0f);
}

void splashIn()                 // logo fades in on boot
{
    bootL1 = ""; bootL2 = ""; bootL3 = "";
    for (int i = 0; i <= 20; i++) { bootFrame(i / 20.0f); delay(30); }
    delay(500);
}

void splashOut()                // whatever is on the startup screen fades away
{
    for (int i = 20; i >= 0; i--) { bootFrame(i / 20.0f); delay(20); }
}

void wifiInit()
{
    prefs.begin("dokira", false);
    String ssid = prefs.getString("ssid", "");
    String pass = prefs.getString("pass", "");

    // hold the button while powering on / pressing RESET → setup mode (change Wi-Fi)
    if (digitalRead(BTN_PIN) == LOW)
    {
        Serial.println("Button held at boot → setup mode");
        ssid = "";
    }

    WiFi.setHostname("dokira");

    // ---------- nothing saved → setup mode (open network + pop-up page) ----------
    if (!ssid.length())
    {
        apMode = true;
        WiFi.mode(WIFI_AP_STA);
        WiFi.softAP(SETUP_SSID);
        WiFi.setSleep(false);
        dns.start(53, "*", WiFi.softAPIP());
        ipStr = apIpStr = WiFi.softAPIP().toString();
        Serial.printf("Setup mode: join WiFi '%s', open http://%s\n", SETUP_SSID, ipStr.c_str());
        bootScreen("Join WiFi: " SETUP_SSID, "then open", ipStr.c_str());
        delay(6000);
        return;
    }

    // ---------- saved network + Dokira's own Wi-Fi at the same time ----------
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(DIRECT_SSID, DIRECT_PASS);
    apIpStr = WiFi.softAPIP().toString();
    dns.start(53, "*", WiFi.softAPIP());       // phones joining "Dokira" get the app page popped up

    bootScreen("Connecting to", ssid.c_str(), "");
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(), pass.c_str());
    WiFi.setSleep(false);                      // no Wi-Fi power saving: phones' requests get answered instantly
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(200);

    MDNS.begin("dokira");                      // dokira.local on both networks
    MDNS.addService("http", "tcp", 80);

    if (WiFi.status() == WL_CONNECTED)
    {
        ipStr = WiFi.localIP().toString();
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        Serial.printf("WiFi OK  →  http://%s  (or join '%s' → http://%s)\n", ipStr.c_str(), DIRECT_SSID, apIpStr.c_str());
        bootScreen(("On " + ssid + ":").c_str(), ipStr.c_str(), "Dokira WiFi: 192.168.4.1");
        delay(2500);
    }
    else
    {
        // saved network not around → stop searching (it disturbs Dokira's own Wi-Fi), run direct only
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        ipStr = apIpStr;
        Serial.printf("Couldn't reach '%s'. Direct mode: join '%s' (password %s) → http://%s\n",
                      ssid.c_str(), DIRECT_SSID, DIRECT_PASS, apIpStr.c_str());
        bootScreen("Join WiFi: " DIRECT_SSID, "password " DIRECT_PASS, "then open 192.168.4.1");
        delay(6000);
    }
}

// =====================================================
// WEB API
// =====================================================

void sendJsonCode(JsonDocument& doc, int code)
{
    String out;
    serializeJson(doc, out);
    server.send(code, "application/json", out);
}

void sendJson(JsonDocument& doc) { sendJsonCode(doc, 200); }

void sendOkMsg(bool ok, const char* err)
{
    JsonDocument d; d["ok"] = ok; if (!ok) d["err"] = err;
    sendJsonCode(d, ok ? 200 : 400);
}

void sendOk() { sendOkMsg(true, ""); }

String cleanName(String n)
{
    int slash = n.lastIndexOf('/'); if (slash >= 0) n = n.substring(slash + 1);
    String o;
    for (unsigned i = 0; i < n.length() && o.length() < 28; i++)
    {
        char c = n[i];
        if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') o += c;
        else if (c == ' ') o += '_';
    }
    o.toLowerCase();
    if (!o.endsWith(".gif")) o += ".gif";
    return o;
}

void apiStatus()
{
    JsonDocument d;
    d["mode"] = currentMode; d["phase"] = (int)currentPhase; d["overlay"] = overlay;
    d["gif"] = gifName; d["gifBuiltin"] = gifBuiltin; d["text"] = ovText;
    d["rem"] = overlay == OV_REMIND ? remTitle : "";
    bool online = WiFi.status() == WL_CONNECTED;
    d["ip"] = ipStr; d["apIp"] = apIpStr; d["ap"] = apMode; d["online"] = online;
    d["ssid"] = online ? WiFi.SSID() : String("");
    d["direct"] = DIRECT_SSID; d["directPass"] = DIRECT_PASS;
    d["heap"] = ESP.getFreeHeap();
    d["fsUsed"] = fsOK ? LittleFS.usedBytes() : 0; d["fsTotal"] = fsOK ? LittleFS.totalBytes() : 0;
    d["time"] = nowUtc(); d["timeOk"] = timeValid();
    d["sync"] = syncStatus; d["lastSync"] = lastSyncUtc;
    d["tilt"] = tiltEnabled; d["mpu"] = mpuOK;
    sendJson(d);
}

void apiMode()
{
    int m = server.arg("m").toInt();
    if (m < 0 || m >= MODE_COUNT) { sendOkMsg(false, "bad mode"); return; }
    stopOverlay();
    setMode(m);
    if (currentPhase != IDLE) enterPhase(IDLE);
    sendOk();
}

void apiAction()
{
    String a = server.arg("a");
    if (overlay == OV_GIF || overlay == OV_TEXT) stopOverlay();
    if      (a == "poke")  onDoubleTap();
    else if (a == "angry") triggerShake();
    else if (a == "dizzy") { lastShakeTime = 0; triggerDizzy(); }
    else if (a == "sleep") goSleepy(true);
    else if (a == "wake")  wakeUp();
    else if (a == "tilt")  onTripleTap();
    else { sendOkMsg(false, "unknown action"); return; }
    sendOk();
}

void apiText()
{
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOkMsg(false, "bad json"); return; }
    const char* t = d["text"] | "";
    if (!t[0]) { stopOverlay(); sendOk(); return; }
    showText(t, d["secs"] | 0);
    sendOk();
}

void apiGifs()
{
    JsonDocument d;
    JsonArray a = d.to<JsonArray>();
    for (int i = 0; i < BUILTIN_GIF_COUNT; i++)
    {
        JsonObject o = a.add<JsonObject>();
        o["name"] = BUILTIN_GIFS[i].name; o["size"] = BUILTIN_GIFS[i].size; o["builtin"] = true;
    }
    if (fsOK)
    {
        File root = LittleFS.open("/gifs");
        File f = root.openNextFile();
        while (f)
        {
            if (!f.isDirectory())
            {
                JsonObject o = a.add<JsonObject>();
                o["name"] = String(f.name()); o["size"] = f.size(); o["builtin"] = false;
            }
            f = root.openNextFile();
        }
    }
    sendJson(d);
}

void apiGifRaw()          // lets the app show GIF previews
{
    String n = server.arg("name");
    server.sendHeader("Cache-Control", "max-age=86400");
    if (server.arg("builtin") == "1")
    {
        for (int i = 0; i < BUILTIN_GIF_COUNT; i++)
            if (n == BUILTIN_GIFS[i].name)
            { server.send_P(200, "image/gif", (const char*)BUILTIN_GIFS[i].data, BUILTIN_GIFS[i].size); return; }
    }
    else if (fsOK)
    {
        File f = LittleFS.open("/gifs/" + cleanName(n), "r");
        if (f) { server.streamFile(f, "image/gif"); f.close(); return; }
    }
    server.send(404, "text/plain", "not found");
}

void apiGifPlay()
{
    bool ok = startGif(server.arg("name").c_str(), server.arg("builtin") == "1");
    sendOkMsg(ok, "could not open GIF");
}

void apiGifDelete()
{
    String n = cleanName(server.arg("name"));
    if (gifOpen && !gifBuiltin && n == gifName) stopGif();
    bool ok = fsOK && LittleFS.remove("/gifs/" + n);
    sendOkMsg(ok, "not found");
}

File   upFile;
String upName, upErr;
bool   upOK = false;

void uploadChunk()
{
    HTTPUpload& up = server.upload();
    if (up.status == UPLOAD_FILE_START)
    {
        upName = cleanName(up.filename);
        stopGif();
        upFile = fsOK ? LittleFS.open("/gifs/" + upName, "w") : File();
        upOK = (bool)upFile;
        upErr = upOK ? "" : "storage not available";
        spr.setSwapBytes(false);
        spr.fillSprite(TFT_BLACK);
        drawNote(112, 112, 9, rgb(140, 255, 255));
        textFont(FONT_SANS_S, 2); spr.setTextDatum(MC_DATUM); spr.setTextColor(rgb(140, 255, 255));
        spr.drawString("receiving GIF...", 120, 150);
        spr.pushSprite(0, 0);
    }
    else if (up.status == UPLOAD_FILE_WRITE)
    {
        if (upOK && upFile.write(up.buf, up.currentSize) != up.currentSize) { upOK = false; upErr = "storage full"; }
    }
    else if (up.status == UPLOAD_FILE_END || up.status == UPLOAD_FILE_ABORTED)
    {
        if (upFile) upFile.close();
        if (up.status == UPLOAD_FILE_ABORTED) { upOK = false; upErr = "upload aborted"; }
        if (!upOK && fsOK) LittleFS.remove("/gifs/" + upName);
        Serial.printf("Upload %s: %s (%u bytes)\n", upName.c_str(), upOK ? "ok" : upErr.c_str(), up.totalSize);
    }
}

void uploadDone()
{
    JsonDocument d;
    d["ok"] = upOK; d["name"] = upName; if (!upOK) d["err"] = upErr;
    sendJsonCode(d, upOK ? 200 : 400);
}

void apiConfigGet()
{
    JsonDocument d;
    xSemaphoreTake(calMutex, portMAX_DELAY);
    configToJson(d);
    xSemaphoreGive(calMutex);
    sendJson(d);
}

void apiConfigPost()
{
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOkMsg(false, "bad json"); return; }
    applyConfig(d);
    xSemaphoreTake(calMutex, portMAX_DELAY);
    saveConfig();
    xSemaphoreGive(calMutex);
    syncRequested = true;
    sendOk();
}

void apiUpcoming()
{
    static Occ list[64];
    int n = getUpcoming(list, 64);
    JsonDocument d;
    JsonArray a = d.to<JsonArray>();
    uint32_t now = nowUtc();
    for (int i = 0; i < n; i++)
    {
        if (!list[i].allDay && list[i].startUtc + 3600 < now) continue;
        JsonObject o = a.add<JsonObject>();
        char hex[8]; snprintf(hex, sizeof(hex), "#%06lX", (unsigned long)occColor(list[i]));
        o["t"] = list[i].startUtc; o["title"] = list[i].title; o["cal"] = occCalName(list[i]);
        o["color"] = hex; o["allDay"] = list[i].allDay;
    }
    sendJson(d);
}

void apiTime()
{
    uint32_t epoch = (uint32_t)strtoul(server.arg("epoch").c_str(), nullptr, 10);
    if (epoch > 1700000000 && (!timeValid() || abs((long)(epoch - nowUtc())) > 120))
    {
        struct timeval tv = { (time_t)epoch, 0 };
        settimeofday(&tv, nullptr);
        syncRequested = true;
    }
    if (server.hasArg("tz"))
    {
        int tz = server.arg("tz").toInt();
        if (tz != tzOffsetMin && tz >= -720 && tz <= 840)
        {
            xSemaphoreTake(calMutex, portMAX_DELAY);
            tzOffsetMin = tz; saveConfig();
            xSemaphoreGive(calMutex);
            syncRequested = true;
        }
    }
    sendOk();
}

void apiWifiScan()
{
    int n = WiFi.scanNetworks();
    JsonDocument d;
    JsonArray a = d.to<JsonArray>();
    for (int i = 0; i < n && i < 20; i++)
    {
        JsonObject o = a.add<JsonObject>();
        o["ssid"] = WiFi.SSID(i); o["rssi"] = WiFi.RSSI(i);
    }
    WiFi.scanDelete();
    sendJson(d);
}

void apiWifiSave()
{
    String ssid = server.arg("ssid"), pass = server.arg("pass");
    if (!ssid.length()) { sendOkMsg(false, "no network name"); return; }
    prefs.putString("ssid", ssid);
    prefs.putString("pass", pass);
    sendOk();
    bootScreen("Saved! Restarting...", ssid.c_str(), "");
    delay(800);
    ESP.restart();
}

void webInit()
{
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", APP_HTML); });
    server.on("/apple-touch-icon.png", HTTP_GET, []() {
        server.sendHeader("Cache-Control", "max-age=604800");
        server.send_P(200, "image/png", (const char*)APP_ICON_PNG, APP_ICON_PNG_LEN);
    });
    server.on("/api/status",        HTTP_GET,  apiStatus);
    server.on("/api/mode",          HTTP_POST, apiMode);
    server.on("/api/action",        HTTP_POST, apiAction);
    server.on("/api/text",          HTTP_POST, apiText);
    server.on("/api/gifs",          HTTP_GET,  apiGifs);
    server.on("/api/gif/play",      HTTP_POST, apiGifPlay);
    server.on("/api/gif/raw",       HTTP_GET,  apiGifRaw);
    server.on("/api/gif/stop",      HTTP_POST, []() { stopGif(); sendOk(); });
    server.on("/api/gif/delete",    HTTP_POST, apiGifDelete);
    server.on("/upload",            HTTP_POST, uploadDone, uploadChunk);
    server.on("/api/config",        HTTP_GET,  apiConfigGet);
    server.on("/api/config",        HTTP_POST, apiConfigPost);
    server.on("/api/upcoming",      HTTP_GET,  apiUpcoming);
    server.on("/api/sync",          HTTP_POST, []() { syncRequested = true; sendOk(); });
    server.on("/api/remind/test",   HTTP_POST, []() { queueReminder("Test reminder", "this is how it looks", 0xFF7AB6); sendOk(); });
    server.on("/api/remind/dismiss",HTTP_POST, []() { dismissReminder(); sendOk(); });
    server.on("/api/time",          HTTP_POST, apiTime);
    server.on("/api/wifi/scan",     HTTP_GET,  apiWifiScan);
    server.on("/api/wifi",          HTTP_POST, apiWifiSave);
    server.onNotFound([]() {
        // a phone on Dokira's own Wi-Fi checking for internet → send it to the app (pop-up page)
        String host = server.hostHeader();
        bool ours = host == ipStr || host == apIpStr || host.startsWith("dokira");
        if (apMode || !ours) { server.sendHeader("Location", "http://" + apIpStr + "/", true); server.send(302, "text/plain", ""); }
        else server.send(404, "text/plain", "not found");
    });
    server.begin();
}

void connectedInit()
{
    calMutex = xSemaphoreCreateMutex();

    fsOK = LittleFS.begin(true);
    if (!fsOK) fsOK = LittleFS.begin(true, "/littlefs", 10, "ffat");
    if (fsOK && !LittleFS.exists("/gifs")) LittleFS.mkdir("/gifs");
    Serial.println(fsOK ? "Storage OK" : "Storage FAILED (check Partition Scheme)");
    if (fsOK) Serial.printf("Storage: %u / %u bytes used\n", (unsigned)LittleFS.usedBytes(), (unsigned)LittleFS.totalBytes());

    gif.begin(GIF_PALETTE_RGB565_LE);
    loadConfig();
    wifiInit();
    webInit();
    xTaskCreatePinnedToCore(syncTask, "calsync", 16384, nullptr, 1, nullptr, 0);
}

void connectedLoop()
{
    server.handleClient();
    dns.processNextRequest();
    checkReminders();
}


// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);
    delay(300);

    pinMode(BTN_PIN, INPUT_PULLUP);

    tft.init();
    tft.setRotation(0);
    tft.fillScreen(TFT_BLACK);

    spr.setColorDepth(16);
    spr.createSprite(240, 240);

    randomSeed(esp_random());
    splashIn();            // logo fades in while the sensor calibrates

    mpuOK = mpuInit();     // keep Dokira still during boot (gyro calibration)
    Serial.println(mpuOK ? "MPU6050 OK" : "MPU6050 NOT FOUND — check SDA/SCL wiring");

    connectedInit();       // storage, WiFi, phone app, calendar sync

    lastMotionTime = millis();
    setMode(M_NORMAL);
    bannerUntil = 0;
    enterPhase(IDLE);

    splashOut();
    eyeOpen = 0.0f;        // eyes start closed and open up: Dokira waking up
    blinkMul = 1.0f;
    blinkTimer = millis(); nextBlink = 2500;
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
    connectedLoop();
    updateButton();

    if (overlay == OV_GIF) { gifTick(); delay(2); return; }

    updateSensor();
    updatePhase();
    updateBehaviour();
    drawFrame();

    delay(currentPhase == SLEEP ? 40 : 16);   // slower frame rate while asleep
}
