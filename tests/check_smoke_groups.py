"""Keep development selections and the complete BlastEm suite in sync with the ROM."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import smoke_test as smoke

source = (ROOT / 'tests/rom_smoke.c').read_text(encoding='utf-8')
groups = re.findall(r'\b(MM_SMOKE_\w+)\s*=\s*(\d+)', source)
values = [int(value) for _, value in groups]
assert len(values) == len(set(values))
assert set(values) == set(smoke.PARTS)
assert all(f'part({name})' in source for name, _ in groups)
assert len(set(smoke.LONGEST)) == len(smoke.LONGEST)
assert set(smoke.LONGEST + smoke.SCENE_PARTS) <= smoke.PARTS.keys()
for i in range(4):
    assert sum(f'RANDOM_{i}_' in labels for labels in smoke.PARTS.values()) == 1
for i in range(32):
    assert sum(f'PROFILE_{i}_' in labels for labels in smoke.PARTS.values()) == 1

assert smoke.affected([]) == set(values)
assert smoke.affected(['src/title.c', 'inc/game.h']) == set(values)
assert smoke.affected(['src/title.c']) == {131072}
assert smoke.affected(['src/title.c', 'src/core/torizo.c']) == {131072, 65536, 8192, 262144}
assert smoke.affected(['src/core/save.c']) >= {128, 131072}
assert smoke.affected(['src/water.c']) >= {64, 4096}
assert smoke.worker_count(1) == 1
print(f'PASS smoke selection: {len(groups)} groups, 32 profiles and 4 random runs')
