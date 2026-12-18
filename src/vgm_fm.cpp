// SPDX-License-Identifier: GPL-3.0-or-later
#include "vgm_fm.hpp"
#include <vgmM5lib.h>
#include <cstdint>
namespace vgmpsg {
void FmBridge::reset(FmChip chip, uint32_t clock) {
  chip_=chip;
  if(chip==FmChip::None)return;
  uint8_t type=CHIP_YM2151;
  switch(chip){
    case FmChip::YM2612:type=CHIP_YM2612;break;
    case FmChip::YM2413:type=CHIP_YM2413;break;
    case FmChip::YM3812:type=CHIP_YM3812;break;
    case FmChip::YM3526:type=CHIP_YM3812;break; // YM3526 OPL: OPL2 compatible, no waveform select
    case FmChip::YM2203:type=CHIP_YM2203;break;
    case FmChip::YM2608:type=CHIP_YM2608;break;
    case FmChip::YM2610:type=CHIP_YM2610;break;
    default: break;
  }
  fm_engine_init(&g_fm_engine,44100,clock,type);

}
void FmBridge::write(uint8_t port,uint8_t reg,uint8_t data) {
  if(chip_==FmChip::YM2612){
    if(port==0 && (reg==0x2a || reg==0x2b)) {
      pcm_engine_write_ym2612(&g_pcm_engine,reg,data);return;
    }
    fm_engine_write_ym2612(&g_fm_engine,port,reg,data);return;
  }
  if(chip_==FmChip::YM2608 || chip_==FmChip::YM2610){
    // vgmM5lib's shared register_write() treats both OPN chips identically,
    // although their ADPCM-A/B ports differ. Use the already established
    // opnx_wrapper routing instead; preserve the FM/SSG write path.
    if(port==0 && reg<0x10){ssg_engine_write(&g_ssg_engine,reg,data);return;}
    if(chip_==FmChip::YM2608){
      if(port==0 && reg>=0x10 && reg<=0x1d){
        pcm_engine_write_opn_rhythm(&g_pcm_engine,reg,data);return;
      }
      if(port==1 && reg<=0x0b){
        pcm_engine_write_opn_adpcmb(&g_pcm_engine,reg,data);return;
      }
    } else {
      if(port==0 && reg>=0x10 && reg<=0x1b){
        pcm_engine_write_opn_adpcmb(&g_pcm_engine,reg-0x10,data);return;
      }
      if(port==1 && reg<=0x2f){
        pcm_engine_write_opn_adpcma(&g_pcm_engine,reg,data);return;
      }
    }
    fm_engine_write_ym2612(&g_fm_engine,port,reg,data);return;
  }
  if(chip_==FmChip::YM3526 && port==0) {
    // OPL (YM3526) has no OPL2 waveform-select registers/capability.
    // Preserve normal YM3812 behavior for all other chips.
    if(reg==0x01) data &= ~uint8_t(0x20);
    if(reg>=0xe0) return;
  }
  if(port==0)fm_engine_register_write(&g_fm_engine,reg,data);
}
int16_t FmBridge::sample() {
  if(chip_==FmChip::None)return 0;
  int32_t l=0,r=0;
  fm_engine_tick(&g_fm_engine,&l,&r);
  int64_t mono=(int64_t(l)+r)/16; // vgmM5 R67: per-chip /8, stereo fold
  if(chip_==FmChip::YM2612 && g_pcm_engine.ym2612_dac.dac_enable) {
    // Equivalent YM2612 DAC contribution from pcm_engine_tick(), without
    // running the other unused PCM emulators for every 44.1kHz sample.
    mono+=(int32_t(g_pcm_engine.ym2612_dac.dac_data)-128)*16;
  }
  if(mono>32767)return 32767;
  if(mono<-32768)return -32768;
  return int16_t(mono);
}
void AyBridge::reset(uint32_t clock){ssg_engine_init(&g_ssg_engine,44100,clock);}
void AyBridge::write(uint8_t reg,uint8_t data){ssg_engine_write(&g_ssg_engine,reg,data);}
int16_t AyBridge::sample(){int32_t l=0,r=0;ssg_engine_update(&g_ssg_engine,&l,&r);const int64_t mono=(int64_t(l)+r)/16;return mono>32767?32767:(mono<-32768?-32768:int16_t(mono));}
}
