#include "vgm_oki6295.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
int main(){
 vgmpsg::Oki6295 chip;chip.reset(1000000);
 std::vector<uint8_t> rom(8+0x200,0);
 rom[0]=0x00;rom[1]=0x02; // ROM size 512
 rom[8+0]=0;rom[8+1]=1;rom[8+2]=0; // sample 0 starts at 0x100
 rom[8+3]=0;rom[8+4]=1;rom[8+5]=1; // ends at 0x101 (inclusive)
 rom[8+0x100]=0x77;rom[8+0x101]=0x77;
 assert(chip.addRom(rom.data(),uint32_t(rom.size())));
 assert(chip.write(0,0x80)); // sample 0
 assert(chip.write(0,0x10)); // start voice 0 full volume
 int32_t peak=0;
 for(int i=0;i<40;++i){int32_t s=chip.sample();if(s<0)s=-s;if(s>peak)peak=s;}
 assert(peak>0);
 assert(chip.write(0,0x08)); // stop voice 0
 assert(chip.sample()==0);
 assert(!chip.write(0x0e,0x34)); // unsupported banking must fail
 chip.reset(1000000);
 assert(chip.sample()==0);
 std::puts("PASS R21: native MSM6295 four-voice ADPCM sample, stop and unsupported banking");
}
