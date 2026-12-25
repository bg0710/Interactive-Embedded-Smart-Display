// Types shared across the Dokira sketch.
// They live in a header so Arduino's auto-generated function prototypes can see them.
#pragma once
#include <Arduino.h>

#define MAX_CALS   5
#define MAX_MANUAL 24
#define MAX_OCC    48
#define CAL_MANUAL 255

struct CalCfg   { char name[24]; char url[320]; uint32_t color; bool on; };
struct Manual   { char title[48]; uint8_t hh, mm, days; int16_t y; int8_t mo, d; bool on; };   // days: bit0=Sun..bit6=Sat, 0 = one-off date
struct Occ      { uint32_t startUtc; char title[48]; uint8_t cal; uint32_t uid; bool rule; bool allDay; };
struct Override { uint32_t uid; uint32_t startUtc; };
struct PendingRem { char title[64]; char sub[40]; uint32_t color; };

class IcsParser;   // defined in dokira_app.ino
