// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstddef>

namespace vgmpsg {
// Four-voice MSM6295 ADPCM playback. ROM storage is owned by VgmPcmBank.
class Oki6295 {
 public:
  void reset(uint32_t clock);
  bool addRom(const uint8_t* block, uint32_t size);
  bool write(uint8_t reg, uint8_t data);
  int32_t sample();
 private:
  struct Rom {const uint8_t* data=nullptr;uint32_t addr=0,size=0;};
  struct Voice {uint32_t nibble=0, end=0, phase=0, step=0;int32_t signal=0;uint8_t volume=0;bool playing=false;};
  Rom rom_[64]{}; Voice voice_[4]{};
  uint8_t romCount_=0, pending_=0;
  bool hasPending_=false;
  uint32_t stepSize_=0;
  bool readByte(uint32_t addr,uint8_t& v)const;
};
}
