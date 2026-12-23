"""Rebuild the art and the collision of Crateria 3 and 4 (rooms 92B3 and 92FD) from the saved Crateria map.

Each room is a region of res/images/referencias-spriters-resource/139029-crateria-map.png. The map is five
screens left of the room coordinates of rooms/world.json and its 16 px block grid starts at (6, 1): a crop
that ignores that offset still looks right, but no block repeats on the 8x8 tile grid (873 tiles instead of
about 250) and the art sits 6 px right of its collision.

Art: the original terrain pixels, reduced to the 3-bit colors of the VDP and to PAL0 slots that avoid the
HUD's. Sky and cave air stay transparent, so the background plane shows through. Metal takes the nearest color
of the palette, except inside a door's footprint, which the door sprites draw.

Collision (the "collision" layer of rooms/crateria_N.tmj), from the same pixels:
  solid          half or more of the 8x8 tile is terrain, where grass counts only in a 16 px block
                 that is at least 60% filled (the platforms); lone 8 px bumps and notches in a
                 floor or ceiling are smoothed away
  ramp           the open tile at the foot of every 1-tile floor step: the 45 degree triangle
                 of mm_rect_blocked, so Samus walks up (walking climbs 1 px per px; any 8 px
                 step would stop her). Steps of 2+ tiles stay walls
  ceiling        the diagonals of the original ROM (scripts/ceilings.py)
  open           everything else, and every tile inside a door's footprint

  python scripts/build_crateria_west.py          write the PNGs and the collision layers
  python scripts/build_crateria_west.py --check  fail if any of them is out of date
"""
from pathlib import Path
import json
import re
import sys

import numpy as np
from PIL import Image

import ceilings

ROOT = Path(__file__).resolve().parents[1]
MAP = ROOT / 'res/images/referencias-spriters-resource/139029-crateria-map.png'
ART = ROOT / 'res/images/maps/crateria'
GRID = 6, 1  # Where the map's block grid starts.
# Room: map corner in whole screens (before GRID), size, art file, node.
ROOMS = {'crateria_3': ((3328, 512), (1280, 256), 'crateria_west_foreground.png', '92B3'),
         'crateria_4': ((3328, 1024), (1280, 1296), 'crateria_west_lower_foreground.png', '92FD')}
# PAL0 of both rooms. 1, 2, 3, 4, 8 and 13 belong to the HUD (scripts/hud_palette.py).
PALETTE = [(0, 0, 0), (0, 0, 0), (32, 32, 128), (224, 224, 224), (224, 32, 160), (96, 96, 96), (0, 32, 32),
           (32, 32, 32), (96, 64, 96), (32, 32, 64), (32, 64, 0), (96, 64, 64), (64, 64, 64), (160, 128, 160),
           (64, 96, 32), (160, 160, 160)]
TILE = 8
# Original terrain color -> VDP color. Slot 1 of PAL0 is the HUD's black: the same color.
TERRAIN = {
    (0, 8, 8): (0, 0, 0),
    (8, 32, 24): (0, 32, 32), (24, 40, 24): (0, 32, 32),
    (40, 48, 80): (32, 32, 64), (48, 64, 24): (32, 64, 0),
    (72, 64, 88): (64, 64, 64), (72, 96, 56): (64, 96, 32),
    (112, 64, 88): (96, 64, 64),
}
SKY = [(53, 133, 186), (2, 74, 122)]
# The saved map draws each blue door cap a few pixels wider than the 32 px footprint of the door.
# Those pixels are never rock: they stay open, so the cap does not wall off the doorway.
DOOR_CAP = [(56, 112, 224), (144, 168, 224), (24, 64, 152)]
# Grass and moss: decoration drawn over the rock, never solid.
GRASS = [(48, 64, 24), (72, 96, 56)]
SOLID, OPEN, RISE_RIGHT, RISE_LEFT = 0, 1, 2, 3


def smooth(values):
    """Remove lone 8 px bumps and notches in floors and ceilings: the 8 px grid makes them where
    the art's edge is a smooth curve, and Samus cannot walk over an 8 px step."""
    rows, cols = values.shape
    for _ in range(3):
        for ty in range(1, rows - 1):
            for tx in range(1, cols - 1):
                l, r = values[ty, tx - 1], values[ty, tx + 1]
                if values[ty, tx] == SOLID and l == OPEN and r == OPEN and (
                        values[ty + 1, tx - 1] == SOLID and values[ty + 1, tx + 1] == SOLID or
                        values[ty - 1, tx - 1] == SOLID and values[ty - 1, tx + 1] == SOLID):
                    values[ty, tx] = OPEN
                elif values[ty, tx] == OPEN and l == SOLID and r == SOLID and (
                        values[ty - 1, tx - 1] == OPEN and values[ty - 1, tx + 1] == OPEN or
                        values[ty + 1, tx - 1] == OPEN and values[ty + 1, tx + 1] == OPEN):
                    values[ty, tx] = SOLID


def add_ramps(values):
    """Walking climbs at most 1 px per px, so every 1-tile (8 px) step of a floor would stop Samus.
    The open tile at the foot of such a step becomes a 45 degree ramp. A step of 2+ tiles is a wall
    and stays; so does the edge of a floating platform (no ground under the foot tile)."""
    rows, cols = values.shape
    for ty in range(1, rows - 1):
        for tx in range(cols):
            if values[ty, tx] != OPEN or values[ty + 1, tx] != SOLID:
                continue  # the ramp sits in open air on top of solid ground
            left = tx > 0 and values[ty, tx - 1] == SOLID and (ty == 0 or values[ty - 1, tx - 1] != SOLID)
            right = tx < cols - 1 and values[ty, tx + 1] == SOLID and (ty == 0 or values[ty - 1, tx + 1] != SOLID)
            if right and not left:
                values[ty, tx] = RISE_RIGHT
            elif left and not right:
                values[ty, tx] = RISE_LEFT


def floor_steps(values):
    """Solid floor tiles beside an open tile that stands on solid ground: an 8 px step."""
    rows, cols = values.shape
    steps = []
    for ty in range(1, rows - 1):
        for tx in range(1, cols - 1):
            if values[ty, tx] != SOLID or values[ty - 1, tx] == SOLID:
                continue
            for dx in (-1, 1):
                if values[ty, tx + dx] == OPEN and values[ty + 1, tx + dx] == SOLID:
                    steps.append((tx * TILE, ty * TILE))
    return steps


def door_rects(room):
    layer = next(l for l in room['layers'] if l['name'] == 'doors')
    for obj in layer['objects']:
        facing = next(p['value'] for p in obj['properties'] if p['name'] == 'facing')
        w, h = (64, 32) if facing in ('up', 'down') else (32, 64)
        yield round(obj['x']), round(obj['y']), w, h



def build(name):
    """Returns (art image, collision values as a rows x columns array)."""
    (left, top), (width, height), *_ = ROOMS[name]
    room = json.loads((ROOT / f'rooms/{name}.tmj').read_text(encoding='utf-8'))
    slot = {color: i for i, color in reversed(list(enumerate(PALETTE))) if i}  # lowest slot wins
    left, top = left + GRID[0], top + GRID[1]
    crop = np.array(Image.open(MAP).convert('RGB').crop((left, top, left + width, top + height)))
    pixels = np.zeros((height, width), dtype='uint8')
    for source, target in TERRAIN.items():
        pixels[(crop == source).all(axis=2)] = slot[target]
    clear = np.zeros((height, width), bool)
    for color in SKY + DOOR_CAP:
        clear |= (crop == color).all(axis=2)
    for x, y, w, h in door_rects(room):
        clear[y:y + h, x:x + w] = True
    metal = (pixels == 0) & ~clear
    distance = (crop[metal][:, None, :].astype(int) - np.array(PALETTE[1:])[None]) ** 2
    pixels[metal] = distance.sum(axis=2).argmin(axis=1) + 1
    pixels[clear] = 0
    image = Image.fromarray(pixels, 'P')
    image.putpalette([v for color in PALETTE for v in color] + [0] * 720)

    grass = np.zeros((height, width), bool)
    for color in GRASS:
        grass |= (crop == color).all(axis=2)
    # Grass above the rock is decoration: counting it made 1-tile bumps that stop Samus while walking.
    # A 16 px block that is mostly filled, grass included, is a platform or a floor block and does count.
    def fill(mask, size):
        shape = height // size, size, width // size, size
        return mask.reshape(shape).swapaxes(1, 2).mean(axis=(2, 3))
    filled = pixels != 0
    whole = np.kron(fill(filled, 16) >= 0.6, np.ones((2, 2), bool))
    values = np.where((fill(filled & ~grass, TILE) >= 0.5) | (whole & (fill(filled, TILE) >= 0.5)), SOLID, OPEN)
    smooth(values)
    for x, y, w, h in door_rects(room):
        values[y // TILE:(y + h) // TILE, x // TILE:(x + w) // TILE] = OPEN
    add_ramps(values)
    ceilings.apply(values, ROOMS[name][3])
    return image, values


def collision_text(values):
    """The "data" lines of the collision layer: gid = value + 1, one row per line."""
    return ',\n'.join(','.join(str(int(v) + 1) for v in row) for row in values)


COLLISION_PATTERN = re.compile(r'("name": "collision",.*?"data": \[\n)(.*?)(\n\s*\])', re.S)


def main(name):
    out, path = ART / ROOMS[name][2], ROOT / f'rooms/{name}.tmj'
    image, values = build(name)
    source = path.read_text(encoding='utf-8')
    match = COLLISION_PATTERN.search(source)
    text = collision_text(values)
    steps = floor_steps(values)
    if steps:
        sys.exit(f'{name}: floor has 8 px steps that stop Samus at {steps[:8]}')
    if '--check' in sys.argv:
        if not np.array_equal(np.array(Image.open(out)), np.array(image)) or match[2].strip() != text:
            sys.exit(f'{name}: the art or the collision layer is out of date; run scripts/build_crateria_west.py')
        print(f'PASS {name}: art and collision match the saved map; no 8 px floor steps')
    else:
        image.save(out, transparency=0)
        path.write_text(source[:match.start(2)] + text + source[match.end(2):], encoding='utf-8', newline='\n')
        print(f'wrote {out.name} and {path.name}: collision values', np.bincount(values.flatten(), minlength=6).tolist())


if __name__ == '__main__':
    for room in ROOMS:
        main(room)
