// SPDX-License-Identifier: MIT
// SN76489 register and synthesis behavior adapted from Layer812/vgmM5
// lib/vgmM5lib/src/psg_engine.[ch]. Sample-rate-independent 16-bit mono mixer.
#pragma once
#include <cstdint>
#include <algorithm>
namespace vgmpsg {
class Sn76489 {
 public:
  void reset(uint32_t clock, uint32_t rate, uint16_t feedback=0x0009,
             uint8_t width=16, uint8_t flags=0) {
    rate_=rate;
    // VGM header flags bit 3 disables the SN's external /8 clock divider.
    const uint32_t divider=(flags&0x08)?2u:16u;
    ticksPerSecond_=clock;
    ticksPerSample_=rate*divider;
    // Exact integer ratio; no cumulative 16.16 pitch rounding at 44.1 kHz.
    accum_=0; latch_=0; latchedVolume_=false;
    noiseWidth_=width>=15&&width<=17?width:16;
    noiseFeedback_=feedback?feedback:0x0009;
    flags_=flags;
    for(auto& c:channel_){c={};c.period=0x400;c.counter=0;c.volume=15;c.sign=1;}
    noiseCounter_=0;noiseVolume_=15;noiseControl_=0;
    noiseSign_=1;noiseShift_=1u<<(noiseWidth_-1);
  }
  void write(uint8_t v) {
    if(v&0x80) {
      latch_=(v>>5)&3;latchedVolume_=(v&0x10)!=0;
      const uint8_t val=v&0x0f;
      if(latchedVolume_) {if(latch_<3)channel_[latch_].volume=val;else noiseVolume_=val;}
      else if(latch_<3)channel_[latch_].period=(channel_[latch_].period&0x3f0)|val;
      else {noiseControl_=val&7;noiseShift_=1u<<(noiseWidth_-1);}
    } else {
      if(!latchedVolume_ && latch_<3)channel_[latch_].period=(channel_[latch_].period&15)|((v&0x3f)<<4);
      else if(latchedVolume_) {if(latch_<3)channel_[latch_].volume=v&15;else noiseVolume_=v&15;}
    }
  }
  int16_t sample() {
    accum_+=ticksPerSecond_;
    while(accum_ >= ticksPerSample_) {
      accum_-=ticksPerSample_;
      for(auto& c:channel_) {
        if(c.counter>0)--c.counter;
        if(c.counter<=0){c.counter=c.period?c.period:((flags_&1)?0x400:1);c.sign=-c.sign;}
      }
      if(noiseCounter_>0)--noiseCounter_;
      if(noiseCounter_<=0) {
        const unsigned clockSel=noiseControl_&3u;
        noiseCounter_=clockSel==3?(channel_[2].period?channel_[2].period:((flags_&1)?0x400:1)):(0x10<<clockSel);
        noiseSign_=-noiseSign_;
        if(noiseSign_>0){
          const unsigned b0=noiseShift_&1u;
          unsigned feedback=b0;
          if(noiseControl_&4) {
            // Per-file MAME-compatible feedback taps (VGM 0x28) and width (0x2A).
            uint32_t taps=noiseShift_&noiseFeedback_;
            taps^=taps>>16;taps^=taps>>8;taps^=taps>>4;taps^=taps>>2;taps^=taps>>1;
            feedback=taps&1u;
            if(flags_&0x10)feedback^=1u; // NCR8496 XNOR variant.
          }
          noiseShift_=(noiseShift_>>1)|(feedback<<(noiseWidth_-1));
        }
      }
    }
    static constexpr int32_t kVolume[16]={8000,6355,5048,4009,3185,2530,2009,1596,1268,1007,800,635,505,401,319,0};
    int32_t mix=0;
    for(const auto& c:channel_)mix+=c.sign*kVolume[c.volume];
    mix+=(noiseShift_&1?1:-1)*kVolume[noiseVolume_];
    // Four voices cannot exceed 4 * 8000 = 32000 PCM counts at full level.
    // Use the full safe 16-bit range instead of attenuating every VGM by 6 dB.
    static_assert(8000 * 4 < 32767, "SN76489 mix must fit signed 16-bit PCM");
    if(flags_&0x02)mix=-mix;
    return static_cast<int16_t>(std::max<int32_t>(-32768,std::min<int32_t>(32767,mix)));
  }
 private:
  struct Channel{uint16_t period=0;int32_t counter=0;uint8_t volume=15;int sign=1;};
  Channel channel_[3]{};
  uint32_t rate_=44100,ticksPerSecond_=0,ticksPerSample_=44100*16,accum_=0;
  int noiseCounter_=0,noiseSign_=1;
  uint8_t latch_=0,noiseVolume_=15,noiseControl_=0;
  bool latchedVolume_=false;
  uint32_t noiseShift_=0x8000;
  uint16_t noiseFeedback_=0x0009;
  uint8_t noiseWidth_=16,flags_=0;
};
}
