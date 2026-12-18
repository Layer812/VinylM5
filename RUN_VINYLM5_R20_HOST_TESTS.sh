#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R19_HOST_TESTS.sh
CXX="${CXX:-g++}"
"$CXX" -std=c++11 -O2 -Wall -Wextra -Werror -DVINYLM5_FM_ENABLE=1 -Iinclude tests/test_r20_chips.cpp -o /tmp/vinyl_r20_chips
/tmp/vinyl_r20_chips
