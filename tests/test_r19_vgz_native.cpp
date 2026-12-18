#include "vgz_source.hpp"
#include <zlib.h>
#include <cassert>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <iterator>
extern "C" int puff_stream(int(*writer)(void*, const unsigned char*, unsigned long),void* wctx,
 unsigned long, int(*reader)(void*,unsigned char*,unsigned long),void* rctx,unsigned long inputSize,
 unsigned char*,unsigned long* uncompressed,const unsigned char*,unsigned long*) {
 z_stream z{};if(inflateInit2(&z,-15)!=Z_OK)return -1;
 std::vector<uint8_t> input(inputSize),output(32768);size_t produced=0;
 int status=Z_OK;
 while(status!=Z_STREAM_END){
  if(z.avail_in==0){int n=reader(rctx,input.data(),inputSize);if(n<=0){inflateEnd(&z);return 2;}z.next_in=input.data();z.avail_in=n;}
  z.next_out=output.data();z.avail_out=output.size();
  status=inflate(&z,Z_NO_FLUSH);
  if(status!=Z_OK && status!=Z_STREAM_END){inflateEnd(&z);return -2;}
  const unsigned long count=output.size()-z.avail_out;
  if(count&&writer(wctx,output.data(),count)){inflateEnd(&z);return 1;}
  produced+=count;
 }
 inflateEnd(&z);*uncompressed=produced;return 0;
}
struct R{
 std::vector<uint8_t> b;size_t pos=0;
 uint32_t getSize()const{return b.size();}
 uint32_t read(void*d,uint32_t n){n=std::min<size_t>(n,b.size()-pos);std::memcpy(d,b.data()+pos,n);pos+=n;return n;}
 bool seek(int32_t at,int whence){int64_t target=whence==SEEK_SET?at:whence==SEEK_CUR?int64_t(pos)+at:int64_t(b.size())+at;if(target<0||target>(int64_t)b.size())return false;pos=target;return true;}
};
static std::vector<uint8_t> readFile(const char* path){std::ifstream f(path,std::ios::binary);return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});}
int main(int argc,char**argv){
 assert(argc==3);const auto reference=readFile(argv[1]);R f{readFile(argv[2])};
 vgz::MemoryReader buf;assert(buf.decode(f));assert(buf.getSize()==reference.size());
 std::vector<uint8_t> raw(reference.size());assert(buf.read(raw.data(),raw.size())==raw.size());
 assert(raw==reference);assert(!buf.seek(-1,SEEK_SET));assert(buf.seek(0,SEEK_SET));
 auto broken=f;broken.b.back()^=0x40;broken.pos=0;assert(!buf.decode(broken));
 broken=f;broken.b[0]=0;broken.pos=0;assert(!buf.decode(broken));
 std::puts("PASS R19 VGZ memory reader, CRC, bad gzip header (native zlib stream substitute)");
}
