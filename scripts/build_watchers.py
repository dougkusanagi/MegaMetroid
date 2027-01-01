"""The stone faces and the eye of Brinstar, from the drawings of the original (scripts/extract_original_art.py).

The faces and the eye are in PAL0, the one of the rock. Over them go the glow of the faces, in the reds of the suit (PAL2), and
the pupil, in PAL1.

The VDP cannot add yellow. Seven entries of PAL1, borrowed from the off-screen doors and platform,
hold the lit colors. The eye never moves and the lower corridor locks the camera at y=512. Store
the silhouette of each direction and the horizontal phases of the repeating cave separately.

  python scripts/build_watchers.py          write the face and eye sheets and eye_beam.bin
  python scripts/build_watchers.py --check  verify the generated files
"""
from functools import lru_cache
from struct import pack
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
BEAM_FIRST, BEAM_LAST = 40, 130  # Directions Samus can be in, 256 a turn: 0 is up, clockwise.
BEAM_CELL, BEAM_AT = (256, 192), (16, 40)  # Size, and the eye in it. The status bar hides what is above.
BEAM_START, BEAM_END, BEAM_HALF = 9, 240, 4  # Distances from the eye, and half of its opening, as in the original.
CAMERA_Y = 512
LIT_ROCK = {0: 3, 1: 3, 11: 7, 10: 8, 9: 11, 7: 12, 6: 13, 5: 14, 13: 14}  # PAL0 entry -> the lit one, in PAL1.
LIT_CAVE = {1: 3, 4: 7, 2: 8, 5: 11}  # And from the PAL1 of the background.
BROKEN = [(1216, 704)]  # Blocks she may have broken stay out of the light.

def take(pixels, table):
    lut = np.zeros(256, np.uint8)
    for source, slot in table.items():
        lut[source] = slot
    return lut[pixels]


def rectangles(used):
    """Cover the cone with up to 16 SGDK pieces. Try horizontal and vertical bands of 1 to 4 tiles."""
    def bands(grid):
        rows = [np.flatnonzero(row) for row in grid]

        @lru_cache(None)
        def best(y, left):
            if y == len(rows):
                return 0, []
            if not len(rows[y]):
                return best(y + 1, left)
            result = 10000, []
            for height in range(1, min(4, len(rows) - y) + 1):
                columns = np.concatenate(rows[y:y + height])
                start, end = int(columns.min()), int(columns.max()) + 1
                pieces = [(x, y, min(4, end - x), height) for x in range(start, end, 4)]
                if len(pieces) > left:
                    break
                cost, rest = best(y + height, left - len(pieces))
                cost += height * (end - start)
                if cost < result[0]:
                    result = cost, pieces + rest
            return result
        return best(0, 16)

    across, horizontal = bands(used)
    down, vertical = bands(used.T)
    assert min(across, down) <= 153
    return horizontal if across <= down else [(y, x, h, w) for x, y, w, h in vertical]


def packed(pixels):
    return ((pixels[:, ::2] << 4) | pixels[:, 1::2]).tobytes()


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
    assert set(np.unique(front[inside])) <= set(LIT_ROCK) and set(np.unique(cave)) <= set(LIT_CAVE)
    lit = take(front, LIT_ROCK)
    background = take(cave[(y[:, :1] - CAMERA_Y // 4) % 256, np.arange(264) % 256], LIT_CAVE)
    # Each distinct pair of adjacent tiles supplies eight 32-byte tiles. Double the rows for wrapping.
    strips, rows = {}, bytearray()
    for j in range(0, 192, 8):
        row = bytearray()
        for i in range(0, 256, 8):
            phases = b''.join(packed(background[j:j+8, i+k:i+k+8]) for k in range(8))
            row.append(strips.setdefault(phases, len(strips)))
        rows.extend(row * 2)

    # A four-row mask fits in 16 bytes. Most halves recur at different angles.
    masks, stones = {}, {bytes(32): 0}
    offsets, frames = [], bytearray()
    spans = bytearray()
    # The actor moves in front of the breakable block. Only the room layer needs that hole.
    actor = (distance >= BEAM_START) & (distance < BEAM_END)
    for direction in range(BEAM_FIRST, BEAM_LAST + 1):
        cone = inside & (abs(angle - direction) <= BEAM_HALF)
        hit = actor & (abs(angle - direction) <= BEAM_HALF)
        ys = np.flatnonzero(hit.any(1))
        first, last = int(ys[0]), int(ys[-1])
        bounds = np.column_stack((hit.argmax(1), 255 - hit[:, ::-1].argmax(1)))
        assert np.array_equal(hit.sum(1)[ys], (bounds[:, 1]-bounds[:, 0]+1)[ys])
        assert len(ys) == last-first+1
        span = len(spans)
        spans.extend(bytes((first, last)) + (bounds[first:last+1] * 4).astype('>u2').tobytes())
        pieces = rectangles(cone.reshape(24, 8, 32, 8).any((1, 3)))
        layout, commands = bytearray(), bytearray()
        count = 0
        for tx, ty, w, h in pieces:
            layout.extend((ty*8, 192-(ty+h)*8, (w-1)*4+h-1, tx*8, 256-(tx+w)*8, w*h))
            count += w*h
            for col in range(tx, tx+w):  # VDP sprites use column-major tile order.
                for row in range(ty, ty+h):
                    tile = np.s_[row*8:row*8+8, col*8:col*8+8]
                    visible = cone[tile]
                    stone = visible & (front[tile] != 0)
                    sky = visible & ~stone
                    if not visible.any():
                        commands.extend(pack('>h', -1))
                        continue
                    clip = 0
                    if not visible.all():
                        mask = packed(visible.astype(np.uint8) * 15)
                        clip = masks.setdefault(mask[:16], (len(masks)+1)*16)
                        bottom = masks.setdefault(mask[16:], (len(masks)+1)*16)
                    if stone.any():
                        pixels = packed(np.where(front[tile], lit[tile], 0))
                        if sky.any():
                            pixels += packed(np.where(front[tile], 0, 15).astype(np.uint8))
                        index = stones.setdefault(pixels, sum(map(len, stones)))
                    if not sky.any():
                        commands.extend(pack('>hH', -index, clip))
                    else:
                        pos = row*64 + col
                        if stone.any():
                            commands.extend(pack('>HhH', pos | 0x4000, ~clip, index))
                        elif clip:
                            commands.extend(pack('>HH', pos | 0x4000, clip))
                        else:
                            commands.extend(pack('>H', pos))
                    if clip:
                        commands.extend(pack('>H', bottom))
        # Balance the transfers so a small last chunk doesn't leave the others unnecessarily expensive.
        transfers = (count + 38) // 39
        chunk = (count + transfers - 1) // transfers
        assert transfers <= 4 and count <= 153
        # Tile count, chunk, SGDK AnimationFrame (manual upload, no collision), then one command per tile.
        offsets.append(len(frames))
        frames.extend(pack('>HBBB9x', span, count, chunk, len(pieces)) + layout + commands)
    sections = (rows, b''.join(strips), b''.join(stones), bytes(16) + b''.join(masks), frames, spans)
    starts = np.cumsum([4*len(sections) + 2*len(offsets)] + list(map(len, sections[:-1])))
    # Translate two pixels per lookup, preserving transparency and detail in the suit.
    light = [0, 12, 2, 11, 4, 8, 6, 6, 7, 2, 2, 10, 2, 5, 10, 12]
    spans.extend(bytes((light[b >> 4] << 4) | light[b & 15] for b in range(256)))
    for i in range(-512, 512):
        spans.extend(pack('>I', 0xffffffff >> (4 * max(0, min(8, i)))))
    return pack('>6I', *starts) + pack(f'>{len(offsets)}H', *offsets) + b''.join(sections)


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
            'eye': (np.where(eye > 0, ball, take(base, STONE)), rock), 'eye_pupil': (take(eye, PUPIL), cave)}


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
    path = ENEMIES / 'eye_beam.bin'
    data = beam()
    if '--check' in sys.argv:
        if path.read_bytes() != data:
            sys.exit('eye_beam.bin is out of date; run scripts/build_watchers.py')
    else:
        path.write_bytes(data)
    print('PASS faces and eye match the original drawings' if '--check' in sys.argv else 'wrote the faces, the eye and its light')
