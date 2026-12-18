#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R20_HOST_TESTS.sh
CXX="${CXX:-g++}"
"$CXX" -std=c++11 -O2 -Wall -Wextra -Werror -DVINYLM5_FM_ENABLE=1 -Iinclude tests/test_r21_pcm.cpp -o /tmp/vinyl_r21_pcm
/tmp/vinyl_r21_pcm
"$CXX" -std=c++11 -O2 -Wall -Wextra -Werror -Iinclude tests/test_r21_oki.cpp src/vgm_oki6295.cpp -o /tmp/vinyl_r21_oki
/tmp/vinyl_r21_oki
"$CXX" -std=c++11 -O2 -Wall -Wextra -Werror -Itests/r21_fm_stub -Iinclude tests/test_r21_opn_routes.cpp src/vgm_fm.cpp -o /tmp/vinyl_r21_opn
/tmp/vinyl_r21_opn
