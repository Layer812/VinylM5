from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'src/main.cpp').read_text()
assert 'if(activeMdx())' in s
assert 'mdxplayer::next' in s
assert 'vTaskDelay(1)' in s
assert 'R21 MSM6258 FAST-PCM FIX2:' in s
assert 'VinylM5 VOL RESTORED:' in s
assert 'R22 MDX:' in s
m=(r/'src/mdx_player.cpp').read_text()
assert 'heap_caps_malloc' in m
assert 'MALLOC_CAP_SPIRAM' in m
assert 'mdx_driver_load' in m
assert 'mdx_adpcm_tick' in m
assert 'fm_engine_tick' in m
assert 'adpcm_decode' in m
assert not any(x in m for x in ('esp_partition_erase', 'esp_partition_write', 'esp_partition_mmap'))
assert 'isMdx' in (r/'include/media_selection.hpp').read_text()
assert 'kCacheVersion=4' in (r/'src/sd_music.cpp').read_text()
print('PASS R22 MDX/PDX integration checks (static; ESP32 compile not tested)')
