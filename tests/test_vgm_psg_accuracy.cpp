#include "vgm_player.hpp"
#include <cassert>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
#include <cmath>

struct Source {
 std::vector<uint8_t> data; size_t p=0;
 uint32_t getSize()const{return static_cast<uint32_t>(data.size());}
 uint32_t read(void* d,uint32_t n){size_t k=std::min<size_t>(n,data.size()-p);memcpy(d,data.data()+p,k);p+=k;return static_cast<uint32_t>(k);}
 bool seek(int32_t q,int w){if(w!=SEEK_SET || q<0 || static_cast<size_t>(q)>data.size())return false;p=static_cast<size_t>(q);return true;}
};
static void put32(std::vector<uint8_t>& d,size_t at,uint32_t n){for(int i=0;i<4;++i)d[at+i]=uint8_t(n>>(i*8));}
static Source noiseVgm(uint16_t feedback,uint8_t width,uint8_t flags){
 Source s;s.data.resize(0x40);
 memcpy(s.data.data(),"Vgm ",4);put32(s.data,8,0x151);put32(s.data,0x0c,1536000);
 s.data[0x28]=uint8_t(feedback);s.data[0x29]=uint8_t(feedback>>8);
 s.data[0x2a]=width;s.data[0x2b]=flags;
 s.data.insert(s.data.end(),{0x50,0xe4,0x50,0xf0,0x61,0x00,0x40,0x66});
 put32(s.data,4,static_cast<uint32_t>(s.data.size()-4));
 put32(s.data,0x18,16384);
 return s;
}
static std::vector<int16_t> render(Source& s) {
 vgmpsg::Player p;assert(p.open(s));
 std::vector<int16_t> result;
 while(true){int16_t o=0;auto step=p.next(s,o);if(step==vgmpsg::Step::Done)break;assert(step==vgmpsg::Step::Sample);result.push_back(o);assert(result.size()<44100*100);}
 assert(result.size()==p.generatedFrames());
 return result;
}
int main(int argc,char** argv){
 // All three documented SN hardware variants are preserved instead of
 // always rendering a 15-bit Sega feedback register.
 auto a=noiseVgm(0x0003,15,0x01);
 auto b=noiseVgm(0x0009,16,0x00);
 auto c=noiseVgm(0x000c,17,0x05);
 const auto x=render(a),y=render(b),z=render(c);
 assert(x.size()==16384 && y.size()==16384 && z.size()==16384);
 assert(x!=y && x!=z && y!=z);
 // Zero-tone frequency behavior from VGM flags (bit 0) must be honored.
 vgmpsg::Sn76489 sega,ti;
 sega.reset(1536000,44100,0x0009,16,0);
 ti.reset(1536000,44100,0x000C,17,1);
 sega.write(0x80);sega.write(0x00);sega.write(0x90);
 ti.write(0x80);ti.write(0x00);ti.write(0x90);
 int segaEdges=0,tiEdges=0;int a0=sega.sample(),b0=ti.sample();
 for(int i=0;i<4096;++i){int aa=sega.sample(),bb=ti.sample();segaEdges+=(aa>0)!=(a0>0);tiEdges+=(bb>0)!=(b0>0);a0=aa;b0=bb;}
 assert(segaEdges>100 && tiEdges<20);
 // Read the user's actual VGM: 44.1 kHz rate yields the full 23.47 s timeline.
 if(argc>1){Source file;std::ifstream in(argv[1],std::ios::binary);assert(in.good());file.data.assign(std::istreambuf_iterator<char>(in),{});
  vgmpsg::Player p;assert(p.open(file));assert(p.clockHz()==1536000);assert(p.noiseWidth()==17);assert(p.declaredFrames()==1034875);
  size_t frame=0;while(true){int16_t o;auto st=p.next(file,o);if(st==vgmpsg::Step::Done)break;assert(st==vgmpsg::Step::Sample);++frame;}
  assert(frame==1034875);std::printf("PASS: goemon.vgm %zu frames = %.4f seconds @ 44.1kHz; SN clock=1536000, feedback 0x000C, width17\n",frame,frame/44100.0);}
 std::puts("PASS: SN76489 variant noise, shift widths, zero-period flags, timeline");
}
