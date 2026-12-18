// SPDX-License-Identifier: GPL-3.0-or-later
#include "vgm_oki6295.hpp"
#include <cstring>
namespace vgmpsg {
namespace {
static const uint16_t steps[49]={
 16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,
 107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,
 494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552};
static const int8_t shifts[8]={-1,-1,-1,-1,2,4,6,8};
static const uint8_t volumes[16]={32,22,16,11,8,6,4,3,2,2,1,1,0,0,0,0};
}
void Oki6295::reset(uint32_t clock){
 romCount_=0;hasPending_=false;pending_=0;
 for(auto &v:voice_)v=Voice{};
 // VGM header bit 31 selects pin 7 state (1 = /132, 0 = /165).
 const uint32_t divider=(clock&0x80000000u)?132u:165u;
 const uint32_t hz=(clock&0x3fffffffu)/divider;
 stepSize_=uint32_t((uint64_t(hz)<<16)/44100u);
}
bool Oki6295::addRom(const uint8_t* data,uint32_t n){
 if(n<8||romCount_>=64||!data)return false;
 const uint32_t size=uint32_t(data[0])|(uint32_t(data[1])<<8)|(uint32_t(data[2])<<16)|(uint32_t(data[3])<<24);
 const uint32_t start=uint32_t(data[4])|(uint32_t(data[5])<<8)|(uint32_t(data[6])<<16)|(uint32_t(data[7])<<24);
 if(n-8u>size||start>size||n-8u>size-start)return false;
 rom_[romCount_].data=data+8;rom_[romCount_].addr=start;rom_[romCount_].size=n-8u;
 ++romCount_;return true;
}
bool Oki6295::readByte(uint32_t a,uint8_t& v)const{
 for(unsigned i=0;i<romCount_;++i){const Rom& b=rom_[i];if(a>=b.addr && a-b.addr<b.size){v=b.data[a-b.addr];return true;}}
 return false;
}
bool Oki6295::write(uint8_t reg,uint8_t data){
 if(reg!=0)return false; // Banking registers require separate address-mapper support.
 if(hasPending_){
  hasPending_=false;
  const uint32_t table=uint32_t(pending_)*8u;
  uint8_t b[6]{};
  for(unsigned i=0;i<6;++i)if(!readByte(table+i,b[i]))return false;
  const uint32_t start=(uint32_t(b[0]&0x7f)<<16)|(uint32_t(b[1])<<8)|b[2];
  const uint32_t end=(uint32_t(b[3]&0x7f)<<16)|(uint32_t(b[4])<<8)|b[5];
  if(start>end||end>=0x4000000u)return false;
  for(unsigned i=0;i<4;++i)if(data&(0x10u<<i)){
    uint8_t probe=0;if(!readByte(start,probe)||!readByte(end,probe))return false;
    Voice& v=voice_[i];v.nibble=start*2u;v.end=(end+1u)*2u;
    v.phase=0;v.step=0;v.signal=0;v.volume=volumes[data&0x0f];v.playing=true;
  }
  return true;
 }
 if(data&0x80u){pending_=data&0x7fu;hasPending_=true;return true;}
 // Stop bits are 3..6, one bit per channel.
 for(unsigned i=0;i<4;++i)if(data&(0x08u<<i))voice_[i].playing=false;
 return true;
}
int32_t Oki6295::sample(){
 int32_t sum=0;
 for(unsigned i=0;i<4;++i){Voice& v=voice_[i];if(!v.playing)continue;
  v.phase+=stepSize_;
  while(v.phase>=65536u){
   v.phase-=65536u;
   if(v.nibble>=v.end){v.playing=false;break;}
   uint8_t b=0;if(!readByte(v.nibble>>1,b)){v.playing=false;break;}
   const uint8_t nib=(v.nibble&1u)?(b&15u):(b>>4);
   ++v.nibble;
   int32_t delta=steps[v.step]>>3;
   if(nib&1)delta+=steps[v.step]>>2;
   if(nib&2)delta+=steps[v.step]>>1;
   if(nib&4)delta+=steps[v.step];
   v.signal+=(nib&8)?-delta:delta;
   if(v.signal>2047)v.signal=2047;
   if(v.signal<-2048)v.signal=-2048;
   int idx=int(v.step)+shifts[nib&7];
   if(idx<0)idx=0;
   if(idx>48)idx=48;
   v.step=uint32_t(idx);
  }
  if(v.playing)sum+=(v.signal*v.volume)/2; // 4 voices, headroom retained.
 }
 return sum;
}
}
