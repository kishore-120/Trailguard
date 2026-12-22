// Decides the warning level. No Arduino calls, so it can be tested on a PC.
#pragma once
#include <stdint.h>
#include "ld2451_parser.h"

enum Level { LEVEL_OFF = 0, LEVEL_PRESENT = 1, LEVEL_APPROACHING = 2, LEVEL_URGENT = 3 };

struct Config {
  int darkBelow = 1200;        // light sensor reading (0-4095) that means night
  int lightAbove = 1800;       // reading that means day again
  float approachingSec = 6.0f; // Level 2 at or under this time to reach
  float urgentSec = 3.5f;      // Level 3 at or under this time to reach
  int maxAngleDeg = 10;        // ignore targets further off the centre line
  int minSpeedKmh = 5;         // ignore very slow movement
  uint32_t holdMs = 2000;      // keep a raised level this long
  uint8_t approachingByte = 0x00;  // verify on your radar, see README
};

inline Level levelForTarget(const RadarTarget& t, const Config& c) {
  if (t.direction != c.approachingByte) return LEVEL_PRESENT;
  if (t.speedKmh <= 0 || t.speedKmh < c.minSpeedKmh) return LEVEL_PRESENT;
  if (t.angleDeg > c.maxAngleDeg || t.angleDeg < -c.maxAngleDeg) return LEVEL_PRESENT;
  float secondsToReach = t.distanceM / (t.speedKmh / 3.6f);
  if (secondsToReach <= c.urgentSec) return LEVEL_URGENT;
  if (secondsToReach <= c.approachingSec) return LEVEL_APPROACHING;
  return LEVEL_PRESENT;
}

class WarningController {
 public:
  Config config;

  void updateLight(int reading) {
    if (reading < config.darkBelow) dark_ = true;
    else if (reading > config.lightAbove) dark_ = false;
  }

  void onTargets(const RadarTarget* targets, int count, uint32_t nowMs) {
    Level worst = LEVEL_PRESENT;
    for (int i = 0; i < count; i++) {
      Level l = levelForTarget(targets[i], config);
      if (l > worst) worst = l;
    }
    if (worst > LEVEL_PRESENT && worst >= heldLevel(nowMs)) {
      held_ = worst;
      heldSince_ = nowMs;
    }
  }

  Level level(uint32_t nowMs) const { return dark_ ? heldLevel(nowMs) : LEVEL_OFF; }

 private:
  bool dark_ = false;
  Level held_ = LEVEL_PRESENT;
  uint32_t heldSince_ = 0;

  // Unsigned subtraction stays correct when millis() wraps around.
  Level heldLevel(uint32_t nowMs) const {
    if (held_ > LEVEL_PRESENT && nowMs - heldSince_ < config.holdMs) return held_;
    return LEVEL_PRESENT;
  }
};
