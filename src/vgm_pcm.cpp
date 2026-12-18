// SPDX-License-Identifier: GPL-3.0-or-later
#include "vgm_pcm.hpp"
#include <vgmM5lib.h>
namespace vgmpsg {
void PcmBridge::reset(uint32_t msmClock,uint8_t msmDivider,uint32_t oClock,
                       uint32_t segaClock,uint32_t segaInterface,
                       uint32_t c140Clock,uint8_t c140Type,uint32_t c352Clock,uint8_t c352Divider,
                       uint32_t opnClock,uint8_t opnChip){
 msmClock_=msmClock;okiClock_=oClock;segaClock_=segaClock;c140Clock_=c140Clock;c352Clock_=c352Clock;opnChip_=opnChip;
 streamData_=false;msmDirect_=false;
 pcm_engine_init(&g_pcm_engine,44100);
 if(msmClock)pcm_engine_set_msm6258_clock(&g_pcm_engine,msmClock&0x3fffffffu,msmDivider);
 if(oClock)oki_.reset(oClock);
 if(segaClock)pcm_engine_segapcm_init(&g_pcm_engine,segaClock&0x3fffffffu,segaInterface);
 if(c140Clock)pcm_engine_namco_init(&g_pcm_engine,c140Clock&0x3fffffffu,0xC1,c140Type);
 if(c352Clock)pcm_engine_namco_init(&g_pcm_engine,c352Clock&0x3fffffffu,0xC2,c352Divider);
 if(opnChip==CHIP_YM2608||opnChip==CHIP_YM2610)
   pcm_engine_opn_init(&g_pcm_engine,opnClock,opnChip);
}
bool PcmBridge::registerData(uint8_t type,const uint8_t* data,uint32_t size){
 if(type==0x8b)return okiClock_ && oki_.addRom(data,size);
 if(type==0x04&&!msmClock_)return false;
 if(type==0x80&&!segaClock_)return false;
 if(type==0x8d&&!c140Clock_)return false;
 if(type==0x92&&!c352Clock_)return false;
 if(type==0x81&&opnChip_!=CHIP_YM2608)return false;
 if((type==0x82||type==0x83)&&opnChip_!=CHIP_YM2610&&opnChip_!=CHIP_YM2608)return false;
 if(type!=0x04&&type!=0x80&&type!=0x81&&type!=0x82&&type!=0x83&&type!=0x8d&&type!=0x92)return false;
 if((type==0x80||type==0x81||type==0x82||type==0x83||type==0x8d||type==0x92) && size<8)return false;
 pcm_engine_add_data_block(&g_pcm_engine,type,data,size);
 if(type==0x04)streamData_=true;
 return true;
}
bool PcmBridge::writeMsm(uint8_t reg,uint8_t data){
 if(!msmClock_||reg>1)return false;
 pcm_engine_write_msm6258(&g_pcm_engine,reg,data);
 if(reg==1){
   // Direct 0xB7 ADPCM writes do not use VGM stream data blocks.
   msmDirect_=true;
   g_pcm_engine.msm6258.data_end=g_pcm_engine.msm6258.data_pos=0;
 } else if(data&0x02)msmDirect_=false;
 return true;
}
bool PcmBridge::writeOki(uint8_t reg,uint8_t data){return okiClock_&&oki_.write(reg,data);}
bool PcmBridge::writeSega(uint16_t reg,uint8_t data){if(!segaClock_||reg>0xff)return false;pcm_engine_segapcm_write(&g_pcm_engine,uint8_t(reg),data);return true;}
bool PcmBridge::writeNamco(uint16_t reg,uint16_t data){if(!c140Clock_&&!c352Clock_)return false;pcm_engine_namco_write(&g_pcm_engine,reg,data);return true;}
bool PcmBridge::startMsmStream(uint32_t offset,uint32_t length){
 if(!msmClock_||!streamData_||length==0||offset>0x1fffffffu||length>0x1fffffffu-offset)return false;
 pcm_engine_msm6258_start_stream(&g_pcm_engine,offset,length);msmDirect_=false;return true;
}
bool PcmBridge::setMsmStreamHz(uint32_t hz){
 if(!msmClock_||hz<1000||hz>96000)return false;
 g_pcm_engine.msm6258.step_size=uint32_t((uint64_t(hz)<<16)/44100u);
 return true;
}
int16_t PcmBridge::sample(){
 int32_t l=0,r=0;pcm_engine_tick(&g_pcm_engine,&l,&r);
 // YM2612 DAC is already included by FmBridge. Avoid doubling it in FM+PCM mixes.
 if(g_fm_engine.chip_type==CHIP_YM2612 && g_pcm_engine.ym2612_dac.dac_enable){
   const int32_t dac=(int32_t(g_pcm_engine.ym2612_dac.dac_data)-128)*128;
   l-=dac;r-=dac;
 }
 int64_t mono=(int64_t(l)+r)/16;
 if(msmDirect_&&g_pcm_engine.msm6258.playing)
   mono+=int32_t(g_pcm_engine.msm6258.adpcm_val)*2; // same scaling as tick() /16
 if(okiClock_)mono+=oki_.sample()/4;
 if(mono>32767)return 32767;
 if(mono<-32768)return -32768;
 return int16_t(mono);
}
}
