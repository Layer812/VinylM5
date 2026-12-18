#define VINYLM5_FM_ENABLE 1
#include "vgm_player.hpp"
#include <cassert>
#include <cstdint>
#include <vector>
#include <cstring>
#include <algorithm>
#include <cstdio>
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
static int fmResets=0,fmWrites=0,ayResets=0,ayWrites=0,fmTicks=0,ayTicks=0;
void FmBridge::reset(FmChip c,uint32_t clk){chip_=c;lastFm=c; if(c!=FmChip::None){assert(clk>1000000);++fmResets;}}
void FmBridge::write(uint8_t,uint8_t,uint8_t){assert(chip_!=FmChip::None);++fmWrites;}
int16_t FmBridge::sample(){if(chip_!=FmChip::None)++fmTicks;return 500;}
void AyBridge::reset(uint32_t clk){assert(clk>500000);++ayResets;}
void AyBridge::write(uint8_t,uint8_t){++ayWrites;}
int16_t AyBridge::sample(){++ayTicks;return 300;}
}
struct Reader{
 std::vector<uint8_t> bytes;size_t off=0;
 uint32_t getSize() const{return uint32_t(bytes.size());}
 uint32_t read(void* dst,uint32_t n){n=uint32_t(std::min<size_t>(n,bytes.size()-off));std::memcpy(dst,bytes.data()+off,n);off+=n;return n;}
 bool seek(int32_t at,int){if(at<0||size_t(at)>bytes.size())return false;off=at;return true;}
};
static void put32(std::vector<uint8_t>&b,size_t i,uint32_t v){for(int j=0;j<4;++j)b.at(i+j)=uint8_t(v>>(8*j));}
static Reader make(size_t headerEnd,uint32_t clockField,uint8_t opcode){
 Reader r;r.bytes.resize(headerEnd,0);std::memcpy(r.bytes.data(),"Vgm ",4);
 put32(r.bytes,8,0x170);put32(r.bytes,0x34,uint32_t(headerEnd-0x34));put32(r.bytes,clockField,3579545);
 r.bytes.insert(r.bytes.end(),{opcode,0x20,0x81,0x62,0x63,0x70,0x66});
 put32(r.bytes,4,uint32_t(r.bytes.size()-4));return r;
}
static void check(size_t off,uint8_t op,vgmpsg::FmChip chip){
 Reader f=make(0x100,uint32_t(off),op);
 vgmpsg::Player p;assert(p.open(f));assert(vgmpsg::lastFm==chip);int16_t sample=0;
 for(int n=0;n<735+882+1;++n)assert(p.next(f,sample)==vgmpsg::Step::Sample);
 assert(p.next(f,sample)==vgmpsg::Step::Done);assert(p.generatedFrames()==1618);
}
int main(){
 check(0x10,0x51,vgmpsg::FmChip::YM2413);
 check(0x2c,0x53,vgmpsg::FmChip::YM2612);
 check(0x30,0x54,vgmpsg::FmChip::YM2151);
 check(0x44,0x55,vgmpsg::FmChip::YM2203);
 check(0x50,0x5a,vgmpsg::FmChip::YM3812);
 Reader ay=make(0x100,0x74,0xa0);vgmpsg::Player p;int16_t val=0;assert(p.open(ay));assert(p.next(ay,val)==vgmpsg::Step::Sample);
 assert(vgmpsg::fmWrites>=5&&vgmpsg::ayResets>=2&&vgmpsg::ayWrites>=1);
 // VGM streams for other chips are refused, never mislabeled as full playback.
 Reader wrong=make(0x100,0x30,0x52);assert(p.open(wrong));assert(p.next(wrong,val)==vgmpsg::Step::Unsupported);
 Reader dac=make(0x100,0x2c,0x53);dac.bytes[0x100]=0x80;assert(p.open(dac));assert(p.next(dac,val)==vgmpsg::Step::Unsupported);
 Reader tooMany=make(0x100,0x30,0x54);put32(tooMany.bytes,0x2c,7670454);assert(!p.open(tooMany));
 Reader sn=make(0x40,0x0c,0x50);sn.bytes[0x40]=0x50;sn.bytes[0x41]=0x90; // compatible short header
 assert(p.open(sn));
 std::puts("PASS R19: 5 FM chips + AY, waits, unsupported DAC, multi-chip rejection, old VGM header");
}
