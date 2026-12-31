"""The stone faces and the eye of Brinstar, from the drawings of the original (scripts/extract_original_art.py).

The faces and the eye are in PAL0, the one of the rock. Over them go the glow of the faces, in the reds of the suit (PAL2), and
the pupil, in PAL1. The original adds the light of the eye to the picture: here it is a cone of dots, thinner towards its end, in
an entry of PAL1 whose color the game changes. It is drawn for a quarter of a turn, from up to right; mirrors do the rest.

  python scripts/build_watchers.py          write res/images/enemies/{face,face_glow,eye,eye_pupil,eye_beam}.png
  python scripts/build_watchers.py --check  fail if any of them is out of date
"""
import sys

import numpy as np
from PIL import Image

from build_cave_art import BLUE_CAVE, ENEMIES, ORIGINAL, ROOT, palette

ROCK = ROOT / 'res/images/maps/crateria/fg-9E9F.png'
SUIT = ROOT / 'res/images/samus-original-sgdk/palettes/pal_samus_power_suit.png'
STONE = {1: 5, 2: 6, 3: 10, 4: 11, 5: 5, 6: 6, 7: 7, 8: 9}  # Original entry -> PAL0.
FACE = {**STONE, 9: 9, 10: 10, 11: 11, 12: 1}
PUPIL = {8: 9, 9: 6, 10: 10, 11: 9, 12: 4}  # PAL1.
# The four steps of the glow: PAL2 entries of the original's 9 to 12. The power suit and the Varia agree on these reds.
GLOW = [(9, 14, 15, 15), (9, 14, 14, 15), (9, 9, 14, 15), (2, 9, 9, 14)]
BEAM_COLOR = 7
BEAM_STEPS, BEAM_STEP = 33, 2  # Drawings from up to right, and angle between them, of 256 a turn.
BEAM_SIZE, BEAM_X, BEAM_Y = 176, 16, 160  # Cell, and the eye in it.
BEAM_START, BEAM_END, BEAM_HALF = 9, 158, 4  # Distances from the eye, and half of its opening, as in the original.
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]])


def take(pixels, table):
    lut = np.zeros(256, np.uint8)
    for source, slot in table.items():
        lut[source] = slot
    return lut[pixels]


def beam():
    y, x = np.mgrid[:BEAM_SIZE, :BEAM_SIZE]
    dots = BAYER[y % 4, x % 4] / 16
    dx, dy = x + 0.5 - BEAM_X, BEAM_Y - y - 0.5
    distance, angle = np.hypot(dx, dy), np.arctan2(dx, dy) * 128 / np.pi  # From up, clockwise.
    density = np.where(distance < 96, 0.5, 0.5 - 0.3 * (distance - 96) / (BEAM_END - 96))
    lit = (distance >= BEAM_START) & (distance < BEAM_END) & (dots < density)
    return np.concatenate([np.where(lit & (abs(angle - i * BEAM_STEP) <= BEAM_HALF), BEAM_COLOR, 0) for i in range(BEAM_STEPS)], 1)


def sheets():
    face, eye = np.array(Image.open(ORIGINAL / 'face.png')), np.array(Image.open(ORIGINAL / 'eye.png'))
    base = np.tile(np.array(Image.open(ORIGINAL / 'eye_base.png')), (1, eye.shape[1] // 24))
    assert set(np.unique(face)) <= {0, *FACE} and set(np.unique(eye)) | set(np.unique(base)) <= {0, *STONE, *PUPIL}
    rock, suit = Image.open(ROCK).getpalette()[:48], Image.open(SUIT).getpalette()[:48]
    cave = palette(BLUE_CAVE)[:48]
    # A row for each way the face looks, a frame for each step.
    glow = np.concatenate([np.concatenate([take(face[:, k * 16:k * 16 + 16], dict(zip(range(9, 13), step))) for step in GLOW], 1)
                           for k in range(3)])
    ball = take(eye, STONE)
    return {'face': (take(face, FACE), rock), 'face_glow': (glow, suit),
            'eye': (np.where(eye > 0, ball, take(base, STONE)), rock), 'eye_pupil': (take(eye, PUPIL), cave), 'eye_beam': (beam(), cave)}


if __name__ == '__main__':
    for name, (pixels, colors) in sheets().items():
        path = ENEMIES / f'{name}.png'
        if '--check' in sys.argv:
            old = Image.open(path)
            if not np.array_equal(np.array(old), pixels) or old.getpalette()[:48] != colors:
                sys.exit(f'{path.name} is out of date; run scripts/build_watchers.py')
        else:
            image = Image.fromarray(pixels.astype(np.uint8), 'P')
            image.putpalette(colors + [0] * 720)
            image.save(path, transparency=0)
    print('PASS faces and eye match the original drawings' if '--check' in sys.argv else 'wrote the faces, the eye and its light')
