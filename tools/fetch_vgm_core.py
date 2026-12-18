#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Install a pinned vgmM5lib source snapshot for the VinylM5 FM build.

This only writes files under lib/vgmM5lib. It does not touch Flash.
"""
from pathlib import Path
import hashlib
import json
import tempfile
import urllib.request
import shutil
import sys

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'lib' / 'vgmM5lib'
COMMIT = 'a0a0f974dec0a6f673646512f2eafa2b5e51e602'
FILES = (
    'library.json',
    'src/fm_engine.c','src/fm_engine.h',
    'src/pcm_engine.c','src/pcm_engine.h',
    'src/psg_engine.c','src/psg_engine.h',
    'src/r31_vgm_bridge.c','src/r31_vgm_bridge.h',
    'src/scc_engine.c','src/scc_engine.h',
    'src/ssg_engine.c','src/ssg_engine.h',
    'src/vgmM5lib.h',
    'src/ym2413_core.c','src/ym2413_core.h',
    'src/ym2413_eg.c','src/ym2413_eg.h',
    'src/ym2413_native.c','src/ym2413_native.h','src/ym2413_tables.h',
)

def fetch():
    manifest = OUT / '.vinyl_vgm_commit'
    if manifest.is_file() and manifest.read_text(encoding='ascii').strip() == COMMIT and all((OUT / x).is_file() and (OUT / x).stat().st_size for x in FILES) and (ROOT/'src/vgz_puff.cpp').is_file():
        print('vgmM5lib: pinned files ready; reuse unchanged core', flush=True)
        return
    base = f'https://raw.githubusercontent.com/Layer812/vgmM5/{COMMIT}/lib/vgmM5lib/'
    with tempfile.TemporaryDirectory(prefix='vinyl_vgm_') as d:
        temp = Path(d)
        for rel in FILES:
            url = base + rel
            req = urllib.request.Request(url, headers={'User-Agent':'VinylM5-R18-vgmM5lib-fetch'})
            try:
                with urllib.request.urlopen(req, timeout=35) as response:
                    data = response.read(1_000_001)
            except Exception as exc:
                raise RuntimeError(f'vgmM5 core download failed at {rel}: {exc}') from exc
            if not data or len(data) > 1_000_000:
                raise RuntimeError(f'Invalid core source size: {rel}')
            path = temp / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
            print(f'  vgmM5lib {rel}: {len(data)} bytes', flush=True)
        try:
            spec = json.loads((temp / 'library.json').read_text(encoding='utf-8'))
            if spec['name'] != 'vgmM5lib':
                raise ValueError('unrecognized library manifest')
        except (KeyError, ValueError) as exc:
            raise RuntimeError('vgmM5lib manifest invalid') from exc
        OUT.mkdir(parents=True, exist_ok=True)
        for rel in FILES:
            dest = OUT / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(temp / rel, dest)
        # The VGM/VGZ inflater is copied byte-for-byte from the same pinned vgmM5 revision.
        puff_url = f'https://raw.githubusercontent.com/Layer812/vgmM5/{COMMIT}/cardputer/src/puff.cpp'
        req = urllib.request.Request(puff_url, headers={'User-Agent':'VinylM5-R19-vgz-puff-fetch'})
        with urllib.request.urlopen(req, timeout=35) as response:
            puff_source = response.read(100_001)
        if not (9000 < len(puff_source) < 100_000) or b'puff_stream' not in puff_source:
            raise RuntimeError('Invalid pinned puff decompressor source')
        (ROOT/'src/vgz_puff.cpp').write_bytes(puff_source)
        manifest.write_text(COMMIT + '\n', encoding='ascii')
        print('PASS: vgmM5lib pinned source installed (no device access)', flush=True)

if __name__ == '__main__':
    try:
        fetch()
    except (RuntimeError, OSError, ValueError) as exc:
        print('STOP: ' + str(exc), file=sys.stderr)
        sys.exit(1)
