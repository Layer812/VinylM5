#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R21_HOST_TESTS.sh
python3 tests/test_r21_wdt_fix1.py
