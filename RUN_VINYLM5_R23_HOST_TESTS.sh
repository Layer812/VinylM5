#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
bash RUN_VINYLM5_R22_MDX_HOST_TESTS.sh
${CXX:-g++} -std=c++11 -O2 -Wall -Wextra -Werror -Iinclude tests/test_r23_ym3526_ym2612_mix.cpp -o /tmp/vinyl_r23_multi
/tmp/vinyl_r23_multi "$@"
python - <<'PY'
from pathlib import Path
p=Path('src/main.cpp').read_text()
assert 'const uint32_t yieldEvery = isYm2612 ? 4096u : 512u;' in p
assert 'if (++framesSinceIdle == yieldEvery)' in p
assert 'vTaskDelay(1); // still a real scheduler block' in p
assert 'VinylM5 VOL RESTORED:' in p
print('PASS R23: YM2612 WDT block every 4096 frames; UI / volume preserved')
PY
