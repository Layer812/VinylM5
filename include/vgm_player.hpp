// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include "vgm_sn76489.hpp"
#ifdef VINYLM5_FM_ENABLE
#include "vgm_fm.hpp"
#include "vgm_dac_bank.hpp"
#include "vgm_pcm_bank.hpp"
#endif
namespace vgmpsg {
enum class Step { Sample, Done, Unsupported, Invalid };
// 44100 Hz native VGM timeline. Unsupported sound chips or DAC streams fail closed.
class Player {
 public:
  template<typename Reader> bool open(Reader& f) {
    uint8_t h[0x100]{};
    if(f.getSize()<0x40 || f.read(h,f.getSize()<sizeof h?f.getSize():sizeof h)!=(f.getSize()<sizeof h?f.getSize():sizeof h) || std::memcmp(h,"Vgm ",4))return false;
    const uint32_t version=le32(h+8);
    const uint32_t dataOff=(version>=0x150 && le32(h+0x34))?0x34u+le32(h+0x34):0x40u;
    const uint32_t eof=le32(h+4)?le32(h+4)+4u:f.getSize();
    if(version<0x100||dataOff<0x40||dataOff>=f.getSize()||eof>f.getSize()||eof<=dataOff)return false;
    auto clk=[&](uint32_t offset)->uint32_t {
      return dataOff>=offset+4 ? le32(h+offset):0;
    };
    const uint32_t snraw=clk(0x0c),ym2413raw=clk(0x10),ym2612raw=clk(0x2c),ym2151raw=clk(0x30);
    const uint32_t ym2203raw=clk(0x44),ym2608raw=clk(0x48),ym2610raw=clk(0x4c);
    const uint32_t ym3812raw=clk(0x50),ym3526raw=clk(0x54),ayraw=clk(0x74);
    const uint32_t segaRaw=clk(0x38),segaInterface=clk(0x3c);
    (void)segaInterface;
    const uint32_t msmRaw=clk(0x90),okiRaw=clk(0x98);
    const uint32_t c140Raw=clk(0xa8),c352Raw=clk(0xdc);
    if((segaRaw|msmRaw|okiRaw|c140Raw|c352Raw)&0x40000000u)return false;
    if(((c140Raw&0x3fffffffu)&&(c352Raw&0x3fffffffu)))return false;
    const uint32_t segaClock=segaRaw&0x3fffffffu;
    const uint32_t msmClock=msmRaw&0x3fffffffu;
    const uint32_t okiClock=okiRaw&0x3fffffffu;
    const uint32_t c140Clock=c140Raw&0x3fffffffu;
    const uint32_t c352Clock=c352Raw&0x3fffffffu;
    msmClock_=msmClock;okiClock_=okiClock;segaClock_=segaClock;c140Clock_=c140Clock;c352Clock_=c352Clock;
    const uint32_t fmraw[]={ym2413raw,ym2612raw,ym2151raw,ym2203raw,ym2608raw,ym2610raw,ym3812raw,ym3526raw};
    unsigned fmCount=0;
    for(uint32_t c:fmraw){if(c&0x3fffffffu)++fmCount;if(c&0x40000000u)return false;}
    if(fmCount>1 || (snraw&0x40000000u) || (ayraw&0x40000000u) || ((ayraw&0x3fffffffu)&&(ym2203raw||ym2608raw||ym2610raw)))return false;
    const uint32_t snClock=snraw&0x3fffffffu;
    const uint32_t ym2413Clock=ym2413raw&0x3fffffffu;
    const uint32_t ym2612Clock=ym2612raw&0x3fffffffu;
    const uint32_t ym2151Clock=ym2151raw&0x3fffffffu;
    const uint32_t ym2203Clock=ym2203raw&0x3fffffffu;
    const uint32_t ym2608Clock=ym2608raw&0x3fffffffu;
    const uint32_t ym2610Clock=ym2610raw&0x3fffffffu;
    const uint32_t ym3812Clock=ym3812raw&0x3fffffffu;
    const uint32_t ym3526Clock=ym3526raw&0x3fffffffu;
    const uint32_t ayClock=ayraw&0x3fffffffu;
    if(!(snClock||fmCount||ayClock||segaClock||msmClock||okiClock||c140Clock||c352Clock))return false;
#ifndef VINYLM5_FM_ENABLE
    if(fmCount||ayClock||segaClock||msmClock||okiClock||c140Clock||c352Clock)return false;
    (void)ym2413Clock; (void)ym2612Clock; (void)ym2151Clock; (void)ym3812Clock; (void)ym3526Clock;
#endif
    end_=eof;pos_=dataOff;wait_=0;total_=0;hasWrite_=false;wait60_=735;wait50_=882;
    streamReady_=false;streamId_=0;hasPcmData_=false;
#ifdef VINYLM5_FM_ENABLE
    dac_.clear();
    pcmbank_.clear();
#endif
    const uint16_t feedback=(version>=0x110)?uint16_t(h[0x28])|uint16_t(h[0x29])<<8:0x0009;
    const uint8_t width=(version>=0x110 && h[0x2a])?h[0x2a]:16;
    if(width<15||width>17)return false;
    const uint8_t flags=(version>=0x151)?h[0x2b]:0;
    clock_=snClock;noiseWidth_=width;declaredFrames_=le32(h+0x18);
    hasPsg_=snClock!=0;hasFm_=fmCount!=0;hasAy_=(ayClock||ym2203Clock||ym2608Clock||ym2610Clock);
    error_=Step::Invalid;psg_.reset(snClock,44100,feedback,width,flags);
#ifdef VINYLM5_FM_ENABLE
    fmChip_=ym2413Clock?FmChip::YM2413:ym2612Clock?FmChip::YM2612:
            ym2151Clock?FmChip::YM2151:ym2203Clock?FmChip::YM2203:
            ym2608Clock?FmChip::YM2608:ym2610Clock?FmChip::YM2610:
            ym3812Clock?FmChip::YM3812:ym3526Clock?FmChip::YM3526:FmChip::None;
    fm_.reset(fmChip_,ym2413Clock?ym2413Clock:ym2612Clock?ym2612Clock:
              ym2151Clock?ym2151Clock:ym2203Clock?ym2203Clock:
              ym2608Clock?ym2608Clock:ym2610Clock?ym2610Clock:ym3812Clock?ym3812Clock:ym3526Clock);
    if(hasAy_)ay_.reset(ayClock?ayClock:ym2203Clock?ym2203Clock/2:
                           ym2608Clock?ym2608Clock/4:ym2610Clock/4);
    hasPcm_=segaClock||msmClock||okiClock||c140Clock||c352Clock||
            ym2608Clock||ym2610Clock;
    pcm_.reset(msmClock,dataOff>0x94?(h[0x94]&3):0,okiRaw,
               segaClock,segaInterface,c140Clock,dataOff>0x96?h[0x96]:0,
               c352Clock,dataOff>0xd6?h[0xd6]:0,
               ym2608Clock?ym2608Clock:ym2610Clock,
               ym2608Clock?6:ym2610Clock?7:0);
#endif
    return f.seek(static_cast<int32_t>(pos_),SEEK_SET);
  }
  template<typename Reader> Step next(Reader& f,int16_t& out) {
    if(error_==Step::Unsupported)return error_;
    unsigned cmds=0;
    while(!wait_) {
      if(++cmds>8192||pos_>=end_)return error_=Step::Invalid;
      uint8_t op=0;if(!byte(f,op))return error_=Step::Invalid;
      if(op==0x66)return hasWrite_?Step::Done:Step::Unsupported;
      if(op==0x50){uint8_t v=0;if(!byte(f,v))return error_=Step::Invalid;
        if(!hasPsg_)return error_=Step::Unsupported;
        psg_.write(v);hasWrite_=true;
      } else if(op==0x4f){if(!skip(f,1))return error_=Step::Invalid;}
      else if(op==0x51||op==0x52||op==0x53||op==0x54||op==0x55||
              op==0x56||op==0x57||op==0x58||op==0x59||op==0x5a||op==0x5b||op==0xa0){
        uint8_t reg=0,val=0;if(!byte(f,reg)||!byte(f,val))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(op==0xa0){if(!hasAy_||fmChip_==FmChip::YM2203)return error_=Step::Unsupported;ay_.write(reg,val);}
        else{
          const FmChip cmdChip=op==0x51?FmChip::YM2413:op==0x52||op==0x53?FmChip::YM2612:
                               op==0x54?FmChip::YM2151:op==0x55?FmChip::YM2203:
                               op==0x56||op==0x57?FmChip::YM2608:
                               op==0x58||op==0x59?FmChip::YM2610:
                               op==0x5b?FmChip::YM3526:FmChip::YM3812;
          if(!hasFm_||fmChip_!=cmdChip)return error_=Step::Unsupported;
          const uint8_t port=(op==0x53||op==0x57||op==0x59)?1:0;
          fm_.write(port,reg,val);
          if((cmdChip==FmChip::YM2608||cmdChip==FmChip::YM2610) &&
             ((port==0 && reg>=0x10 && reg<=0x1d) || (port==1 && reg<=0x2f)))hasPcmData_=true;
        }
        hasWrite_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0x61){uint8_t a=0,b=0;if(!byte(f,a)||!byte(f,b))return error_=Step::Invalid;wait_=uint16_t(a)|(uint16_t(b)<<8);}
      else if(op==0x62)wait_=wait60_;
      else if(op==0x63)wait_=wait50_;
      else if(op==0x64){
        uint8_t target=0,lo=0,hi=0;
        if(!byte(f,target)||!byte(f,lo)||!byte(f,hi))return error_=Step::Invalid;
        if(target==0x62)wait60_=uint16_t(lo)|(uint16_t(hi)<<8);
        else if(target==0x63)wait50_=uint16_t(lo)|(uint16_t(hi)<<8);
        else return error_=Step::Unsupported;
      }
      else if(op>=0x70&&op<=0x7f)wait_=uint16_t((op&15)+1);
      else if(op==0x67){uint8_t mark=0,type=0;uint32_t n=0;
        if(!byte(f,mark)||mark!=0x66||!byte(f,type)||!word(f,n))return error_=Step::Invalid;
        if(n>end_-pos_)return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(type==0x00 && fmChip_==FmChip::YM2612){
          if(!dac_.append(f,n,pos_))return error_=Step::Unsupported;
        } else if(type==0x04||type==0x80||type==0x81||type==0x82||type==0x83||
                  type==0x8b||type==0x8d||type==0x92){
          const bool allowed=(type==0x04&&msmClock_)||(type==0x80&&segaClock_)||
            (type==0x8b&&okiClock_)||(type==0x8d&&c140Clock_)||(type==0x92&&c352Clock_)||
            (type==0x81&&fmChip_==FmChip::YM2608)||
            (type==0x82&&(fmChip_==FmChip::YM2608||fmChip_==FmChip::YM2610))||
            (type==0x83&&fmChip_==FmChip::YM2610);
          if(!allowed||!pcmbank_.append(f,type,n,pos_,pcm_))return error_=Step::Unsupported;
          hasPcmData_=true;
        } else return error_=Step::Unsupported;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0xe0){
        uint32_t offset=0;if(!word(f,offset))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(fmChip_!=FmChip::YM2612||!dac_.seek(offset))return error_=Step::Unsupported;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op>=0x80&&op<=0x8f){
#ifdef VINYLM5_FM_ENABLE
        uint8_t sample=0;
        if(fmChip_!=FmChip::YM2612||!dac_.next(sample))return error_=Step::Unsupported;
        fm_.write(0,0x2a,sample);hasWrite_=true;
        wait_=op&0x0f;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0xb7||op==0xb8){
        uint8_t reg=0,val=0;if(!byte(f,reg)||!byte(f,val))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(!(op==0xb7?pcm_.writeMsm(reg,val):pcm_.writeOki(reg,val)))return error_=Step::Unsupported;
        hasWrite_=true;hasPcmData_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0xc0){
        uint8_t lo=0,hi=0,val=0;if(!byte(f,lo)||!byte(f,hi)||!byte(f,val))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(!pcm_.writeSega(uint16_t(lo)|(uint16_t(hi)<<8),val))return error_=Step::Unsupported;
        hasWrite_=true;hasPcmData_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0xd4){
        uint8_t bank=0,reg=0,val=0;if(!byte(f,bank)||!byte(f,reg)||!byte(f,val))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(!pcm_.writeNamco((uint16_t(bank)<<8)|reg,val))return error_=Step::Unsupported;
        hasWrite_=true;hasPcmData_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0xe1){
        uint8_t ah=0,al=0,dh=0,dl=0;
        if(!byte(f,ah)||!byte(f,al)||!byte(f,dh)||!byte(f,dl))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(!pcm_.writeNamco((uint16_t(ah)<<8)|al,(uint16_t(dh)<<8)|dl))return error_=Step::Unsupported;
        hasWrite_=true;hasPcmData_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0x90){
        uint8_t id=0,chip=0,port=0,reg=0;
        if(!byte(f,id)||!byte(f,chip)||!byte(f,port)||!byte(f,reg))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        if(chip!=0x17||port!=0||reg!=0x01)return error_=Step::Unsupported;
        streamId_=id;streamReady_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0x91){
        uint8_t id=0,bank=0,step=0,base=0;
        if(!byte(f,id)||!byte(f,bank)||!byte(f,step)||!byte(f,base))return error_=Step::Invalid;
        if(!streamReady_||id!=streamId_||bank!=0x04||step!=1||base!=0)return error_=Step::Unsupported;
      } else if(op==0x92){
        uint8_t id=0;uint32_t rate=0;
        if(!byte(f,id)||!word(f,rate))return error_=Step::Invalid;
        if(!streamReady_||id!=streamId_||rate<1000||rate>96000)return error_=Step::Unsupported;
#ifdef VINYLM5_FM_ENABLE
        if(!pcm_.setMsmStreamHz(rate))return error_=Step::Unsupported;
#endif
      } else if(op==0x93){
        uint8_t id=0,mode=0;uint32_t offset=0,length=0;
        if(!byte(f,id)||!word(f,offset)||!byte(f,mode)||!word(f,length))return error_=Step::Invalid;
        if(!streamReady_||id!=streamId_||mode>1)return error_=Step::Unsupported;
#ifdef VINYLM5_FM_ENABLE
        if(!pcm_.startMsmStream(offset,length))return error_=Step::Unsupported;
        hasWrite_=true;hasPcmData_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0x94){
        uint8_t id=0;if(!byte(f,id))return error_=Step::Invalid;
        if(!streamReady_||id!=streamId_)return error_=Step::Unsupported;
#ifdef VINYLM5_FM_ENABLE
        if(!pcm_.writeMsm(0,2))return error_=Step::Unsupported;
#endif
      } else if(op==0x95){
        // Fast PCM stream start: stream ID, 16-bit data block index, flags.
        // Type 0x04 is the MSM6258 ADPCM bank selected by VGM 0x91.
        uint8_t id=0,lo=0,hi=0,flags=0;
        if(!byte(f,id)||!byte(f,lo)||!byte(f,hi)||!byte(f,flags))return error_=Step::Invalid;
#ifdef VINYLM5_FM_ENABLE
        uint32_t offset=0,length=0;
        // Only non-looping mode is implemented; never play looped PCM incorrectly.
        if(!streamReady_||id!=streamId_||flags!=0||
           !pcmbank_.msmBlock(uint16_t(lo)|(uint16_t(hi)<<8),offset,length)||
           !pcm_.startMsmStream(offset,length))return error_=Step::Unsupported;
        hasWrite_=true;hasPcmData_=true;
#else
        return error_=Step::Unsupported;
#endif
      } else if(op==0x68)return error_=Step::Unsupported;
      else return error_=Step::Unsupported;
    }
    // R23: vgmM5 mixes stereo chip outputs then divides by chip count * 8.
    // FM already has an /8 mono fold, but Vinyl's SN76489 is raw (up to
    // +/-32000). In dual FM+SN songs the former path made SN 8x too loud,
    // heard as a strong continuous hiss/buzz over the YM2612 melody.
    // Only adjust FM+SN mixed songs; preserve SN-only and FM-only gain.
    int32_t mix=hasPsg_?int32_t(psg_.sample()):0;
    if(hasPsg_ && hasFm_) mix/=8;
#ifdef VINYLM5_FM_ENABLE
    if(hasFm_)mix+=fm_.sample();
    if(hasAy_)mix+=ay_.sample();
    if(hasPcm_)mix+=pcm_.sample();
    const int active=(hasPsg_?1:0)+(hasFm_?1:0)+(hasAy_?1:0)+(hasPcmData_?1:0);
    if(active>1)mix/=active; // Avoid clipping mixed-chip VGM; single-chip gain unchanged.
#endif
    if(mix>32767)mix=32767;
    if(mix<-32768)mix=-32768;
    out=int16_t(mix);--wait_;++total_;return Step::Sample;
  }
  uint64_t generatedFrames()const{return total_;}
  uint32_t declaredFrames()const{return declaredFrames_;}
  uint32_t clockHz()const{return clock_;}
  uint8_t noiseWidth()const{return noiseWidth_;}
  const char* chipName()const {
#ifdef VINYLM5_FM_ENABLE
    if(fmChip_==FmChip::YM2413)return "YM2413";
    if(fmChip_==FmChip::YM2612)return "YM2612";
    if(fmChip_==FmChip::YM2151)return "YM2151";
    if(fmChip_==FmChip::YM2203)return "YM2203+SSG";
    if(fmChip_==FmChip::YM2608)return "YM2608 FM+SSG";
    if(fmChip_==FmChip::YM2610)return "YM2610 FM+SSG";
    if(fmChip_==FmChip::YM3812)return "YM3812";
    if(fmChip_==FmChip::YM3526)return "YM3526 (OPL)";
    if(hasAy_)return "AY-3-8910";
    if(msmClock_)return "MSM6258";
    if(okiClock_)return "MSM6295";
    if(segaClock_)return "SegaPCM";
    if(c140Clock_)return "Namco C140";
    if(c352Clock_)return "Namco C352";
#endif
    return hasPsg_?"SN76489":"NONE";
  }
 private:
  template<typename Reader> bool byte(Reader& f,uint8_t& val){if(pos_>=end_||f.read(&val,1)!=1)return false;++pos_;return true;}
  template<typename Reader> bool word(Reader& f,uint32_t& val){uint8_t b=0;val=0;for(unsigned i=0;i<4;++i){if(!byte(f,b))return false;val|=uint32_t(b)<<(i*8);}return true;}
  template<typename Reader> bool skip(Reader& f,uint32_t n){if(n>end_-pos_)return false;pos_+=n;return f.seek(static_cast<int32_t>(pos_),SEEK_SET);}
  static uint32_t le32(const uint8_t*p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
  Sn76489 psg_;
#ifdef VINYLM5_FM_ENABLE
  FmBridge fm_;
  AyBridge ay_;
  FmChip fmChip_=FmChip::None;
  DacBank dac_;
  PcmBridge pcm_;
  PcmBank pcmbank_;
#endif
  uint32_t pos_=0,end_=0,wait_=0,declaredFrames_=0,clock_=0;
  uint16_t wait60_=735,wait50_=882;
  uint64_t total_=0;
  uint8_t noiseWidth_=16,streamId_=0;
  uint32_t msmClock_=0,okiClock_=0,segaClock_=0,c140Clock_=0,c352Clock_=0;
  bool hasPcm_=false,hasPcmData_=false,streamReady_=false;
  bool hasWrite_=false,hasPsg_=false,hasFm_=false,hasAy_=false;
  Step error_=Step::Invalid;
};
}
