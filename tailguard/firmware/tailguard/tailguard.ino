// TailGuard: rear warning unit for stopped or slow vehicles (ESP32).
#include "ld2451_parser.h"
#include "warning_logic.h"

// 1 = no radar needed: a made-up vehicle approaches again and again.
#define SIMULATE_RADAR 0
// 1 = treat it as night, for indoor demos.
#define FORCE_DARK 0

const int PIN_RADAR_RX = 16;  // to radar TX
const int PIN_RADAR_TX = 17;  // to radar RX
const int PIN_LIGHT = 34;     // light sensor divider
const int PIN_LAMP = 25;      // MOSFET gate for the amber LEDs
const int PIN_BUZZER = 26;    // active buzzer

LD2451Parser parser;
WarningController controller;
uint32_t lastFrameMs = 0;
uint32_t lastStatusMs = 0;

#if SIMULATE_RADAR
// One run every 12 s: starts at 100 m and closes at 60 km/h.
void simulate(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 100) return;
  last = now;
  float distance = 100.0f - (now % 12000) / 1000.0f * (60.0f / 3.6f);
  if (distance > 0) {
    RadarTarget t = {0, static_cast<int>(distance), controller.config.approachingByte, 60, 20};
    controller.onTargets(&t, 1, now);
  }
  lastFrameMs = now;
}
#endif

void drive(Level level, uint32_t now) {
  // Half period in ms and lamp brightness for each level.
  static const uint16_t HALF_MS[4] = {0, 500, 250, 125};
  static const uint8_t BRIGHT[4] = {0, 100, 180, 255};

  bool on = level != LEVEL_OFF && (now / HALF_MS[level]) % 2 == 0;
  analogWrite(PIN_LAMP, on ? BRIGHT[level] : 0);
  digitalWrite(PIN_BUZZER, on && level == LEVEL_URGENT ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, PIN_RADAR_RX, PIN_RADAR_TX);
  pinMode(PIN_LAMP, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  if (SIMULATE_RADAR) Serial.println("SIMULATED radar data");
}

void loop() {
  uint32_t now = millis();
  controller.updateLight(FORCE_DARK ? 0 : analogRead(PIN_LIGHT));

#if SIMULATE_RADAR
  simulate(now);
#else
  while (Serial2.available()) {
    if (parser.feed(Serial2.read())) {
      lastFrameMs = now;
      controller.onTargets(parser.targets, parser.count, now);
      for (int i = 0; i < parser.count; i++) {
        const RadarTarget& t = parser.targets[i];
        Serial.printf("target d=%dm v=%dkm/h angle=%d dir=%u snr=%d\n",
                      t.distanceM, t.speedKmh, t.angleDeg, t.direction, t.snr);
      }
    }
  }
#endif

  Level level = controller.level(now);
  drive(level, now);

  if (now - lastStatusMs >= 1000) {
    lastStatusMs = now;
    // The lamp keeps blinking at Level 1 even if the radar stops talking.
    Serial.printf("level=%d light=%d%s\n", level, analogRead(PIN_LIGHT),
                  now - lastFrameMs > 3000 ? " (no radar frames)" : "");
  }
}
