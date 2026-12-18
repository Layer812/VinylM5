from pathlib import Path
r=Path(__file__).resolve().parents[1]
f=(r/'src/music_flash.cpp').read_text()
u=(r/'src/usb_music.cpp').read_text()
m=(r/'src/main.cpp').read_text()
assert 'ESP_PARTITION_SUBTYPE_DATA_FAT, "storage"' in f
assert '0x320000u && fat->size == 0xAE0000u' in f
assert 'ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs"' in f
assert 'media::isAudio(e.name) && trackN<kMaxTracks' in f
assert 'musicflash::rawWrite(cachedSector,cache,4096)' in u
assert 'esp_partition_find_first' not in u
assert 'gFatStorage&&media::isVgm(musicflash::selectedTrack().filename)' in m
assert 'gFatStorage&&media::isFlac(musicflash::selectedTrack().filename)' in m
assert 'USB-VGM' in m and 'USB-FLAC' in m and 'USB-MP3' in m
assert 'COPY MP3 FLAC VGM' in m
print('PASS R17 USB-FAT16 storage layout + folders + MP3/FLAC/VGM selection')
