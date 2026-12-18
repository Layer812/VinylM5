#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent.parent
src=(p/'src/main.cpp').read_text(encoding='utf8')
vgz=(p/'src/vgz_source.cpp').read_text(encoding='utf8')
assert 'xTaskCreatePinnedToCore(audioTask, "vinyl-audio", 6144, nullptr, 5, nullptr, 1)' in src
assert 'xTaskCreatePinnedToCore(decoderTask, "vinyl-mp3"' in src
assert 'nullptr, 2, nullptr, 0) != pdPASS' in src
assert 'xTaskCreatePinnedToCore(artworkTask,"vinyl-art",6144,nullptr,1,nullptr,1)' in src
assert 'if (++framesSinceIdle == yieldEvery)' in src and 'const uint32_t yieldEvery = isYm2612 ? 4096u : 512u;' in src and 'vTaskDelay(1); // still a real scheduler block' in src
assert 'if (io->used - io->lastYieldBytes >= 32768u)' in vgz and 'vTaskDelay(1);' in vgz
assert 'M5.Speaker.setVolume(gUserVolume)' in src
assert 'VinylM5 R21 VGM: source=' in src
print('PASS R21 WDT FIX1: task affinity and priority, real blocking, VGZ cooperative yield, persistent volume, R21 PCM')
