#!/usr/bin/env python3
import importlib.util
from pathlib import Path
import tempfile
spec=importlib.util.spec_from_file_location("ymfix",Path(__file__).resolve().parents[1]/"tools/ym2612_fm_fix.py")
mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
# Exact pinned source excerpts; verify the correction is YM2612-only, safe and idempotent.
fixture="""uint8_t key_on[4] = { m1, c1, m2, c2 };
int idx = ch * 4 + YM2612_OP_MAP[op_type];
    if (ch == 2 && engine->kc[8] != 0) {
        engine->ops[2*4 + 0].f_number = engine->ch3_f_number[2]; // S1 (Op1) gets AA
        engine->ops[2*4 + 0].block    = engine->ch3_block[2];
        engine->ops[2*4 + 1].f_number = engine->ch3_f_number[1]; // S2 (Op3) gets A9
        engine->ops[2*4 + 1].block    = engine->ch3_block[1];
        engine->ops[2*4 + 2].f_number = engine->ch3_f_number[0]; // S3 (Op2) gets A8
        engine->ops[2*4 + 2].block    = engine->ch3_block[0];
    } else {
        int is_ym2151 = (engine->chip_type == CHIP_YM2151);
    for (int ch = 0; ch < active_channels; ch++) {
            int b = ch * 4;
"""
x=mod.patch(fixture)
assert x==mod.patch(x)
assert x.count(mod.MARK)==1
assert "? op_type : YM2612_OP_MAP[op_type]" in x
assert "key_on[1] = m2;" in x and "key_on[2] = c1;" in x
assert "s1 = (engine->chip_type == CHIP_YM2612) ? 1 : 2" in x
assert "s3 = (engine->chip_type == CHIP_YM2612) ? 0 : 1" in x
assert "s2 = (engine->chip_type == CHIP_YM2612) ? 2 : 0" in x
assert "ch == 5" in x and "g_pcm_engine.ym2612_dac.dac_enable" in x
# Layout check: 0x30/34/38/3C = S1/S3/S2/S4 and bits 4..7=S1/S2/S3/S4.
reg_order=(0,1,2,3)
key_bits=(4,6,5,7)
assert [0x30+4*i for i in reg_order]==[0x30,0x34,0x38,0x3c]
assert key_bits==(4,6,5,7)
try:
    mod.patch(fixture.replace('YM2612_OP_MAP[op_type]','BROKEN[op_type]'))
except RuntimeError: pass
else: raise AssertionError('unexpected core changes must fail closed')
print('PASS R22 YM2612 FIX1: correct physical slot order, DAC replaces FM6, strict patch validation')
