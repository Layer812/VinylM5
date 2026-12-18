// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstdlib>
#include "vgm_pcm.hpp"
#include "vgz_source.hpp"
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif
namespace vgmpsg {
namespace detail {
template<typename Reader> inline const uint8_t* directData(Reader&,uint32_t,uint32_t){return nullptr;}
inline const uint8_t* directData(vgz::MemoryReader& r,uint32_t off,uint32_t n){return r.dataAt(off,n);}
}
class PcmBank {
 public:
  PcmBank()=default;
  ~PcmBank(){clear();}
  PcmBank(const PcmBank&)=delete;
  PcmBank& operator=(const PcmBank&)=delete;
  void clear(){
    for(unsigned i=0;i<count_;++i)if(owned_[i])std::free(owned_[i]);
    count_=0;used_=0;msmCount_=0;msmTotal_=0;
  }
  // VGM 0x95 refers to its 0x67/type-0x04 blocks by *type-local* index.
  // The MSM6258 decoder instead uses concatenated stream offsets.
  bool msmBlock(uint16_t index,uint32_t& offset,uint32_t& length) const {
    if(index>=msmCount_)return false;
    offset=msmOffsets_[index];length=msmSizes_[index];return length!=0;
  }
  template<typename Reader> bool append(Reader& r,uint8_t type,uint32_t n,uint32_t& pos,PcmBridge& pcm){
    if(!n || count_>=64 || n>maxBytes_-used_)return false;
    if(type==0x04 && (msmCount_>=64 || n>0xffffffffu-msmTotal_))return false;
    const uint8_t* borrowed=detail::directData(r,pos,n);
    uint8_t* allocated=nullptr;
    if(borrowed){if(!r.seek(static_cast<int32_t>(pos+n),SEEK_SET))return false;pos+=n;}
    else{
#if defined(ARDUINO_ARCH_ESP32)
      allocated=static_cast<uint8_t*>(heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
      allocated=static_cast<uint8_t*>(std::malloc(n));
#endif
      if(!allocated)return false;
      for(uint32_t i=0;i<n;){const uint32_t step=(n-i>4096)?4096:n-i;
        if(r.read(allocated+i,step)!=step){std::free(allocated);return false;}
        pos+=step;i+=step;
      }
    }
    const uint8_t* ptr=borrowed?borrowed:allocated;
    if(!pcm.registerData(type,ptr,n)){std::free(allocated);return false;}
    if(type==0x04){
      msmOffsets_[msmCount_]=msmTotal_;
      msmSizes_[msmCount_]=n;
      ++msmCount_;msmTotal_+=n;
    }
    owned_[count_++]=allocated;used_+=n;return true;
  }
 private:
  static constexpr uint32_t maxBytes_=2u*1024u*1024u;
  uint8_t* owned_[64]{};unsigned count_=0;uint32_t used_=0;
  uint32_t msmOffsets_[64]{},msmSizes_[64]{};
  unsigned msmCount_=0;uint32_t msmTotal_=0;
};
}
