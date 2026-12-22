// Run from the project folder:
//   g++ -std=c++11 -Wall -Wextra tests/test_logic.cpp -o test_logic && ./test_logic
#include <cstdio>
#include <vector>
#include "../firmware/tailguard/warning_logic.h"

static int failed = 0, passed = 0;
#define CHECK(x) do { if (x) passed++; else { failed++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static int feedAll(LD2451Parser& p, const std::vector<uint8_t>& bytes) {
  int frames = 0;
  for (uint8_t b : bytes) if (p.feed(b)) frames++;
  return frames;
}

static RadarTarget car(int distance, int speed, int angle = 0, uint8_t dir = 0) {
  return {angle, distance, dir, speed, 20};
}

static Level levelFor(const RadarTarget& t) { return levelForTarget(t, Config()); }

int main() {
  // Example frame from the protocol document: three targets.
  const std::vector<uint8_t> frame = {
      0xF4, 0xF3, 0xF2, 0xF1, 0x11, 0x00, 0x03, 0x01,
      0x8A, 0x28, 0x00, 0x3C, 0x15,
      0x8A, 0x1E, 0x01, 0x3C, 0x0F,
      0x76, 0x5F, 0x00, 0x3C, 0x0F,
      0xF8, 0xF7, 0xF6, 0xF5};

  LD2451Parser p;
  CHECK(feedAll(p, frame) == 1);
  CHECK(p.count == 3);
  CHECK(p.targets[0].angleDeg == 10 && p.targets[0].distanceM == 40);
  CHECK(p.targets[0].direction == 0 && p.targets[0].speedKmh == 60);
  CHECK(p.targets[1].direction == 1);
  CHECK(p.targets[2].angleDeg == -10 && p.targets[2].distanceM == 95);

  // Noise before the frame, then a broken frame, then a good one.
  std::vector<uint8_t> noisy = {0x00, 0xF4, 0xF3, 0x55};
  noisy.insert(noisy.end(), frame.begin(), frame.end() - 4);
  noisy.insert(noisy.end(), frame.begin(), frame.end());
  LD2451Parser p2;
  CHECK(feedAll(p2, noisy) == 1);
  CHECK(p2.count == 3);

  // Impossible length must not stall the parser.
  std::vector<uint8_t> huge = {0xF4, 0xF3, 0xF2, 0xF1, 0xFF, 0xFF};
  huge.insert(huge.end(), frame.begin(), frame.end());
  LD2451Parser p3;
  CHECK(feedAll(p3, huge) == 1);

  // "No target" frame.
  CHECK(feedAll(p, {0xF4, 0xF3, 0xF2, 0xF1, 0x00, 0x00, 0xF8, 0xF7, 0xF6, 0xF5}) == 1);
  CHECK(p.count == 0);

  // Warning levels at 60 km/h.
  CHECK(levelFor(car(101, 60)) == LEVEL_PRESENT);
  CHECK(levelFor(car(100, 60)) == LEVEL_APPROACHING);
  CHECK(levelFor(car(59, 60)) == LEVEL_APPROACHING);
  CHECK(levelFor(car(58, 60)) == LEVEL_URGENT);
  // Targets that should not raise the level.
  CHECK(levelFor(car(30, 60, 0, 1)) == LEVEL_PRESENT);  // driving away
  CHECK(levelFor(car(30, 60, 15)) == LEVEL_PRESENT);    // off to one side
  CHECK(levelFor(car(5, 3)) == LEVEL_PRESENT);          // walking pace
  CHECK(levelFor(car(30, 0)) == LEVEL_PRESENT);         // not moving

  WarningController w;
  CHECK(w.level(0) == LEVEL_OFF);  // daylight
  w.updateLight(500);
  CHECK(w.level(0) == LEVEL_PRESENT);
  w.updateLight(1500);             // between thresholds: stays night
  CHECK(w.level(0) == LEVEL_PRESENT);

  RadarTarget near = car(40, 60), mid = car(90, 60);
  w.onTargets(&near, 1, 1000);
  CHECK(w.level(1000) == LEVEL_URGENT);
  w.onTargets(&mid, 1, 2000);      // a lower level does not cut the hold short
  CHECK(w.level(2500) == LEVEL_URGENT);
  CHECK(w.level(3000) == LEVEL_PRESENT);

  // millis() wrap-around.
  w.onTargets(&near, 1, 0xFFFFFF00u);
  CHECK(w.level(0x00000100u) == LEVEL_URGENT);
  CHECK(w.level(0x00001000u) == LEVEL_PRESENT);

  w.updateLight(3000);
  CHECK(w.level(5000) == LEVEL_OFF);

  printf("%d passed, %d failed\n", passed, failed);
  return failed ? 1 : 0;
}
