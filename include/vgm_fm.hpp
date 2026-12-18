// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace vgmpsg {
enum class FmChip : uint8_t { None, YM2151, YM2612, YM2413, YM3812, YM3526, YM2203, YM2608, YM2610 };
class FmBridge {
 public:
  void reset(FmChip chip, uint32_t clock);
  void write(uint8_t port, uint8_t reg, uint8_t data);
  int16_t sample();
 private:
  FmChip chip_ = FmChip::None;
};
class AyBridge {
 public:
  void reset(uint32_t clock);
  void write(uint8_t reg, uint8_t data);
  int16_t sample();
};
}
