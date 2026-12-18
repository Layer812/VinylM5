#define VINYLM5_FM_ENABLE 1
#include "vgm_player.hpp"
#include <cassert>
#include <cstdint>
#include <vector>
#include <cstring>
#include <cstdio>
#include <algorithm>
namespace vgmpsg {
void PcmBridge::reset(uint32_t,uint8_t,uint32_t,uint32_t,uint32_t,uint32_t,uint8_t,uint32_t,uint8_t,uint32_t,uint8_t){}
bool PcmBridge::registerData(uint8_t,const uint8_t*,uint32_t){return true;}
bool PcmBridge::writeMsm(uint8_t,uint8_t){return true;}
bool PcmBridge::writeOki(uint8_t,uint8_t){return true;}
bool PcmBridge::writeSega(uint16_t,uint8_t){return true;}
bool PcmBridge::writeNamco(uint16_t,uint16_t){return true;}
bool PcmBridge::startMsmStream(uint32_t,uint32_t){return true;}
bool PcmBridge::setMsmStreamHz(uint32_t){return true;}
int16_t PcmBridge::sample(){return 0;}

static FmChip lastFm=FmChip::None;
static uint32_t lastClock=0;
static int fmWrite=0,ayWrite=0,ayReset=0,pcmWrite=0;
static std::vector<uint8_t> dacBytes;
void FmBridge::reset(FmChip c,uint32_t clock){chip_=c;lastFm=c;lastClock=clock;}
void FmBridge::write(uint8_t,uint8_t reg,uint8_t value){++fmWrite;if(reg==0x2a){++pcmWrite;dacBytes.push_back(value);}}
int16_t FmBridge::sample(){return 1500;}
void AyBridge::reset(uint32_t clock){assert(clock>0);++ayReset;}
void AyBridge::write(uint8_t,uint8_t){++ayWrite;}
int16_t AyBridge::sample(){return 1000;}
}
struct Reader{
 std::vector<uint8_t> bytes;size_t pos=0;
 uint32_t getSize() const {return uint32_t(bytes.size());}
 uint32_t read(void*p,uint32_t n){n=std::min<uint32_t>(n,uint32_t(bytes.size()-pos));if(n)std::memcpy(p,bytes.data()+pos,n);pos+=n;return n;}
 bool seek(int32_t off,int){if(off<0||size_t(off)>bytes.size())return false;pos=size_t(off);return true;}
};
static void put32(std::vector<uint8_t>& b,size_t off,uint32_t v){for(unsigned i=0;i<4;++i)b.at(off+i)=uint8_t(v>>(8*i));}
static Reader song(size_t header, size_t chipOff,uint32_t clock,std::vector<uint8_t> payload){
 Reader s; s.bytes.resize(header,0);std::memcpy(s.bytes.data(),"Vgm ",4);
 put32(s.bytes,8,0x171);put32(s.bytes,0x34,uint32_t(header-0x34));
 put32(s.bytes,chipOff,clock);
 s.bytes.insert(s.bytes.end(),payload.begin(),payload.end());
 put32(s.bytes,4,uint32_t(s.bytes.size()-4));return s;
}
static void runN(vgmpsg::Player& p,Reader& f,unsigned n){int16_t o=0;for(unsigned i=0;i<n;++i)assert(p.next(f,o)==vgmpsg::Step::Sample);}
int main(){
 using namespace vgmpsg;
 {
  Reader f=song(0x100,0x48,7987200,{0x56,0x22,0x08,0x56,0x00,0x90,0x57,0x40,0x80,0x62,0x66});
  Player p;assert(p.open(f));assert(lastFm==FmChip::YM2608&&lastClock==7987200);
  assert(std::strcmp(p.chipName(),"YM2608 FM+SSG")==0);
  runN(p,f,735);int16_t v=0;assert(p.next(f,v)==Step::Done);assert(ayReset>0);
 }
 {
  Reader f=song(0x100,0x4c,8000000,{0x58,0x22,0x08,0x59,0x40,0x80,0x63,0x66});
  Player p;assert(p.open(f));assert(lastFm==FmChip::YM2610);
  runN(p,f,882);int16_t v=0;assert(p.next(f,v)==Step::Done);
 }
 {
  Reader adpcm=song(0x100,0x48,7987200,{0x57,0x02,0x10,0x61,0x10,0x00,0x66});
  Player p;int16_t v=0;assert(p.open(adpcm));assert(p.next(adpcm,v)==Step::Sample);
  Reader rhythm=song(0x100,0x4c,8000000,{0x58,0x10,0x01,0x62,0x66});
  assert(p.open(rhythm));assert(p.next(rhythm,v)==Step::Sample);
  Reader multi=song(0x100,0x48,7987200,{0x56,0x22,0x08,0x62,0x66});
  put32(multi.bytes,0x4c,8000000);assert(!p.open(multi));
 }
 {
  // YM2612 VGM data bank: 0x67 block, 0xE0 seek, 0x80..8F writes+sample waits.
  Reader dac=song(0x100,0x2c,7670454,
    {0x52,0x2b,0x80,
     0x67,0x66,0x00,0x03,0,0,0,0x10,0x20,0x30,
     0xe0,0x01,0,0,0,
     0x82,0x81,0x66});
  Player p;dacBytes.clear();assert(p.open(dac));runN(p,dac,3);int16_t v=0;
  assert(p.next(dac,v)==Step::Done);
  assert((dacBytes==std::vector<uint8_t>{0x20,0x30}));
  assert(p.generatedFrames()==3);
  // Reopening a Player releases previous bank, and supports multiple PCM blocks.
  Reader two=song(0x100,0x2c,7670454,
    {0x67,0x66,0x00,0x01,0,0,0,0x11,
     0x67,0x66,0x00,0x01,0,0,0,0x22,
     0x82,0x81,0x66});
  dacBytes.clear();assert(p.open(two));runN(p,two,3);assert(p.next(two,v)==Step::Done);
  assert((dacBytes==std::vector<uint8_t>{0x11,0x22}));
  Reader noBank=song(0x100,0x2c,7670454,{0x82,0x66});
  assert(p.open(noBank));assert(p.next(noBank,v)==Step::Unsupported);
  Reader over=song(0x100,0x2c,7670454,{0xe0,0,0,0,0,0x66});
  assert(p.open(over));assert(p.next(over,v)==Step::Unsupported);
  Reader wrong=song(0x100,0x30,3579545,{0x67,0x66,0x00,0x01,0,0,0,0x10,0x66});
  assert(p.open(wrong));assert(p.next(wrong,v)==Step::Unsupported);
  Reader invalid=song(0x100,0x2c,7670454,{0x67,0x66,0x00,0xff,0xff,0xff,0x7f,0x66});
  assert(p.open(invalid));assert(p.next(invalid,v)==Step::Invalid);
 }
 {
  // VGM 1.70+ 0x64 wait override should preserve exact wall-clock.
  Reader f=song(0x100,0x0c,3579545,{0x50,0x90,0x64,0x62,0x03,0x00,0x62,0x66});
  Player p;int16_t o=0;assert(p.open(f));runN(p,f,3);assert(p.next(f,o)==Step::Done);
 }
 std::puts("PASS R20: YM2608 / YM2610 FM+SSG; PCM fail-closed; YM2612 DAC blocks/seek/waits; VGM wait overrides");
}
