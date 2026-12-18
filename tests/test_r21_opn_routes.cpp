#include <cassert>
#include <cstdint>
#include <cstdio>
#include "vgmM5lib.h"
#include "vgm_fm.hpp"
FMSoundEngine g_fm_engine;
PCMSoundEngine g_pcm_engine;
SSGSoundEngine g_ssg_engine;
enum class Called {None, FM, SSG, Rhythm, ADPCMA, ADPCMB, YM2612DAC};
static Called called=Called::None;
static uint16_t regSeen=0;
void fm_engine_init(FMSoundEngine* e,uint32_t,uint32_t,uint8_t type){e->chip_type=type;}
void fm_engine_write_ym2612(FMSoundEngine*,uint8_t port,uint8_t reg,uint8_t){called=Called::FM;regSeen=uint16_t(port)<<8|reg;}
void fm_engine_register_write(FMSoundEngine*,uint16_t reg,uint8_t){called=Called::FM;regSeen=reg;}
void fm_engine_tick(FMSoundEngine*,int32_t*l,int32_t*r){*l=0;*r=0;}
void pcm_engine_write_ym2612(PCMSoundEngine*,uint16_t reg,uint8_t){called=Called::YM2612DAC;regSeen=reg;}
void pcm_engine_write_opn_rhythm(PCMSoundEngine*,uint8_t reg,uint8_t){called=Called::Rhythm;regSeen=reg;}
void pcm_engine_write_opn_adpcma(PCMSoundEngine*,uint8_t reg,uint8_t){called=Called::ADPCMA;regSeen=reg;}
void pcm_engine_write_opn_adpcmb(PCMSoundEngine*,uint8_t reg,uint8_t){called=Called::ADPCMB;regSeen=reg;}
void ssg_engine_init(SSGSoundEngine*,uint32_t,uint32_t){}
void ssg_engine_write(SSGSoundEngine*,uint8_t reg,uint8_t){called=Called::SSG;regSeen=reg;}
void ssg_engine_update(SSGSoundEngine*,int32_t*l,int32_t*r){*l=*r=0;}
static void verify(vgmpsg::FmBridge& f,uint8_t port,uint8_t reg,Called what,uint16_t which){
 called=Called::None;regSeen=0xffff;f.write(port,reg,0x20);
 assert(called==what && regSeen==which);
}
int main(){
 vgmpsg::FmBridge f;
 f.reset(vgmpsg::FmChip::YM2608,8000000);
 verify(f,0,0x08,Called::SSG,8);
 verify(f,0,0x10,Called::Rhythm,0x10);
 verify(f,1,0x09,Called::ADPCMB,9);
 verify(f,1,0x30,Called::FM,0x130);
 f.reset(vgmpsg::FmChip::YM2610,8000000);
 verify(f,0,0x10,Called::ADPCMB,0);
 verify(f,0,0x1b,Called::ADPCMB,11);
 verify(f,1,0x10,Called::ADPCMA,0x10);
 verify(f,1,0x2f,Called::ADPCMA,0x2f);
 verify(f,1,0x40,Called::FM,0x140);
 f.reset(vgmpsg::FmChip::YM2612,8000000);
 verify(f,0,0x2a,Called::YM2612DAC,0x2a);
 std::puts("PASS R21: native YM2608/YM2610 rhythm/ADPCM routing and YM2612 DAC isolation");
}
