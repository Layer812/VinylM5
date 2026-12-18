// SPDX-License-Identifier: GPL-3.0-or-later
// VinylM5 MDX/PDX bridge: pinned vgmM5 driver, common 44.1kHz FIFO,
// PSRAM-only PDX. Never erase/write/mmap any flash partition.
#include "mdx_player.hpp"
#include <Arduino.h>
#include <AudioFileSource.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <climits>
extern "C" {
#include "mdx_core/mdx.h"
#include "mdx_core/mdx_driver.h"
#include "mdx_core/mdx_adpcm.h"
#include "mdx_core/mdx_fm.h"
#include "mdx_core/mdx_timer.h"
#include "mdx_core/adpcm.h"
#include "mdx_core/pdx.h"
#include <fm_engine.h>
}
namespace mdxplayer { namespace {
constexpr uint32_t kMdxMax = 512*1024;
constexpr uint32_t kPdxDecodedMax = 2200*1024; // Leave PSRAM for the 4 MiB DJ ring.
constexpr uint32_t kMaxSongSamples = 44100u*60u*20u;
mdx_file s_file{};
pdx_file s_pdx{};
mdx_driver s_driver{};
mdx_timer s_timer{};
mdx_fm s_fm{};
mdx_adpcm s_adpcm{};
uint8_t* s_mdx = nullptr;
int16_t* s_pcm = nullptr;
uint32_t s_generated = 0;
bool s_playing = false;
char s_error[100] = "MDX NOT LOADED";
uint32_t be32(const uint8_t* x) {
  return (uint32_t(x[0])<<24)|(uint32_t(x[1])<<16)|(uint32_t(x[2])<<8)|x[3];
}
void err(const char* msg) {snprintf(s_error,sizeof(s_error),"%s",msg); Serial.printf("VinylM5 MDX: %s\n",s_error);}
void clearState() {
  s_playing=false;
  // No mdx_driver_free here: this bridge owns s_mdx and frees it exactly once.
  // Do not let old channel pointers survive a song switch.
  if(s_pcm)heap_caps_free(s_pcm);
  if(s_mdx)heap_caps_free(s_mdx);
  s_pcm=nullptr;s_mdx=nullptr;
  memset(&s_file,0,sizeof(s_file));memset(&s_pdx,0,sizeof(s_pdx));
  memset(&s_driver,0,sizeof(s_driver));s_generated=0;
}
// Open sibling PDX by name as stored in MDX (case-sensitive filenames are tried
// with the two customary extension spellings, without traversing directories).
bool openSibling(AudioFileSource& reader,const char* path,const char* pdxName) {
  char prefix[512] = {};
  const char* slash=strrchr(path,'/');
  if(slash){ const size_t n=size_t(slash-path+1); if(n>=sizeof(prefix))return false;
    memcpy(prefix,path,n);prefix[n]=0; }
  const size_t n=strlen(pdxName);
  if(n==0||n>180||strstr(pdxName,"..")||strchr(pdxName,'/')||strchr(pdxName,'\\'))return false;
  char full[768];
  const char* suffix[]={"",".PDX",".pdx"};
  for(const char* ext:suffix){
    const int len=snprintf(full,sizeof(full),"%s%s%s",prefix,pdxName,ext);
    if(len>0 && size_t(len)<sizeof(full) && reader.open(full))return true;
  }
  return false;
}
// Read and decode a 96-slot PDX into one PSRAM allocation. Uncompressed MDX
// remains in PSRAM too. The published FAT16 music partition is read-only here.
bool loadPdx(AudioFileSource& reader) {
  uint8_t header[768];
  const uint32_t fileSize=reader.getSize();
  if(fileSize<sizeof(header)||reader.read(header,sizeof(header))!=sizeof(header)){
    err("PDX HEADER ERROR");return false;
  }
  uint32_t total=0;
  for(unsigned i=0;i<96;i++){
    const uint32_t off=be32(header+i*8), len=be32(header+i*8+4);
    if(!len)continue;
    if(off<sizeof(header)||off>fileSize||len>fileSize-off||len>(kPdxDecodedMax/4)){
      err("PDX DATA ERROR");return false;
    }
    if(total > kPdxDecodedMax-len*4u){err("PDX TOO LARGE FOR PSRAM");return false;}
    total+=len*4u;
    s_pdx.samples[i].ofs=off;
    s_pdx.samples[i].len=len;
    s_pdx.num_samples++;
  }
  if(!total) return true;
  s_pcm=(int16_t*)heap_caps_malloc(total,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!s_pcm){err("PDX PSRAM FULL");return false;}
  uint32_t cursor=0;
  uint8_t buf[1024];
  for(unsigned i=0;i<96;i++){
    auto& slot=s_pdx.samples[i];
    if(slot.len<=0)continue;
    if(!reader.seek(slot.ofs,SEEK_SET)){err("PDX SEEK ERROR");return false;}
    slot.decoded_data=s_pcm+cursor*2;
    slot.num_samples=slot.len*2;
    adpcm_status st{};adpcm_init(&st);
    uint32_t remain=slot.len;
    uint32_t chunks=0;
    int16_t* dst=slot.decoded_data;
    while(remain){
      const uint32_t n=remain>sizeof(buf)?sizeof(buf):remain;
      if(reader.read(buf,n)!=n){err("PDX READ ERROR");return false;}
      for(uint32_t b=0;b<n;b++){
        *dst++=adpcm_decode(buf[b]>>4,&st);
        *dst++=adpcm_decode(buf[b]&15,&st);
      }
      remain-=n;
      if((++chunks&7u)==0)vTaskDelay(1);
    }
    cursor+=slot.len;
  }
  return true;
}
} // namespace
bool open(AudioFileSource& reader,const char* mdxPath) {
  clearState();
  const uint32_t fileSize=reader.getSize();
  if(fileSize<32||fileSize>kMdxMax){err("MDX FILE SIZE ERROR");return false;}
  s_mdx=(uint8_t*)heap_caps_malloc(fileSize+32,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!s_mdx){err("MDX PSRAM FULL");return false;}
  if(reader.read(s_mdx,fileSize)!=fileSize){err("MDX READ ERROR");return false;}
  reader.close();
  memset(s_mdx+fileSize,0,32); // protect parser from truncated trailing fields
  if(mdx_file_load(&s_file,s_mdx,int(fileSize))!=0){err("MDX INVALID/COMPRESSED");return false;}
  if(s_file.pdx_filename_len){
    char filename[256]{};
    if(s_file.pdx_filename_len>250){err("PDX FILENAME TOO LONG");return false;}
    memcpy(filename,s_file.pdx_filename,s_file.pdx_filename_len);
    filename[s_file.pdx_filename_len]=0;
    if(!openSibling(reader,mdxPath,filename)){err("PDX FILE NOT FOUND");return false;}
    const bool ok=loadPdx(reader);
    reader.close();
    if(!ok)return false;
  }
  mdx_timer_init(&s_timer,44100);
  mdx_adpcm_init(&s_adpcm,44100);
  mdx_fm_init(&s_fm,44100); // same verified YM2151 core as VGM
  mdx_driver_init(&s_driver,&s_timer,&s_fm,&s_adpcm);
  if(mdx_driver_load(&s_driver,&s_file,&s_pdx)!=0){err("MDX DRIVER LOAD ERROR");return false;}
  s_driver.max_loops=2;
  s_playing=true;
  strcpy(s_error,"OK");
  Serial.printf("VinylM5 R22 MDX: tracks=%d PDX slots=%d PCM=44100 Hz PSRAM-only\n",s_file.num_tracks,s_pdx.num_samples);
  return true;
}
bool next(int16_t& sample) {
  if(!s_playing||s_driver.ended){s_playing=false;return false;}
  if(s_generated++ >= kMaxSongSamples){err("MDX MAX PLAY TIME");s_playing=false;return false;}
  int32_t l=0,r=0,al=0,ar=0;
  fm_engine_tick(&g_fm_engine,&l,&r);
  mdx_adpcm_tick(&s_adpcm,&al,&ar);
  const int64_t sum=(int64_t(l)+r+al+ar)/32;
  sample=int16_t(sum>32767?32767:(sum< -32768? -32768:sum));
  mdx_timer_advance(&s_timer,1);
  return true;
}
void close() {clearState();}
const char* error() {return s_error;}
} // namespace mdxplayer
