"""Build the sprites of Samus's death from the versioned drawings of the original.

The armour comes whole and its pieces in five drawings, each cut to the same cell with her body at the centre.
"""
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
EFFECTS = ROOT / 'res/images/samus-original-sgdk/effects'
OUT = ROOT / 'res/images/death'
CELL = 72, 88
TOP = 10  # First row of the cells in the sheet.
# Centre of her body in each drawing of the sheet and the columns that belong to it.
PIECES = ((18, 8, 28), (63, 48, 79), (115, 96, 134), (179, 143, 215), (260, 224, 296))


def save(name, pixels, palette):
    OUT.mkdir(parents=True, exist_ok=True)
    image = Image.fromarray(pixels)
    image.putpalette(palette)
    image.save(OUT / name, optimize=True)
    print(name, image.size)


if __name__ == '__main__':
    body = Image.open(EFFECTS / 'samus_fx_death_intro_02.png')
    sheet = Image.open(EFFECTS / 'samus_fx_death_shattering_suit.png')
    source = np.array(sheet)
    pieces = np.zeros((CELL[1], CELL[0] * len(PIECES)), np.uint8)
    drawn = 0
    for k, (centre, left, right) in enumerate(PIECES):
        first = max(left, centre - CELL[0] // 2)
        part = source[TOP:TOP + CELL[1], first:min(right + 1, centre + CELL[0] // 2)]
        at = k * CELL[0] + CELL[0] // 2 + first - centre
        pieces[:part.shape[0], at:at + part.shape[1]] = part
        drawn += np.count_nonzero(part)
    print('pixels left out of the cells:', np.count_nonzero(source) - drawn)
    save('body.png', np.array(body), body.getpalette()[:48])
    save('pieces.png', pieces, sheet.getpalette()[:48])
