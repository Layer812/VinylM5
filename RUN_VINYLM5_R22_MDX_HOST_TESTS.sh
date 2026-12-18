#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R21_FAST_PCM_FIX2_HOST_TESTS.sh
python3 tests/test_r22_mdx_integration.py
python3 tests/test_r22_fat_pdx_companion.py
