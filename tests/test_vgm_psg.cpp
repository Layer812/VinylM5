#include "vgm_player.hpp"
#include <cassert>
#include <cstdint>
#include <vector>
#include <cstring>
#include <cstdio>
struct Source {
  std::vector<uint8_t> data;size_t p=0;
  uint32_t getSize()const{return uint32_t(data.size());}
  uint32_t read(void* dest,uint32_t n){n=uint32_t(std::min<size_t>(n,data.size()-p));memcpy(dest,data.data()+p,n);p+=n;return n;}
  bool seek(int32_t p,int){if(p<0||size_t(p)>data.size())return false;this->p=size_t(p);return true;}
};
void put32(std::vector<uint8_t>& b,size_t p,uint32_t v){for(unsigned i=0;i<4;++i)b[p+i]=uint8_t(v>>(8*i));}
int main(){
 Source s;
 s.data.resize(0x40,0);
 memcpy(s.data.data(),"Vgm ",4);
 put32(s.data,8,0x150); put32(s.data,0x0c,3579545);
 // Latch channel 0 tone and volume, 16 samples and end.
 s.data.insert(s.data.end(),{0x50,0x80,0x50,0x1a,0x50,0x90,0x7f,0x66});
 put32(s.data,4,uint32_t(s.data.size()-4));
 vgmpsg::Player p;assert(p.open(s));int16_t v=0;
 for(int i=0;i<16;++i){auto step=p.next(s,v);assert(step==vgmpsg::Step::Sample);}
 assert(p.next(s,v)==vgmpsg::Step::Done);
 s.p=0;put32(s.data,0x0c,0);assert(!p.open(s));put32(s.data,0x0c,3579545);
 // Unsupported FM command refuses to make fake audio.
 s.data[0x40]=0x52;s.p=0;assert(p.open(s));assert(p.next(s,v)==vgmpsg::Step::Unsupported);
 // 60 Hz + 1 short wait + 50 Hz must be exactly 1,618 samples.
 Source timing;timing.data.resize(0x40,0);
 memcpy(timing.data.data(),"Vgm ",4);put32(timing.data,8,0x150);
 put32(timing.data,0x0c,3579545);
 timing.data.insert(timing.data.end(),{0x50,0x90,0x62,0x70,0x63,0x66});
 put32(timing.data,4,uint32_t(timing.data.size()-4));
 assert(p.open(timing));
 int frames=0;while(p.next(timing,v)==vgmpsg::Step::Sample)++frames;
 assert(frames==735+1+882);
 std::puts("PASS: VGM SN76489 44100 timeline, 60/50 Hz waits, EOF, invalid clock, unsupported FM");
}
