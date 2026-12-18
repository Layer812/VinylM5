#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Install the existing R17 BIN safely; rebuild only if the device map differs."""
from __future__ import annotations
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys

from flash_verified_single import read_csv_partitions, VerifyError, need

ROOT = Path(__file__).resolve().parent.parent
FLASH_HELPER = ROOT / 'tools' / 'flash_detected.py'
PLATFORMIO = ROOT / 'platformio.ini'
BIN = ROOT / '.pio' / 'build' / 'vinylm5_vgm_work' / 'firmware.bin'
STATE = ROOT / '.vinylm5_device_probed.json'


def command(argv):
    env = os.environ.copy()
    env['PYTHONIOENCODING'] = 'utf-8'
    env['PYTHONUTF8'] = '1'
    result = subprocess.run([str(x) for x in argv], cwd=ROOT, env=env, check=False)
    if result.returncode != 0:
        raise VerifyError(f'Command failed with exit {result.returncode}; APP write not authorized by this wrapper')


def project_csv():
    content = PLATFORMIO.read_text(encoding='utf-8')
    matches = list(re.finditer(r'(?m)^([ \t]*board_build\.partitions[ \t]*=[ \t]*)([^\s;#]+)([^\r\n]*)$', content))
    need(len(matches) == 1, 'Expected exactly one board_build.partitions entry')
    m = matches[0]
    filename = m.group(2)
    need(filename in ('partitions.csv', 'partitions_device_generated.csv'),
         f'Unsupported partition CSV setting: {filename}')
    return content, m, ROOT / filename


def binary_current(csv_file: Path) -> bool:
    if not BIN.is_file() or BIN.stat().st_size < 64:
        return False
    # A rebuilt BIN is required if a source, header, build setting, or relevant
    # partition CSV is newer than it. The probe's regenerated CSV is excluded
    # if it does not affect the active project input.
    paths = [PLATFORMIO, csv_file]
    for folder in ('src', 'include', 'lib'):
        base = ROOT / folder
        if base.is_dir():
            paths += [p for p in base.rglob('*')
                      if p.is_file() and p.suffix.lower() in ('.c', '.cpp', '.h', '.hpp', '.cc')]
    build_time = BIN.stat().st_mtime
    return all(p.is_file() and p.stat().st_mtime <= build_time for p in paths)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port', default='COM14')
    ap.add_argument('--python', default=sys.executable)
    ap.add_argument('--pio', required=True)
    args = ap.parse_args()
    need(re.fullmatch(r'COM[1-9][0-9]*', args.port, flags=re.I), 'Invalid serial port')
    need(FLASH_HELPER.is_file(), 'Verified APP-only helper is missing')
    need(PLATFORMIO.is_file(), 'PlatformIO project is missing')

    # Read the physical device first. It checks chip identity, Flash size,
    # partition MD5, OTA boot selection, and active APP header read-only.
    command([args.python, FLASH_HELPER, '--python', args.python,
             '--port', args.port, '--probe'])
    need(STATE.is_file(), 'Device probe state missing')
    state = json.loads(STATE.read_text(encoding='utf-8'))
    live = sorted(tuple(part) for part in state['parts'])
    need(len(live) >= 2, 'Invalid probed partition list')
    conf, match, csv_path = project_csv()
    need(csv_path.is_file(), f'Configured partition CSV missing: {csv_path.name}')
    project = sorted(read_csv_partitions(csv_path))
    changed = project != live
    if changed:
        # Switch only the build input. Never write a partition table or otadata.
        print('DEVICE LAYOUT DIFFERS: use device-generated CSV for APP compilation', flush=True)
        if csv_path.name != 'partitions_device_generated.csv':
            conf = conf[:match.start(2)] + 'partitions_device_generated.csv' + conf[match.end(2):]
            PLATFORMIO.write_text(conf, encoding='utf-8')
        need(sorted(read_csv_partitions(ROOT / 'partitions_device_generated.csv')) == live,
             'Generated build layout does not match physical partition map')

    # Do not force another 2-minute build if the previously compiled R17
    # firmware already matches unchanged sources and the actual layout.
    _, _, selected_csv = project_csv()
    should_build = changed or not binary_current(selected_csv)
    if should_build:
        print('APP BUILD: required for the live layout or changed source', flush=True)
        command([args.pio, 'run', '-e', 'vinylm5_vgm_work'])
    else:
        print('APP BUILD: existing R17 firmware.bin reused; no rebuild', flush=True)
    need(BIN.is_file(), 'No firmware.bin available; no APP write')

    # Original R16 verified writer repeats the physical probe (MAC,
    # partition hash and boot slot), validates ESP32-S3 image/size, and
    # writes exactly that confirmed running APP partition.
    print('APP ONLY: verifying device again before write', flush=True)
    command([args.python, FLASH_HELPER, '--python', args.python,
             '--port', args.port, '--firmware', BIN, '--flash'])
    print('APP ONLY: write command completed. Firmware playback still requires device test.', flush=True)


if __name__ == '__main__':
    try:
        main()
    except (VerifyError, OSError, ValueError, KeyError, json.JSONDecodeError) as exc:
        print(f'ABORT: {exc}', file=sys.stderr)
        raise SystemExit(1)
