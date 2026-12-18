#include "vgm_player.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

struct Reader {
  std::vector<uint8_t> bytes;
  size_t pos = 0;
  uint32_t getSize() const { return static_cast<uint32_t>(bytes.size()); }
  uint32_t read(void* dest, uint32_t n) {
    const size_t k = std::min<size_t>(n, bytes.size() - pos);
    std::memcpy(dest, bytes.data() + pos, k);
    pos += k;
    return static_cast<uint32_t>(k);
  }
  bool seek(int32_t offset, int) {
    if (offset < 0 || static_cast<size_t>(offset) > bytes.size()) return false;
    pos = static_cast<size_t>(offset);
    return true;
  }
};

int main(int argc, char** argv) {
  vgmpsg::Sn76489 chip;
  chip.reset(3579545, 44100);
  chip.write(0x90); // tone 0: max volume
  chip.write(0xB0); // tone 1: max volume
  chip.write(0xD0); // tone 2: max volume
  chip.write(0xF0); // noise: max volume
  int observedPeak = 0;
  for (int n = 0; n < 44100; ++n) {
    const int16_t v = chip.sample();
    observedPeak = std::max(observedPeak, std::abs(static_cast<int>(v)));
    assert(v >= -32000 && v <= 32000);
  }
  assert(observedPeak >= 16000);
  std::printf("PASS: four-voice full-volume 16-bit range, peak=%d\n", observedPeak);
  if (argc == 2) {
    Reader f;
    std::ifstream in(argv[1], std::ios::binary);
    assert(in.good());
    f.bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    vgmpsg::Player p;
    assert(p.open(f));
    int peak = 0;
    long double squares = 0;
    uint64_t frames = 0;
    uint64_t clipped = 0;
    for (;;) {
      int16_t v = 0;
      auto st = p.next(f, v);
      if (st == vgmpsg::Step::Done) break;
      assert(st == vgmpsg::Step::Sample);
      peak = std::max(peak, std::abs(static_cast<int>(v)));
      if (v == 32767 || v == -32768) ++clipped;
      squares += static_cast<long double>(v) * v;
      ++frames;
      assert(frames <= 44100ull * 600);
    }
    assert(frames != 0 && peak != 0 && clipped == 0);
    std::printf("PASS: external VGM frames=%llu peak=%d RMS=%.1Lf clip=%llu\n",
      static_cast<unsigned long long>(frames), peak,
      std::sqrt(squares / frames), static_cast<unsigned long long>(clipped));
  }
}
