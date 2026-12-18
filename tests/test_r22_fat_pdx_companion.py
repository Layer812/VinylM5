#!/usr/bin/env python3
"""R22 FAT16 PDX companion regression (source-level invariant tests)."""
from pathlib import Path
base = Path(__file__).resolve().parents[1]
fat = (base / 'src/music_flash.cpp').read_text(encoding='utf-8')
mdx = (base / 'src/mdx_player.cpp').read_text(encoding='utf-8')
assert 'bool FileSource::open(const char* path)' in fat
assert 'if (strcmp(path, selectedTrack().filename) == 0) return openTrack(selectedTrack());' in fat
assert 'scanDir(folders[currentFolder].cl' in fat
assert 'strcasecmp(entry.name, path) == 0' in fat
assert 'sibling.firstCluster=entry.cl;' in fat
assert 'sibling.size=entry.size;' in fat
assert 'if (!found) return false;' in fat
assert 'const bool opened = openTrack(sibling);' in fat
assert 'FileSource::open(const char*) { return openTrack(selectedTrack()); }' not in fat
assert 'reader.open(full)' in mdx and 'reader.close();' in mdx
assert 'esp_partition_erase' not in mdx and 'esp_partition_write' not in mdx
assert 'MALLOC_CAP_SPIRAM' in mdx
assert 'FAT PDX SIBLING FIX1' in fat
print('PASS R22 FAT16 MDX/PDX companion lookup, selected-track isolation, PSRAM-only PDX (static contract)')
