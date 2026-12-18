// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Layer812

#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>
#include "music_flash.hpp"
static std::vector<uint8_t> flash(0xcf0000,0xff);
static esp_partition_t partition{0x310000,0xcf0000};
const esp_partition_t* esp_partition_find_first(int,int sub,const char* label){
 if(partition.address==0x310000 && !strcmp(label,"spiffs") && sub==ESP_PARTITION_SUBTYPE_DATA_SPIFFS)return &partition;
 if(partition.address==0x320000 && !strcmp(label,"storage") && sub==ESP_PARTITION_SUBTYPE_DATA_FAT)return &partition;
 return nullptr;
}
int esp_partition_read(const esp_partition_t*,uint32_t addr,void* dst,uint32_t len){if(uint64_t(addr)+len>flash.size())return -1;memcpy(dst,flash.data()+addr,len);return 0;}
int esp_partition_write(const esp_partition_t*,uint32_t addr,const void* src,uint32_t len){if(uint64_t(addr)+len>flash.size())return -1;for(uint32_t i=0;i<len;i++)flash[addr+i]&=static_cast<const uint8_t*>(src)[i];return 0;}
int esp_partition_erase_range(const esp_partition_t*,uint32_t addr,uint32_t len){if(uint64_t(addr)+len>flash.size())return -1;memset(flash.data()+addr,0xff,len);return 0;}
static uint16_t rd16(uint32_t at){return flash[at] | (flash[at+1]<<8);}
static void put16(uint32_t p,uint16_t n){flash[p]=n;flash[p+1]=n>>8;}
static void put32(uint32_t p,uint32_t n){put16(p,n);put16(p+2,n>>16);}
static void name(uint8_t* dst,const char* base,const char* ext,uint8_t att,uint16_t cl,uint32_t sz){
 memset(dst,' ',11);memcpy(dst,base,strlen(base));memcpy(dst+8,ext,strlen(ext));dst[11]=att;
 dst[26]=cl;dst[27]=cl>>8;dst[28]=sz;dst[29]=sz>>8;dst[30]=sz>>16;dst[31]=sz>>24;
}
int main(){
 assert(musicflash::begin());
 assert(musicflash::formatFAT16());
 assert(musicflash::isFat16());
 const uint16_t rootSec=rd16(14)+flash[16]*rd16(22),spc=flash[13];
 const uint32_t root=rootSec*512;
 uint8_t* d=flash.data()+root;
 name(d,"ONE","MP3",0x20,2,6);
 // UTF-16 FAT long filename for the folder "音楽".
 uint8_t* lfn=d+32;memset(lfn,0xff,32);lfn[0]=0x41;lfn[11]=0x0f;lfn[13]=0x11;
 lfn[1]=0xf3;lfn[2]=0x97;lfn[3]=0x7d;lfn[4]=0x69;lfn[5]=0;lfn[6]=0;
 name(d+64,"ALBUM","",0x10,3,0);
 name(d+96,"TWO","VGM",0x20,4,7);
 d[128]=0;
 const uint32_t dataStart=(rootSec+32)*512;
 uint32_t album=dataStart+uint32_t(spc)*512;
 name(flash.data()+album,"SONG","MP3",0x20,5,12);
 // Real Windows FLAC uses FAT LFN because its extension has four letters.
 uint8_t* lf=flash.data()+album+32;memset(lf,0xff,32);
 lf[0]=0x41;lf[11]=0x0f;lf[13]=0x22;
 const char* longFlac="LONG.FLAC";const int offsets[]={1,3,5,7,9,14,16,18,20,22,24,28,30};
 for(size_t k=0;k<strlen(longFlac);k++){
   lf[offsets[k]]=uint8_t(longFlac[k]);lf[offsets[k]+1]=0;
 }
 lf[offsets[strlen(longFlac)]]=0;lf[offsets[strlen(longFlac)]+1]=0;
 name(flash.data()+album+64,"LONG~1","FLA",0x20,7,4);
 name(flash.data()+album+96,"COVER","PNG",0x20,6,28);
 name(flash.data()+album+128,"SAMPLE","PDX",0x20,8,9);
 flash[album+160]=0;
 const uint32_t fatSec=rd16(14)*512;
 const uint32_t clusterBytes=uint32_t(spc)*512;
 // FAT2-8 end-of-chain entries
 for(int i=2;i<=8;i++)put16(fatSec+i*2,0xffff);
 memcpy(flash.data()+dataStart,"HELLO!",6);
 memcpy(flash.data()+dataStart+2*clusterBytes,"GOODBYE",7);
 memcpy(flash.data()+dataStart+3*clusterBytes,"SOUND_SOUND!",12);
 memcpy(flash.data()+dataStart+5*clusterBytes,"fLaC",4);
 memcpy(flash.data()+dataStart+6*clusterBytes,"ADPCM_PDX",9);
 uint8_t png[28]={0x89,'P','N','G',13,10,26,10,0,0,0,13,'I','H','D','R',0,0,0,100,0,0,0,100};
 memcpy(flash.data()+dataStart+4*clusterBytes,png,28);
 assert(musicflash::selectByIndex(0,0));
 assert(musicflash::folderCount()==2 && musicflash::trackCount()==2);
 assert(!strcmp(musicflash::selectedTrack().filename,"ONE.MP3"));
 musicflash::FileSource f;assert(f.open("/track.mp3"));
 char b[40]={};assert(f.read(b,6)==6 && !strcmp(b,"HELLO!"));f.close();
 assert(musicflash::nextTrackIndex()==1);
 assert(musicflash::selectByIndex(0,1));
 assert(musicflash::nextTrackIndex()==0); // album playlist wraps to first track
 assert(musicflash::selectByIndex(0,0));
 assert(musicflash::selectByIndex(1,0));
 assert(!strcmp(musicflash::folderName(),"音楽") && musicflash::trackCount()==2);
 assert(f.open("/song.mp3"));memset(b,0,sizeof(b));assert(f.read(b,12)==12&&!strcmp(b,"SOUND_SOUND!"));f.close();
 assert(musicflash::selectByIndex(1,1));
 assert(!strcmp(musicflash::selectedTrack().filename,"LONG.FLAC"));
 // Companion PDX must open by its own filename; formerly this ignored
 // the requested name and reopened the selected FLAC/MDX instead.
 assert(f.open("sample.pdx"));
 memset(b,0,sizeof(b));assert(f.read(b,9)==9&&!strcmp(b,"ADPCM_PDX"));
 f.close();
 assert(!strcmp(musicflash::selectedTrack().filename,"LONG.FLAC"));
 assert(!f.open("MISSING.PDX") && !f.isOpen());
 assert(!strcmp(musicflash::selectedTrack().filename,"LONG.FLAC"));
 assert(f.open("/song.flac"));memset(b,0,sizeof(b));assert(f.read(b,4)==4&&!strcmp(b,"fLaC"));f.close();
 uint8_t* image=nullptr;uint32_t n=0;uint16_t w=0,h=0;
 assert(musicflash::loadFirstFolderPng(image,n,w,h));
 assert(image && n==28 && w==100 && h==100);free(image);
 assert(musicflash::nextFolderIndex()==0);
 // The actual 2026-11-17 device has FAT (0x81), label storage, at 0x320000.
 partition={0x320000,0xae0000};
 flash.assign(partition.size,0xff);
 assert(musicflash::begin());
 assert(musicflash::capacityBytes()==0xae0000);
 assert(musicflash::formatFAT16() && musicflash::isFat16());
 puts("PASS R17/R22 FAT16: ROOT/ALBUM audio, named sibling PDX, missing-PDX safe failure, selected-track preserved");
}
