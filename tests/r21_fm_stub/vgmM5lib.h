#pragma once
#include <cstdint>
enum : uint8_t {CHIP_YM2151=1,CHIP_YM2612=2,CHIP_YM2413=3,CHIP_YM3812=4,CHIP_YM2203=5,CHIP_YM2608=6,CHIP_YM2610=7};
struct FMSoundEngine {uint8_t chip_type=0;};
struct PCMSoundEngine {struct {bool dac_enable=false;uint8_t dac_data=128;} ym2612_dac;};
struct SSGSoundEngine {};
extern FMSoundEngine g_fm_engine;
extern PCMSoundEngine g_pcm_engine;
extern SSGSoundEngine g_ssg_engine;
void fm_engine_init(FMSoundEngine*,uint32_t,uint32_t,uint8_t);
void fm_engine_write_ym2612(FMSoundEngine*,uint8_t,uint8_t,uint8_t);
void fm_engine_register_write(FMSoundEngine*,uint16_t,uint8_t);
void fm_engine_tick(FMSoundEngine*,int32_t*,int32_t*);
void pcm_engine_write_ym2612(PCMSoundEngine*,uint16_t,uint8_t);
void pcm_engine_write_opn_rhythm(PCMSoundEngine*,uint8_t,uint8_t);
void pcm_engine_write_opn_adpcma(PCMSoundEngine*,uint8_t,uint8_t);
void pcm_engine_write_opn_adpcmb(PCMSoundEngine*,uint8_t,uint8_t);
void ssg_engine_init(SSGSoundEngine*,uint32_t,uint32_t);
void ssg_engine_write(SSGSoundEngine*,uint8_t,uint8_t);
void ssg_engine_update(SSGSoundEngine*,int32_t*,int32_t*);
