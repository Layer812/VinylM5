#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R21_WDT_FIX1_HOST_TESTS.sh
${CXX:-g++} -std=c++11 -O2 -Wall -Wextra -Werror -DVINYLM5_FM_ENABLE=1 -Iinclude tests/test_r21_msm95.cpp -o /tmp/vinyl_r21_msm95
/tmp/vinyl_r21_msm95
