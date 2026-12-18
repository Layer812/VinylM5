// SPDX-License-Identifier: GPL-3.0-or-later
// Deflate decompression by Mark Adler (puff), pinned from Layer812/vgmM5.
#include "vgz_source.hpp"
#include <esp_heap_caps.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif
#include <cstdlib>
#include <cstring>
#include <cstdio>
extern "C" int puff_stream(int (*write_cb)(void*,const unsigned char*,unsigned long),void* write_ctx,
    unsigned long window_size,int (*read_cb)(void*,unsigned char*,unsigned long),void* read_ctx,
    unsigned long in_buf_size,unsigned char* dest,unsigned long* destlen,
    const unsigned char* source,unsigned long* sourcelen);
namespace vgz {
namespace {
uint32_t le32(const uint8_t*b){return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);}
uint32_t crcTable[256];
void initCrc(){static bool ready=false;if(ready)return;for(unsigned i=0;i<256;++i){uint32_t v=i;for(int j=0;j<8;++j)v=(v>>1)^((v&1)?0xedb88320u:0u);crcTable[i]=v;}ready=true;}
struct IO {
  void* src;uint32_t(*read)(void*,void*,uint32_t);
  uint32_t remaining=0,used=0,limit=0,crc=0xffffffffu;
  uint8_t* out=nullptr;
  uint32_t lastYieldBytes=0;
};
int readDeflate(void* ctx,unsigned char* d,unsigned long n){
  IO* io=static_cast<IO*>(ctx);
  if(!io->remaining)return 0;
  if(n>io->remaining)n=io->remaining;
  const uint32_t got=io->read(io->src,d,uint32_t(n));
  if(got>io->remaining)return -1;
  io->remaining-=got;return int(got);
}
int writePlain(void* ctx,const unsigned char* data,unsigned long n){
  IO* io=static_cast<IO*>(ctx);
  if(n>io->limit-io->used)return -1;
  std::memcpy(io->out+io->used,data,n);
  for(unsigned long i=0;i<n;++i)io->crc=crcTable[(io->crc^data[i])&255]^(io->crc>>8);
  io->used+=uint32_t(n);
#if defined(ARDUINO_ARCH_ESP32)
  // CRC and inflate can run before the PCM FIFO is active; give Core 0 Idle
  // real execution time even if no compressed-file read has blocked recently.
  if (io->used - io->lastYieldBytes >= 32768u) {
    io->lastYieldBytes = io->used;
    vTaskDelay(1);
  }
#endif
  return 0;
}
}
MemoryReader::~MemoryReader(){if(data_)std::free(data_);}
uint32_t MemoryReader::read(void* dest,uint32_t n){
  if(n>length_-pos_)n=length_-pos_;
  if(n)std::memcpy(dest,data_+pos_,n);
  pos_+=n;return n;
}
bool MemoryReader::seek(int32_t off,int origin){
  const int64_t target=origin==SEEK_SET?off:origin==SEEK_CUR?int64_t(pos_)+off:origin==SEEK_END?int64_t(length_)+off:-1;
  if(target<0||target>length_)return false;
  pos_=uint32_t(target);return true;
}
bool MemoryReader::decodeCallbacks(void* source,ReadFn readFn,SeekFn seekFn,uint32_t total){
  err_="invalid gzip";
  if(data_){std::free(data_);data_=nullptr;}length_=pos_=0;
  if(total<18||!seekFn(source,0,SEEK_SET))return false;
  auto readExact=[&](void* d,uint32_t n){return readFn(source,d,n)==n;};
  uint8_t header[10];if(!readExact(header,10))return false;
  if(header[0]!=0x1f||header[1]!=0x8b||header[2]!=8||(header[3]&0xe0))return false;
  uint32_t off=10;
  auto skipBytes=[&](uint32_t n)->bool{
    if(n>total-8||off>total-8-n)return false;
    off+=n;return seekFn(source,int32_t(off),SEEK_SET);
  };
  auto zstring=[&]()->bool{
    for(uint32_t count=0;count<4096&&off<total-8;++count){uint8_t b=0;if(!readExact(&b,1))return false;++off;if(b==0)return true;}return false;
  };
  if(header[3]&4){uint8_t x[2];if(!readExact(x,2))return false;off+=2;if(!skipBytes(uint32_t(x[0])|(uint32_t(x[1])<<8)))return false;}
  if((header[3]&8)&&!zstring())return false;
  if((header[3]&16)&&!zstring())return false;
  if((header[3]&2)&&!skipBytes(2))return false;
  if(off>=total-8)return false;
  uint8_t tail[8];if(!seekFn(source,int32_t(total-8),SEEK_SET)||!readExact(tail,8))return false;
  const uint32_t expectedCrc=le32(tail),isize=le32(tail+4);
  // Keep substantial PSRAM for the 44.1kHz FIFO, covers and UI sprites.
  if(isize<0x40||isize>3u*1024u*1024u){err_="VGZ expanded file too large";return false;}
  if(!seekFn(source,int32_t(off),SEEK_SET))return false;
  uint8_t* output=static_cast<uint8_t*>(heap_caps_malloc(isize,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if(!output){err_="VGZ PSRAM unavailable";return false;}
  uint8_t* window=static_cast<uint8_t*>(std::malloc(32768));
  uint8_t* input=static_cast<uint8_t*>(std::malloc(4096));
  if(!window||!input){std::free(window);std::free(input);std::free(output);err_="VGZ buffer allocation";return false;}
  initCrc();
  IO io{};
  io.src=source;
  io.read=readFn;
  io.remaining=total-8-off;
  io.used=0;
  io.limit=isize;
  io.crc=0xffffffffu;
  io.out=output;
  unsigned long expanded=isize,consumed=0;
  const int rc=puff_stream(writePlain,&io,32768,readDeflate,&io,4096,window,&expanded,input,&consumed);
  std::free(window);std::free(input);
  if(rc!=0||io.used!=isize||expanded!=isize||~io.crc!=expectedCrc){
    std::free(output);err_="VGZ decompression or CRC error";return false;
  }
  data_=output;length_=isize;pos_=0;err_="OK";return true;
}
}
