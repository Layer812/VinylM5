// SPDX-License-Identifier: GPL-3.0-or-later
#define VINYLM5_FM_ENABLE 1
#include "vgm_player.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
namespace vgmpsg {
static FmChip lastChip=FmChip::None;
static uint32_t lastClock=0;
static unsigned fmWrites=0,fmSamples=0,pcmSamples=0;
void PcmBridge::reset(uint32_t,uint8_t,uint32_t,uint32_t,uint32_t,uint32_t,uint8_t,uint32_t,uint8_t,uint32_t,uint8_t){}
bool PcmBridge::registerData(uint8_t,const uint8_t*,uint32_t){return true;}
bool PcmBridge::writeMsm(uint8_t,uint8_t){return true;}
bool PcmBridge::writeOki(uint8_t,uint8_t){return true;}
bool PcmBridge::writeSega(uint16_t,uint8_t){return true;}
bool PcmBridge::writeNamco(uint16_t,uint16_t){return true;}
bool PcmBridge::startMsmStream(uint32_t,uint32_t){return true;}
bool PcmBridge::setMsmStreamHz(uint32_t){return true;}
int16_t PcmBridge::sample(){++pcmSamples;return 0;}
void FmBridge::reset(FmChip c,uint32_t clk){chip_=c;lastChip=c;lastClock=clk;}
void FmBridge::write(uint8_t,uint8_t,uint8_t){++fmWrites;}
int16_t FmBridge::sample(){++fmSamples;return 1500;}
void AyBridge::reset(uint32_t){}
void AyBridge::write(uint8_t,uint8_t){}
int16_t AyBridge::sample(){return 0;}
}
struct Reader {
 std::vector<uint8_t> v;size_t p=0;
 uint32_t getSize()const{return uint32_t(v.size());}
 uint32_t read(void* dest,uint32_t n){n=uint32_t(std::min<size_t>(n,v.size()-p));if(n)memcpy(dest,v.data()+p,n);p+=n;return n;}
 bool seek(int32_t off,int){if(off<0||size_t(off)>v.size())return false;p=size_t(off);return true;}
};
static void put32(std::vector<uint8_t>&v,size_t i,uint32_t n){for(int k=0;k<4;k++)v.at(i+k)=uint8_t(n>>(k*8));}
static Reader make(uint32_t ymOff,uint32_t clock,std::vector<uint8_t> op){
 Reader r;r.v.resize(0x100);memcpy(r.v.data(),"Vgm ",4);put32(r.v,8,0x151);put32(r.v,0x34,0xcc);
 put32(r.v,ymOff,clock);r.v.insert(r.v.end(),op.begin(),op.end());put32(r.v,4,uint32_t(r.v.size()-4));return r;
}
static void run_file(const char* path,vgmpsg::FmChip target,uint32_t declared){
 std::ifstream in(path,std::ios::binary);assert(in.good());Reader r;
 r.v.assign(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
 vgmpsg::Player p;assert(p.open(r));assert(vgmpsg::lastChip==target);
 if(declared)assert(p.declaredFrames()==declared);
 uint32_t frames=0;int16_t sample=0;for(;;){auto step=p.next(r,sample);if(step==vgmpsg::Step::Done)break;assert(step==vgmpsg::Step::Sample);++frames;assert(frames<=3u*44100u*60u);}
 if(declared)assert(frames==declared);
 std::printf("PASS: user VGM frames=%u chip=%s writes=%u (host decode, FM synthesis stub)\n",frames,p.chipName(),vgmpsg::fmWrites);
}
int main(int argc,char**argv){
 using namespace vgmpsg;
 {auto r=make(0x54,3000000,{0x5b,0xb0,0x15,0x5b,0xa0,0xeb,0x61,0x03,0,0x66});Player p;
  assert(p.open(r));assert(lastChip==FmChip::YM3526&&lastClock==3000000);assert(strcmp(p.chipName(),"YM3526 (OPL)")==0);
  int16_t y;for(int i=0;i<3;i++)assert(p.next(r,y)==Step::Sample&&y==1500);
  assert(p.next(r,y)==Step::Done);
 }
 {auto r=make(0x50,3579545,{0x5a,0x20,0x01,0x62,0x66});Player p;assert(p.open(r));assert(lastChip==FmChip::YM3812);int16_t s;assert(p.next(r,s)==Step::Sample);}
 {auto r=make(0x54,3000000,{0x5a,0x20,0x01,0x62,0x66});Player p;assert(p.open(r));int16_t s;assert(p.next(r,s)==Step::Unsupported);}
 {auto r=make(0x2c,7670453,{0x50,0x90,0x52,0x28,0xf0,0x61,0x04,0x00,0x66});
  put32(r.v,0x0c,3579545); Player p;assert(p.open(r));assert(lastChip==FmChip::YM2612);
  Sn76489 independent;independent.reset(3579545,44100);independent.write(0x90);
  int16_t y;for(int i=0;i<4;++i){assert(p.next(r,y)==Step::Sample);const int32_t expected=((int32_t(independent.sample())/8)+1500)/2;assert(int32_t(y)==expected);}
  assert(p.next(r,y)==Step::Done);
 }
 {auto r=make(0x0c,3579545,{0x50,0x90,0x61,0x02,0,0x66});Player p;assert(p.open(r));Sn76489 independent;independent.reset(3579545,44100);independent.write(0x90);int16_t y;for(int i=0;i<2;++i){assert(p.next(r,y)==Step::Sample);assert(y==independent.sample());}}
 {auto r=make(0x2c,7670453,{0x52,0x28,0xf0,0x61,0x02,0,0x66});Player p;assert(p.open(r));int16_t y;for(int i=0;i<2;++i)assert(p.next(r,y)==Step::Sample&&y==1500);}
 if(argc==3){run_file(argv[1],FmChip::YM3526,2351204);run_file(argv[2],FmChip::YM2612,578624);}
 puts("PASS R23: YM3526 OP-L decoding, matched command, YM3812 unchanged, FM+SN /8 mix, pure PSG/FM unchanged");
}
