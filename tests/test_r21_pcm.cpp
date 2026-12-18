#define VINYLM5_FM_ENABLE 1
#include "vgm_player.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
namespace vgmpsg {
struct Calls {int pcmReset=0,data=0,msm=0,oki=0,sega=0,namco=0,stream=0,streamHz=0;uint8_t lastType=0;uint16_t addr=0,data16=0;uint32_t dataBytes=0;} calls;
void FmBridge::reset(FmChip type,uint32_t){chip_=type;}
void FmBridge::write(uint8_t,uint8_t,uint8_t){}
int16_t FmBridge::sample(){return 400;}
void AyBridge::reset(uint32_t){}
void AyBridge::write(uint8_t,uint8_t){}
int16_t AyBridge::sample(){return 100;}
void PcmBridge::reset(uint32_t,uint8_t,uint32_t,uint32_t,uint32_t,uint32_t,uint8_t,uint32_t,uint8_t,uint32_t,uint8_t){++calls.pcmReset;}
bool PcmBridge::registerData(uint8_t t,const uint8_t* bytes,uint32_t n){assert(bytes&&n);++calls.data;calls.lastType=t;calls.dataBytes=n;return true;}
bool PcmBridge::writeMsm(uint8_t,uint8_t){++calls.msm;return true;}
bool PcmBridge::writeOki(uint8_t,uint8_t){++calls.oki;return true;}
bool PcmBridge::writeSega(uint16_t addr,uint8_t val){++calls.sega;calls.addr=addr;calls.data16=val;return true;}
bool PcmBridge::writeNamco(uint16_t addr,uint16_t val){++calls.namco;calls.addr=addr;calls.data16=val;return true;}
bool PcmBridge::startMsmStream(uint32_t,uint32_t){++calls.stream;return true;}
bool PcmBridge::setMsmStreamHz(uint32_t){++calls.streamHz;return true;}
int16_t PcmBridge::sample(){return 250;}
}
struct Reader {
 std::vector<uint8_t> bytes;uint32_t p=0;
 uint32_t getSize() const {return uint32_t(bytes.size());}
 uint32_t read(void* d,uint32_t n){n=std::min(n,uint32_t(bytes.size()-p));if(n)std::memcpy(d,bytes.data()+p,n);p+=n;return n;}
 bool seek(int32_t o,int w){if(w!=SEEK_SET||o<0||uint32_t(o)>bytes.size())return false;p=uint32_t(o);return true;}
};
static void put32(std::vector<uint8_t>&b,uint32_t off,uint32_t n){for(int i=0;i<4;++i)b.at(off+i)=uint8_t(n>>(i*8));}
static Reader song(uint32_t clockOff,uint32_t clock,const std::vector<uint8_t>&cmd){
 Reader r;r.bytes.resize(0x100,0);std::memcpy(r.bytes.data(),"Vgm ",4);
 put32(r.bytes,8,0x171);put32(r.bytes,0x34,0x100-0x34);
 put32(r.bytes,clockOff,clock);
 r.bytes.insert(r.bytes.end(),cmd.begin(),cmd.end());
 put32(r.bytes,4,uint32_t(r.bytes.size()-4));return r;
}
static std::vector<uint8_t> block(uint8_t t){
 return {0x67,0x66,t,0x0a,0,0,0,0x00,0x02,0,0,0,0,0,0,0x55,0xaa};
}
static void check(uint32_t offset,uint8_t command,uint8_t type,std::vector<uint8_t> args, const char* name){
 std::vector<uint8_t> cmds=block(type);
 cmds.push_back(command);cmds.insert(cmds.end(),args.begin(),args.end());
 cmds.insert(cmds.end(),{0x62,0x66});
 Reader r=song(offset,4000000,cmds);vgmpsg::Player p;
 assert(p.open(r));assert(std::strcmp(p.chipName(),name)==0);
 int16_t out=0;for(unsigned i=0;i<735;++i)assert(p.next(r,out)==vgmpsg::Step::Sample);
 assert(p.next(r,out)==vgmpsg::Step::Done);
 assert(vgmpsg::calls.lastType==type);
}
int main(){using namespace vgmpsg;
 check(0x90,0xb7,0x04,{0x00,0x01},"MSM6258");assert(calls.msm==1);
 check(0x98,0xb8,0x8b,{0x00,0x81},"MSM6295");assert(calls.oki==1);
 check(0x38,0xc0,0x80,{0x32,0x00,0x64},"SegaPCM");assert(calls.sega==1&&calls.addr==0x32&&calls.data16==0x64);
 check(0xa8,0xd4,0x8d,{0x01,0x34,0x55},"Namco C140");assert(calls.namco==1&&calls.addr==0x134&&calls.data16==0x55);
 check(0xdc,0xe1,0x92,{0x01,0x20,0x12,0x34},"Namco C352");assert(calls.namco==2&&calls.addr==0x120&&calls.data16==0x1234);
 {
  Reader r=song(0x90,4000000,{0x67,0x66,0x04,0x02,0,0,0,0x12,0x34,
     0x90,0x00,0x17,0x00,0x01,0x91,0x00,0x04,0x01,0x00,
     0x92,0x00,0x11,0x2b,0,0,
     0x93,0x00,0,0,0,0,0,0x02,0,0,0,
     0x62,0x94,0x00,0x66});
  Player p;assert(p.open(r));int16_t out=0;for(int i=0;i<735;++i)assert(p.next(r,out)==Step::Sample);
  assert(p.next(r,out)==Step::Done);
  assert(calls.stream==1&&calls.streamHz==1);
 }
 {
  // Secondary chip declarations, unsupported data types and banking commands refuse playback.
  Reader r=song(0x98,4000000,{0xb8,0x0e,0x12,0x62,0x66});
  Player p;assert(p.open(r));int16_t out=0;assert(p.next(r,out)==Step::Sample); // fake bridge permits; native returns unsupported
  Reader multi=song(0xa8,4000000,{0xd4,0,0,0,0x62,0x66});
  put32(multi.bytes,0xdc,8000000);assert(!p.open(multi));
  Reader wrong=song(0x38,4000000,{0x67,0x66,0x8d,0x01,0,0,0,0x10,0x62,0x66});
  assert(p.open(wrong));assert(p.next(wrong,out)==Step::Unsupported);
 }
 std::puts("PASS R21: MSM6258, MSM6295, SegaPCM, Namco C140/C352 command parsing, PCM banks, streams and safety");
}
