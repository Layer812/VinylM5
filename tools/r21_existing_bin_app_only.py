#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Flash the *already compiled* R21 application into the currently selected OTA APP.

Never builds, erases other partitions, changes OTA selection, or assumes a fixed APP offset.
Requires current device identity and partition read-only verification before a write.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

from flash_verified_single import VerifyError, need, check_firmware

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / '.pio' / 'build' / 'vinylm5_vgm_work' / 'firmware.bin'
HELPER = ROOT / 'tools' / 'flash_detected.py'
STATE = ROOT / '.vinylm5_device_probed.json'
SOURCE_MARKER = b'VinylM5 R21 VGM: source='
# Per-device identity is supplied locally and is NEVER committed.
EXPECTED_MAC = os.environ.get('VINYLM5_EXPECTED_MAC', '').strip().lower()


def run_checked(argv):
    result = subprocess.run([str(v) for v in argv], cwd=ROOT, check=False)
    need(result.returncode == 0,
         f'Command failed (exit {result.returncode}); nothing further will be written')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--port', default='COM16')
    ap.add_argument('--python', default=sys.executable)
    args = ap.parse_args()
    need(re.fullmatch(r'COM[1-9][0-9]*', args.port, re.I) is not None,
         'Port must be COM + number')
    need(HELPER.is_file(), 'Missing checked APP-only updater; STOP')
    need(BIN.is_file(), f'R21 built firmware not found: {BIN}. Run the existing R21 BUILD ONLY first.')
    need(BIN.stat().st_size > 65536, 'R21 firmware is unexpectedly small')

    # R19/R18/R17 BIN files have been mixed into similarly named work trees in the
    # past. Require a unique, executed R21 VGM runtime log string in the image.
    image = BIN.read_bytes()
    need(SOURCE_MARKER in image,
         'firmware.bin does not contain R21 VGM engine marker; STOP (wrong BIN)')
    need(b'VinylM5 VGZ:' in image,
         'firmware.bin lacks the R21 VGZ path; STOP (wrong BIN)')

    need(b'VinylM5 VOL RESTORED:' in image, 'Persistent volume setting absent; STOP')
    need(b'YM2608 FM+SSG' in image and b'YM2610 FM+SSG' in image,
         'R21 YM2608/YM2610 player code absent from firmware; STOP')

    need(b'MSM6258' in image and b'MSM6295' in image and
         b'SegaPCM' in image and b'Namco C140' in image and b'Namco C352' in image,
         'R21 additional PCM chip path missing from firmware; STOP')

    # A previously compiled, pre-FIX1 BIN could include R21 but not current VGZ
    # source. Fail closed; deliberately do not rebuild or touch source files.
    built_at = BIN.stat().st_mtime
    for source_name in ('src/main.cpp', 'src/vgm_fm.cpp', 'src/vgz_source.cpp',
                        'src/vgz_puff.cpp', 'include/vgm_player.hpp',
                        'include/vgm_fm.hpp', 'include/vgm_dac_bank.hpp',
                        'include/label_volume.hpp', 'src/vgm_pcm.cpp', 'src/vgm_oki6295.cpp',
                        'include/vgm_pcm.hpp', 'include/vgm_pcm_bank.hpp',
                        'include/vgm_oki6295.hpp', 'platformio.ini'):
        source = ROOT / source_name
        need(source.is_file(), f'R21 source missing: {source_name}; STOP')
        need(source.stat().st_mtime <= built_at + 2,
             f'Built firmware predates {source_name}; STOP (not rebuilding automatically)')
    sha = hashlib.sha256(image).hexdigest()
    print(f'PASS R21 BIN marker, VGZ support, source freshness: '
          f'{len(image)} bytes, SHA256={sha}', flush=True)

    # The target's exact layout is read from the chip, never from the build-only
    # project CSV (which describes a legacy, unrelated factory layout).
    print('READ ONLY: verify live APP, partition table, otadata, storage and chip ID',
          flush=True)
    run_checked([args.python, HELPER, '--python', args.python,
                 '--port', args.port, '--probe'])
    need(STATE.is_file(), 'Device probe record not generated; STOP')
    state = json.loads(STATE.read_text(encoding='utf-8'))
    need(re.fullmatch(r'(?:[0-9a-f]{2}:){5}[0-9a-f]{2}', EXPECTED_MAC) is not None,
         'Set VINYLM5_EXPECTED_MAC to the verified target MAC before flashing; STOP')
    need(state.get('mac', '').lower() == EXPECTED_MAC,
         'Connected StopWatch MAC differs from the previously confirmed device; STOP')
    # App/partition type, active slot and storage boundaries were obtained from the
    # physical device by flash_detected.py; do not force a historical OTA layout.
    need(int(state.get('app_capacity', 0)) >= 0x100000 and
         int(state.get('app_offset', 0)) >= 0x10000,
         'Selected live APP is invalid; STOP')
    # Firmware header/segment sizes are independently checked before the
    # writer probes the same target a second time and checks it once more.
    check_firmware(BIN, state['app_offset'], state['app_capacity'])
    print('PASS selected live APP ota_0 @0x20000, 0x300000 bytes; '
          'storage stays untouched', flush=True)
    print('FLASH: APP ONLY, no build, no partition/bootloader/otadata/NVS/data changes',
          flush=True)
    run_checked([args.python, HELPER, '--python', args.python,
                 '--port', args.port, '--firmware', BIN, '--flash'])
    print('PASS: R21 application only written and verified; test screen/audio on device',
          flush=True)


if __name__ == '__main__':
    try:
        main()
    except (VerifyError, OSError, ValueError, KeyError, json.JSONDecodeError) as ex:
        print('STOP: ' + str(ex), file=sys.stderr, flush=True)
        raise SystemExit(1)
