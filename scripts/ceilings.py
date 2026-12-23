"""Sloped ceilings of the rooms, from the original ROM: the 8x8 tiles that hold a 45 degree diagonal.

scripts/extract_original_art.py writes them, one pixel a tile, to original-ceilings-<node>.png. The scripts that
build the collision of a room call apply(). The Landing Site has no such script: its layer is edited by hand, and
only its ceilings come from here.

  python scripts/ceilings.py          write the ceilings of the Landing Site (rooms/crateria_1.tmj)
  python scripts/ceilings.py --check  fail if they are out of date
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
FALL_RIGHT, FALL_LEFT = 4, 5  # inc/core/world.h: the ceiling comes down to the right, to the left.


def apply(values, node):
    """Puts the diagonals in a rows x columns array of collision values. Each needs rock above and behind it."""
    tiles = np.array(Image.open(ROOT / f'res/images/maps/crateria/original-ceilings-{node}.png'))
    rows = min(len(tiles), len(values))
    for value in (FALL_RIGHT, FALL_LEFT):
        values[:rows][tiles[:rows] == value] = value


def main():
    from build_crateria_west import COLLISION_PATTERN, collision_text
    path = ROOT / 'rooms/crateria_1.tmj'
    source = path.read_text(encoding='utf-8')
    match = COLLISION_PATTERN.search(source)
    values = np.array([[int(v) - 1 for v in line.strip(' ,').split(',')] for line in match[2].splitlines()])
    fixed = np.where(values >= FALL_RIGHT, 0, values)
    apply(fixed, '91F8')
    if '--check' in sys.argv:
        if not np.array_equal(values, fixed):
            sys.exit('crateria_1: the sloped ceilings are out of date; run scripts/ceilings.py')
        print('PASS crateria_1: sloped ceilings match room 91F8 of the original')
    else:
        path.write_text(source[:match.start(2)] + collision_text(fixed) + source[match.end(2):], encoding='utf-8', newline='\n')
        print('wrote crateria_1.tmj: collision values', np.bincount(fixed.flatten(), minlength=6).tolist())


if __name__ == '__main__':
    main()
