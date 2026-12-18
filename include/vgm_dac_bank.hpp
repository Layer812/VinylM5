// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif

namespace vgmpsg {
// YM2612 VGM 0x67/0x00 data bank. PSRAM-backed and bounded on StopWatch.
// The bank belongs to one song and is released before the next one.
class DacBank {
 public:
  DacBank() = default;
  ~DacBank() { clear(); }
  DacBank(const DacBank&) = delete;
  DacBank& operator=(const DacBank&) = delete;
  void clear() {
    for (unsigned i=0; i<count_; ++i) release(blocks_[i].bytes);
    count_=0;size_=0;cursor_=0;index_=0;
  }
  template<typename Reader> bool append(Reader& source, uint32_t n, uint32_t& streamPosition) {
    if (!n) return true;
    if (count_>=kMaxBlocks || n>kMaxBytes-size_) return false;
    uint8_t* data=allocate(n);
    if (!data) return false;
    uint32_t done=0;
    while (done<n) {
      const uint32_t want=((n-done)>4096u)?4096u:n-done;
      const uint32_t got=source.read(data+done,want);
      if (got!=want) { release(data); return false; }
      done+=got; streamPosition+=got;
    }
    blocks_[count_].bytes=data;
    blocks_[count_].begin=size_;
    blocks_[count_].length=n;
    ++count_;size_+=n;
    return true;
  }
  bool seek(uint32_t offset) {
    if (offset>=size_) return false;
    cursor_=offset;index_=0;
    while(index_+1<count_ && offset>=blocks_[index_].begin+blocks_[index_].length)++index_;
    return true;
  }
  bool next(uint8_t& value) {
    if(cursor_>=size_)return false;
    while(index_+1<count_ && cursor_>=blocks_[index_].begin+blocks_[index_].length)++index_;
    const Block& b=blocks_[index_];
    if(!b.bytes || cursor_<b.begin || cursor_>=b.begin+b.length)return false;
    value=b.bytes[cursor_-b.begin];++cursor_;return true;
  }
  uint32_t size() const {return size_;}
 private:
  static const uint32_t kMaxBytes=2u*1024u*1024u;
  static const unsigned kMaxBlocks=64;
  struct Block {uint8_t* bytes=nullptr;uint32_t begin=0,length=0;};
  Block blocks_[kMaxBlocks]{};
  unsigned count_=0,index_=0;
  uint32_t size_=0,cursor_=0;
  static uint8_t* allocate(uint32_t n) {
#if defined(ARDUINO_ARCH_ESP32)
    void* p=heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if (!p && n<=32768u)p=heap_caps_malloc(n,MALLOC_CAP_8BIT);
    return static_cast<uint8_t*>(p);
#else
    return static_cast<uint8_t*>(std::malloc(n));
#endif
  }
  static void release(uint8_t* p) {
#if defined(ARDUINO_ARCH_ESP32)
    if(p)heap_caps_free(p);
#else
    std::free(p);
#endif
  }
};
} // namespace vgmpsg
