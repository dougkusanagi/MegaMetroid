"""The stone faces and the eye of Brinstar, from the drawings of the original (scripts/extract_original_art.py).

The faces and the eye are in PAL0, the one of the rock. Over them go the glow of the faces, in the reds of the suit (PAL2), and
the pupil, in PAL1.

The original adds yellow to the picture under the light of the eye, which the VDP cannot do. But the eye never moves, so the
light comes ready: for each direction, the pixels of the room inside the cone, in seven entries of PAL1 that hold the seven
colors of that place plus the light. They belong to the doors and the platform, never on screen with it. The background scrolls
at 3/4 of the speed of the room, so it is drawn where it is when Samus stands on the floor at the end of that direction.

  python scripts/build_watchers.py          write res/images/enemies/{face,face_glow,eye,eye_pupil,eye_beam}.png
  python scripts/build_watchers.py --check  fail if any of them is out of date
"""
import sys

import numpy as np
from PIL import Image

from build_cave_art import BLUE_CAVE, ENEMIES, ORIGINAL, ROOT, palette

ROCK, CAVE = ROOT / 'res/images/maps/crateria/fg-9E9F.png', ROOT / 'res/images/maps/crateria/bg-9E9F.png'
SUIT = ROOT / 'res/images/samus-original-sgdk/palettes/pal_samus_power_suit.png'
STONE = {1: 5, 2: 6, 3: 10, 4: 11, 5: 5, 6: 6, 7: 7, 8: 9}  # Original entry -> PAL0.
FACE = {**STONE, 9: 9, 10: 10, 11: 11, 12: 1}
PUPIL = {8: 9, 9: 6, 10: 10, 11: 9, 12: 4}  # PAL1.
# The four steps of the glow: PAL2 entries of the original's 9 to 12. The power suit and the Varia agree on these reds.
GLOW = [(9, 14, 15, 15), (9, 14, 14, 15), (9, 9, 14, 15), (2, 9, 9, 14)]
EYE = 1032, 584  # In the room.
BEAM_FIRST, BEAM_LAST, BEAM_STEP = 40, 130, 2  # Directions Samus can be in, 256 a turn: 0 is up, clockwise.
BEAM_CELL, BEAM_AT = (248, 192), (16, 40)  # Size, and the eye in it. The status bar hides what is above.
BEAM_START, BEAM_END, BEAM_HALF = 9, 240, 4  # Distances from the eye, and half of its opening, as in the original.
STANDING, FARTHEST, CAMERA_Y = 114, 150, 512  # Her centre below the eye, how far she gets, and the view of the room.
LIT_ROCK = {0: 3, 1: 3, 11: 7, 10: 8, 9: 11, 7: 12, 6: 13, 5: 14, 13: 14}  # PAL0 entry -> the lit one, in PAL1.
LIT_CAVE = {1: 3, 4: 7, 2: 8, 5: 11}  # And from the PAL1 of the background.
BROKEN = [(1216, 704)]  # Blocks she may have broken stay out of the light.

def take(pixels, table):
    lut = np.zeros(256, np.uint8)
    for source, slot in table.items():
        lut[source] = slot
    return lut[pixels]


def beam():
    rock, cave = np.array(Image.open(ROCK)), np.array(Image.open(CAVE))
    left, top = EYE[0] - BEAM_AT[0], EYE[1] - BEAM_AT[1]
    y, x = np.mgrid[top:top + BEAM_CELL[1], left:left + BEAM_CELL[0]]
    dx, dy = x + 0.5 - EYE[0], y + 0.5 - EYE[1]
    distance, angle = np.hypot(dx, dy), np.arctan2(dx, -dy) * 128 / np.pi
    inside = (distance >= BEAM_START) & (distance < BEAM_END)
    for u, v in BROKEN:
        inside &= ~((x >= u) & (x < u + 16) & (y >= v) & (y < v + 16))
    front = rock[y, x]
    lit_front = take(front, LIT_ROCK)
    assert set(np.unique(front[inside])) <= set(LIT_ROCK), 'a color of the rock has no lit entry'
    frames = []
    for direction in range(BEAM_FIRST, BEAM_LAST + 1, BEAM_STEP):
        down = -np.cos(direction * np.pi / 128)
        reach = STANDING * np.sin(direction * np.pi / 128) / down if down > 0.01 else FARTHEST
        camera = EYE[0] + round(min(reach, FARTHEST)) - 128
        behind = cave[(y - CAMERA_Y + CAMERA_Y * 3 // 4) % 256, (x - camera + camera * 3 // 4) % 256]
        lit = np.where(front > 0, lit_front, take(behind, LIT_CAVE))
        frames.append(np.where(inside & (abs(angle - direction) <= BEAM_HALF), lit, 0))
    return np.concatenate(frames, 1)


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
