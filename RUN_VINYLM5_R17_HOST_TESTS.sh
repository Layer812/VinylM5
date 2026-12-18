#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R16_HOST_TESTS.sh
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude tests/test_vgm_psg.cpp -o /tmp/vinyl_r17_vgm_psg
/tmp/vinyl_r17_vgm_psg

${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude tests/test_vgm_gain.cpp -o /tmp/vinyl_r17_vgm_gain
/tmp/vinyl_r17_vgm_gain
