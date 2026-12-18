// SPDX-License-Identifier: GPL-3.0-or-later
// R21 FIX2 fast ADPCM block addressing; optional real-world VGM for local verification.
#define VINYLM5_FM_ENABLE 1
#include "vgm_player.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
#include <algorithm>
namespace vgmpsg {
static std::vector<uint32_t> blkSizes;
static std::vector<uint32_t> starts;
static std::vector<uint32_t> lengths;
static int fmRegs=0,msmRegs=0,stopCalls=0;
void FmBridge::reset(FmChip c,uint32_t) { chip_=c; }
void FmBridge::write(uint8_t,uint8_t,uint8_t){ ++fmRegs; }
int16_t FmBridge::sample(){return 100;}
void AyBridge::reset(uint32_t){}
void AyBridge::write(uint8_t,uint8_t){}
int16_t AyBridge::sample(){return 0;}
void PcmBridge::reset(uint32_t,uint8_t,uint32_t,uint32_t,uint32_t,uint32_t,uint8_t,uint32_t,uint8_t,uint32_t,uint8_t){}
bool PcmBridge::registerData(uint8_t type,const uint8_t*,uint32_t n){ if(type==4)blkSizes.push_back(n);return true; }
bool PcmBridge::writeMsm(uint8_t r,uint8_t v){ ++msmRegs; if(r==0&&v==2) ++stopCalls; return true; }
bool PcmBridge::writeOki(uint8_t,uint8_t){return false;}
bool PcmBridge::writeSega(uint16_t,uint8_t){return false;}
bool PcmBridge::writeNamco(uint16_t,uint16_t){return false;}
bool PcmBridge::startMsmStream(uint32_t offset,uint32_t len){starts.push_back(offset);lengths.push_back(len);return true;}
bool PcmBridge::setMsmStreamHz(uint32_t hz){return hz>=1000 && hz<=96000;}
int16_t PcmBridge::sample(){return 50;}
}
struct Reader {
  std::vector<uint8_t> bytes;
  uint32_t p=0;
  uint32_t getSize()const{return uint32_t(bytes.size());}
  uint32_t read(void*out,uint32_t n){ n=std::min(n,uint32_t(bytes.size()-p));if(n)std::memcpy(out,bytes.data()+p,n);p+=n;return n; }
  bool seek(int32_t off,int whence){ if(whence!=SEEK_SET || off<0 || uint32_t(off)>bytes.size())return false;p=uint32_t(off);return true; }
};
static void u32(std::vector<uint8_t>&b,size_t o,uint32_t n){ for(int i=0;i<4;++i)b.at(o+i)=uint8_t(n>>(8*i)); }
static Reader make(std::vector<uint8_t> cmds){
  Reader r;r.bytes.assign(0x100,0);std::memcpy(r.bytes.data(),"Vgm ",4);
  u32(r.bytes,8,0x161);u32(r.bytes,0x34,0xcc);u32(r.bytes,0x30,4000000);u32(r.bytes,0x90,8000000);
  r.bytes.insert(r.bytes.end(),cmds.begin(),cmds.end());u32(r.bytes,4,uint32_t(r.bytes.size()-4));return r;
}
static void resetCalls(){ vgmpsg::blkSizes.clear();vgmpsg::starts.clear();vgmpsg::lengths.clear();vgmpsg::fmRegs=0;vgmpsg::msmRegs=0;vgmpsg::stopCalls=0; }
static std::vector<uint8_t> bank(uint8_t a,uint8_t b,uint8_t c){return {0x67,0x66,0x04,0x03,0,0,0,a,b,c};}
static void append(std::vector<uint8_t>&v,const std::vector<uint8_t>&b){v.insert(v.end(),b.begin(),b.end());}
static void synthetic(){
 using namespace vgmpsg;
 resetCalls();
 std::vector<uint8_t> cmd=bank(0x10,0x20,0x30);append(cmd,bank(0x40,0x50,0x60));
 append(cmd,{0x90,0,0x17,0,1,0x91,0,4,1,0,0x92,0,0x85,0x1e,0,0,
             0x95,0,1,0,0,0x62,0x94,0,0x95,0,0,0,0,0x63,0x66});
 Reader r=make(cmd);Player p;assert(p.open(r));int16_t output=0;
 for(int i=0;i<735+882;++i)assert(p.next(r,output)==Step::Sample);
 assert(p.next(r,output)==Step::Done);
 assert((blkSizes==std::vector<uint32_t>{3,3}));
 assert((starts==std::vector<uint32_t>{3,0}));
 assert((lengths==std::vector<uint32_t>{3,3}));
 // The player must reject unknown block IDs and unsupported loop flags.
 for(const auto& tail: {std::vector<uint8_t>{0x95,0,2,0,0,0x62,0x66},
                       std::vector<uint8_t>{0x95,0,0,0,1,0x62,0x66},
                       std::vector<uint8_t>{0x95,1,0,0,0,0x62,0x66}}){
   std::vector<uint8_t> negative=bank(0x10,0x20,0x30);
   append(negative,{0x90,0,0x17,0,1,0x91,0,4,1,0});append(negative,tail);
   Reader bad=make(negative);assert(p.open(bad));assert(p.next(bad,output)==Step::Unsupported);
 }
 std::puts("PASS R21 FAST-PCM FIX2: type-0x04 bank-local IDs, offsets, 0x95 flags / invalid IDs");
}
static void uploadedSong(const char* path){
 using namespace vgmpsg;
 resetCalls();
 std::ifstream f(path,std::ios::binary);
 assert(f.good());
 Reader r;r.bytes.assign(std::istreambuf_iterator<char>(f),{});
 Player p;assert(p.open(r));
 assert(p.declaredFrames()==4038172u);
 assert(std::strcmp(p.chipName(),"YM2151")==0);
 int16_t output=0;
 for(uint32_t i=0;i<p.declaredFrames();++i){
   auto step=p.next(r,output);
   if(step!=Step::Sample){std::fprintf(stderr,"FAIL sample %u: step=%d, byte offset=0x%x\n",i,int(step),r.p);std::abort();}
 }
 assert(p.next(r,output)==Step::Done);
 assert(p.generatedFrames()==4038172u);
 assert(blkSizes.size()==17u);
 assert(starts.size()==190u);
 assert(stopCalls==354); // includes 0x94 stream stops and B7 register-stop commands
 assert(fmRegs==15240);
 assert(msmRegs==369+177);
 // Fast starts must use the cumulative byte offsets of the referenced block.
 assert(starts[0]==0);
 assert(lengths[0]==2);
 assert(starts[1]==2);
 assert(lengths[1]==10457);
 std::printf("PASS uploaded YM2151+MSM6258: %llu samples (%.2fs), %zu ADPCM banks, %zu fast starts, %d stops\n",
    (unsigned long long)p.generatedFrames(),p.generatedFrames()/44100.0,blkSizes.size(),starts.size(),stopCalls);
}
int main(int argc,char**argv){synthetic();if(argc>1)uploadedSong(argv[1]);}
