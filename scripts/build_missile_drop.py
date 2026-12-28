#!/usr/bin/env python3
"""Draw the missile pickup, the port's own, into the third row of the drops sheet.

Four drawings of one shape, all in the suit palette (PAL2): only a light that goes down the body changes, so the
pickup does not jump between palettes. Run from the project root: python scripts/build_missile_drop.py [--check]
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

SHEET = Path(__file__).resolve().parents[1] / 'res/images/objects/drops.png'
ROW, CELL = 32, 16
# . clear, o outline, r and d red and dark red, w cream, g gray, s dark gray; b is the body, lit row by row.
SHAPE = """
................
.......oo.......
......orro......
.....orrddo.....
.....orrddo.....
.....owwgso.....
.....obbgso.....
.....obbgso.....
.....obbgso.....
.....obbgso.....
....oobbgsoo....
...oroobgoodo...
...orrooooddo...
...oroyyyyodo...
....o.oyyo.o....
.......oo.......
""".split()
COLORS = {'.': 0, 'o': 3, 'r': 9, 'd': 14, 'w': 6, 'g': 8, 's': 5, 'b': 7, 'y': 10}
LIGHT = (None, (5, 6, 7), (7, 8, 9), (9, 10, 11))  # Rows of the body lit in each drawing.


def frames():
    base = np.array([[COLORS[c] for c in line] for line in SHAPE], np.uint8)
    out = []
    for rows in LIGHT:
        art = base.copy()
        for y in rows or ():
            line = np.array(list(SHAPE[y]))
            art[y][np.isin(line, ('b', 'w', 'g'))] = 6
            art[y][line == 's'] = 7
        flame = {0: 10, 1: 2, 2: 10, 3: 2}[len(out)]
        art[np.array([list(line) for line in SHAPE]) == 'y'] = flame
        out.append(art)
    return np.hstack(out)


def paint(sheet):
    """The same sheet, with the row of the missiles redrawn."""
    pixels = np.array(sheet)
    pixels[ROW:ROW + CELL, :CELL * len(LIGHT)] = frames()
    result = Image.fromarray(pixels, 'P')
    result.putpalette(sheet.getpalette())
    return result


if __name__ == '__main__':
    current = Image.open(SHEET)
    drawn = paint(current)
    if '--check' in sys.argv:
        assert np.array_equal(np.array(current), np.array(drawn)), 'Run scripts/build_missile_drop.py'
        print('PASS missile pickup: four drawings, one shape')
    else:
        info = {'transparency': current.info['transparency']} if 'transparency' in current.info else {}
        drawn.save(SHEET, **info)
