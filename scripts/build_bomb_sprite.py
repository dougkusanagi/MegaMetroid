"""Builds res/images/player/bomb.png (4 fuse frames, 8x8) and bomb_blast.png (5 blast frames, 32x32).

Sources: the original bomb and explosion strips in res/images/weapons-original-sgdk, remapped to the
nearest colors of the Samus suit palette (PAL2): PAL3 belongs to the shot on screen. The blast strip was
told apart by its shape and size, not checked in the game.
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'res/images/weapons-original-sgdk'
BLUE = (0, 136, 255)  # Background of the source sheets.
SHEETS = [('bomb.png', 'weapons_bomb.png', (0, 0, 32, 8)), ('bomb_blast.png', 'weapons_impact_r03.png', (96, 0, 256, 32))]


def build(name, box):
    suit = Image.open(ROOT / 'res/images/samus-original-sgdk/palettes/pal_samus_power_suit.png')
    colors = np.array(suit.getpalette()[:48], float).reshape(16, 3)
    rgb = np.array(Image.open(SOURCE / name).convert('RGB').crop(box))
    distance = (((rgb[:, :, None, :] - colors[None, None, 1:]) * [0.5, 0.75, 0.35]) ** 2).sum(axis=3)
    image = Image.fromarray(((distance.argmin(axis=2) + 1) * ~np.all(rgb == BLUE, axis=2)).astype(np.uint8), 'P')
    image.putpalette([int(v) for v in colors.flatten()] + [0] * 720)
    return image


if __name__ == '__main__':
    for target, name, box in SHEETS:
        image, path = build(name, box), ROOT / 'res/images/player' / target
        if '--check' in sys.argv:
            assert np.array_equal(np.array(Image.open(path)), np.array(image)), f'{target} is out of date'
        else:
            image.save(path)
    if '--check' in sys.argv:
        print('PASS bomb art matches its original strips')
