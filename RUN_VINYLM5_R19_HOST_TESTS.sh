#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R17_HOST_TESTS.sh
CXX="${CXX:-g++}"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude tests/test_r19_multichip.cpp -o /tmp/vinyl_r19_multichip
/tmp/vinyl_r19_multichip
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude -Itests/host_stub src/vgz_source.cpp tests/test_r19_vgz_native.cpp -lz -o /tmp/vinyl_r19_vgz
/tmp/vinyl_r19_vgz examples/VinylM5_SN76489_Demo.vgm examples/VinylM5_SN76489_Demo.vgz
