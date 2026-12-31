"""Run the Python checks of the local suite at the same time; they only read the project.

At most half of the logical processors, and never more than six. Prints each failure in full.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
CHECKS = [
    ('scripts/build_original_rooms.py', '--check'),  # The slowest first.
    ('scripts/build_cave_art.py', '--check'),
    ('scripts/build_watchers.py', '--check'),
    ('scripts/build_crateria_west.py', '--check'),
    ('scripts/ceilings.py', '--check'),
    ('scripts/build_torizo.py', '--check'),
    ('scripts/build_menu.py', '--check'),
    ('scripts/build_title.py', '--check'),
    ('scripts/build_opening.py', '--check'),
    ('scripts/build_item_sprite.py', '--check'),
    ('scripts/build_missile_drop.py', '--check'),
    ('scripts/build_bomb_sprite.py', '--check'),
    ('scripts/sm_reference_cache.py', 'check'),
    ('tests/check_rom_size.py',),
    ('tests/check_assets.py',),
    ('tests/check_rooms.py',),
    ('tests/check_world.py',),
    ('tests/check_smoke_groups.py',),
]


def run(check):
    return subprocess.run([sys.executable, *check], cwd=ROOT, capture_output=True, text=True, errors='replace')


if __name__ == '__main__':
    failed = 0
    with ThreadPoolExecutor(min(6, max(2, (os.cpu_count() or 4) // 2))) as pool:
        for check, result in zip(CHECKS, pool.map(run, CHECKS)):
            print(result.stdout, end='')
            if result.returncode:
                failed += 1
                print(f'FAIL {" ".join(check)} ({result.returncode})\n{result.stderr}')
    sys.exit(bool(failed))
