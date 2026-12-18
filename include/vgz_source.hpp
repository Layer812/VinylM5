// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
namespace vgz {
class MemoryReader {
 public:
  MemoryReader()=default;
  ~MemoryReader();
  MemoryReader(const MemoryReader&)=delete;
  MemoryReader& operator=(const MemoryReader&)=delete;
  template<class Reader> bool decode(Reader& r){
    return decodeCallbacks(&r,[](void* ctx,void* d,uint32_t n)->uint32_t{
      return static_cast<Reader*>(ctx)->read(d,n);
    },[](void* ctx,int32_t off,int origin)->bool{
      return static_cast<Reader*>(ctx)->seek(off,origin);
    },r.getSize());
  }
  uint32_t read(void* dst,uint32_t n);
  bool seek(int32_t offset,int origin);
  uint32_t getSize()const{return length_;}
  const uint8_t* dataAt(uint32_t at,uint32_t n)const {
    return data_ && at<=length_ && n<=length_-at ? data_+at : nullptr;
  }
  const char* error()const{return err_;}
 private:
  using ReadFn=uint32_t(*)(void*,void*,uint32_t);
  using SeekFn=bool(*)(void*,int32_t,int);
  bool decodeCallbacks(void* source,ReadFn read,SeekFn seek,uint32_t size);
  uint8_t* data_=nullptr;
  uint32_t length_=0,pos_=0;
  const char* err_="not opened";
};
}
