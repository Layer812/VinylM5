#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Small YM2612-only corrections to the pinned vgmM5 FM engine.

No Flash operations. Strict pattern matching: refuse changed upstream source.
Other OPN and YM2151 sound chips are left untouched.
"""
from pathlib import Path
import sys

CORE = Path(__file__).resolve().parent.parent / 'lib' / 'vgmM5lib' / 'src' / 'fm_engine.c'
MARK = 'VINYLM5_YM2612_OP_ORDER_FIX1'


def patch(source: str) -> str:
    if source.count(MARK) == 1:
        for expected in ('? op_type : YM2612_OP_MAP[op_type]',
                         'key_on[1] = m2;',
                         's1 = (engine->chip_type == CHIP_YM2612) ? 1 : 2;',
                         'g_pcm_engine.ym2612_dac.dac_enable'):
            if expected not in source:
                raise RuntimeError('Incomplete YM2612 patch; refuse to continue')
        return source
    if MARK in source:
        raise RuntimeError('Unexpected multiple patch markers')

    rules = [
        (
            'uint8_t key_on[4] = { m1, c1, m2, c2 };',
            '''uint8_t key_on[4] = { m1, c1, m2, c2 };
        // YM2612 physical key bits: S1,S2,S3,S4; internal FM order: S1,S3,S2,S4.
        // Keep the preexisting behavior for other OPN chips.
        if (engine->chip_type == CHIP_YM2612) {
            key_on[1] = m2;
            key_on[2] = c1;
        }'''
        ),
        (
            'int idx = ch * 4 + YM2612_OP_MAP[op_type];',
            '''// YM2612 register addresses 30/34/38/3C are S1/S3/S2/S4.
        // Its internal operators run in that same order; do not swap 34 and 38.
        int idx = ch * 4 + ((engine->chip_type == CHIP_YM2612)
                             ? op_type : YM2612_OP_MAP[op_type]);'''
        ),
        (
            '''    if (ch == 2 && engine->kc[8] != 0) {
        engine->ops[2*4 + 0].f_number = engine->ch3_f_number[2]; // S1 (Op1) gets AA
        engine->ops[2*4 + 0].block    = engine->ch3_block[2];
        engine->ops[2*4 + 1].f_number = engine->ch3_f_number[1]; // S2 (Op3) gets A9
        engine->ops[2*4 + 1].block    = engine->ch3_block[1];
        engine->ops[2*4 + 2].f_number = engine->ch3_f_number[0]; // S3 (Op2) gets A8
        engine->ops[2*4 + 2].block    = engine->ch3_block[0];''',
            '''    if (ch == 2 && engine->kc[8] != 0) {
        // YM2612 CH3 special mode physical registers: S1=A9, S3=A8, S2=AA.
        // Other OPN chips retain the legacy mapping to avoid regressions.
        const int s1 = (engine->chip_type == CHIP_YM2612) ? 1 : 2;
        const int s3 = (engine->chip_type == CHIP_YM2612) ? 0 : 1;
        const int s2 = (engine->chip_type == CHIP_YM2612) ? 2 : 0;
        engine->ops[2*4 + 0].f_number = engine->ch3_f_number[s1];
        engine->ops[2*4 + 0].block    = engine->ch3_block[s1];
        engine->ops[2*4 + 1].f_number = engine->ch3_f_number[s3];
        engine->ops[2*4 + 1].block    = engine->ch3_block[s3];
        engine->ops[2*4 + 2].f_number = engine->ch3_f_number[s2];
        engine->ops[2*4 + 2].block    = engine->ch3_block[s2];'''
        ),
        (
            '''    } else {
        int is_ym2151 = (engine->chip_type == CHIP_YM2151);
    for (int ch = 0; ch < active_channels; ch++) {
            int b = ch * 4;''',
            '''    } else {
        int is_ym2151 = (engine->chip_type == CHIP_YM2151);
    for (int ch = 0; ch < active_channels; ch++) {
            // YM2612 register 2B selects DAC *instead of* sixth FM voice.
            if (engine->chip_type == CHIP_YM2612 && ch == 5 &&
                g_pcm_engine.ym2612_dac.dac_enable) continue;
            int b = ch * 4;'''
        ),
    ]
    output = source
    for old, new in rules:
        if output.count(old) != 1:
            raise RuntimeError('Pinned FM source changed; exact patch location not found: ' + old[:70].replace('\n',' '))
        output = output.replace(old, new, 1)
    output = output.replace('uint8_t key_on[4] = { m1, c1, m2, c2 };',
                            'uint8_t key_on[4] = { m1, c1, m2, c2 }; // ' + MARK, 1)
    if output.count(MARK) != 1:
        raise RuntimeError('YM2612 patch verification failed')
    return output


def main():
    if not CORE.is_file():
        raise RuntimeError('Pinned vgmM5lib source not present; run fetch_vgm_core.py first')
    original = CORE.read_text(encoding='utf-8')
    revised = patch(original)
    if revised != original:
        CORE.write_text(revised, encoding='utf-8')
        print('YM2612 FM FIX1: operator slots, key bits, CH3 slots and DAC/CH6 applied')
    else:
        print('YM2612 FM FIX1: already applied; no changes')

if __name__ == '__main__':
    try:
        main()
    except (OSError, RuntimeError, UnicodeError) as e:
        print('STOP: ' + str(e) + '; NO FLASH', file=sys.stderr)
        sys.exit(1)
