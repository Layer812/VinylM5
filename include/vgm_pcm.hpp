// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include "vgm_oki6295.hpp"
namespace vgmpsg {
class PcmBridge {
 public:
  void reset(uint32_t msmClock,uint8_t msmDivider,uint32_t okiClock,
             uint32_t segaClock,uint32_t segaInterface,
             uint32_t c140Clock,uint8_t c140Type,uint32_t c352Clock,uint8_t c352Divider,
             uint32_t opnClock,uint8_t opnChip);
  bool registerData(uint8_t type,const uint8_t* data,uint32_t size);
  bool writeMsm(uint8_t reg,uint8_t data);
  bool writeOki(uint8_t reg,uint8_t data);
  bool writeSega(uint16_t reg,uint8_t data);
  bool writeNamco(uint16_t reg,uint16_t data);
  bool startMsmStream(uint32_t offset,uint32_t length);
  bool setMsmStreamHz(uint32_t hz);
  int16_t sample();
 private:
  Oki6295 oki_;
  uint32_t msmClock_=0,okiClock_=0,segaClock_=0,c140Clock_=0,c352Clock_=0;
  uint8_t opnChip_=0;
  bool streamData_=false, msmDirect_=false;
};
}
