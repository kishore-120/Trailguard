// Parser for HLK-LD2451 report frames.
// Layout (Hi-Link serial protocol V1.02):
//   F4 F3 F2 F1 | length (2 bytes, little-endian) | count | alarm |
//   count x [angle+0x80, distance m, direction, speed km/h, SNR] | F8 F7 F6 F5
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct RadarTarget {
  int angleDeg;
  int distanceM;
  uint8_t direction;  // raw byte, see Config::approachingByte
  int speedKmh;
  int snr;
};

class LD2451Parser {
 public:
  static const int MAX_TARGETS = 20;

  RadarTarget targets[MAX_TARGETS];
  int count = 0;

  // Feed one byte. Returns true when a complete, valid frame has been read.
  bool feed(uint8_t byte) {
    if (len_ >= sizeof(buf_)) drop(1);
    buf_[len_++] = byte;

    while (len_ > 0) {
      static const uint8_t HEAD[4] = {0xF4, 0xF3, 0xF2, 0xF1};
      static const uint8_t TAIL[4] = {0xF8, 0xF7, 0xF6, 0xF5};

      size_t n = len_ < 4 ? len_ : 4;
      if (memcmp(buf_, HEAD, n) != 0) { drop(1); continue; }
      if (len_ < 6) return false;

      size_t body = buf_[4] | (static_cast<size_t>(buf_[5]) << 8);
      if (body > 2 + 5 * MAX_TARGETS) { drop(1); continue; }

      size_t total = 6 + body + 4;
      if (len_ < total) return false;
      if (memcmp(buf_ + 6 + body, TAIL, 4) != 0) { drop(1); continue; }

      bool ok = decode(buf_ + 6, body);
      drop(total);
      if (ok) return true;
    }
    return false;
  }

 private:
  uint8_t buf_[6 + 2 + 5 * MAX_TARGETS + 4];
  size_t len_ = 0;

  void drop(size_t n) {
    memmove(buf_, buf_ + n, len_ - n);
    len_ -= n;
  }

  bool decode(const uint8_t* body, size_t size) {
    if (size == 0) { count = 0; return true; }  // "no target" frame
    if (size < 2) return false;
    int n = body[0];
    if (n > MAX_TARGETS || size != 2 + 5 * static_cast<size_t>(n)) return false;
    for (int i = 0; i < n; i++) {
      const uint8_t* p = body + 2 + 5 * i;
      targets[i] = {static_cast<int>(p[0]) - 0x80, p[1], p[2], p[3], p[4]};
    }
    count = n;
    return true;
  }
};
