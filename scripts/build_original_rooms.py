"""Foreground and collision of the rooms read from the original ROM (scripts/extract_original_art.py).

Art: the original pixels in PAL0, each color at the nearest level of the VDP unless the table below sends it to
a neighbor. The footprint of a door stays transparent: the door sprites draw it. So do the darkest colors under
water (the "water" property of the map): the background draws there the water the original adds to them.
Collision (the "collision" layer of rooms/crateria_N.tmj): an 8x8 tile is solid when more than 60% of its
pixels are, so the half filled tiles of a 45 degree floor are open and become the ramps of mm_rect_blocked.
The slopes of the ceilings come from scripts/ceilings.py.

  python scripts/build_original_rooms.py          write the PNGs and the collision layers
  python scripts/build_original_rooms.py --check  fail if any of them is out of date
"""
from pathlib import Path
import json
import sys

import numpy as np
from PIL import Image

import ceilings
from build_crateria_west import (ART, COLLISION_PATTERN, OPEN, ROOT, SOLID, TILE, add_ramps, collision_text, door_rects,
                                 floor_steps)
from hud_palette import HUD_COLORS

# Room: node, PAL0 entries besides the HUD's (0-7 levels of the VDP), original colors that share one.
CRATERIA_PAL = {5: (3, 2, 2), 6: (1, 1, 2), 7: (0, 1, 1), 9: (5, 3, 5), 10: (3, 2, 3), 11: (2, 1, 2),
                12: (1, 0, 1), 14: (2, 2, 2), 15: (6, 5, 5)}
CRATERIA_SHARED = {(0, 8, 8): 1, (248, 176, 0): 9, (96, 40, 0): 5, (48, 32, 40): 12, (112, 72, 80): 5,
                   (152, 104, 120): 13}
FLYWAY_PAL = {5: (3, 2, 2), 6: (1, 1, 2), 7: (0, 1, 2), 9: (4, 5, 6), 10: (2, 3, 6), 11: (2, 1, 2),
              12: (1, 1, 1), 14: (1, 2, 4), 15: (6, 5, 5)}
FLYWAY_SHARED = {(120, 88, 88): 5, (152, 104, 120): 13}
# 948C has the grass of the western caves: its lightest metal shares the lilac of the status bar.
SHAFT_PAL = {5: (3, 2, 2), 6: (1, 1, 2), 7: (0, 1, 1), 9: (2, 3, 2), 10: (1, 2, 1), 11: (3, 4, 3),
             12: (3, 3, 3), 14: (2, 2, 2), 15: (1, 1, 1)}
# 95FF: blue rock, a purple pillar and green stalks. The purples lean on the lilacs of the status bar.
MOAT_PAL = {5: (0, 1, 1), 6: (1, 1, 2), 7: (2, 2, 3), 9: (3, 3, 5), 10: (0, 1, 2), 11: (2, 2, 0),
            12: (2, 3, 1), 14: (2, 1, 2), 15: (1, 0, 1)}
MOAT_SHARED = {(168, 120, 184): 13, (112, 64, 88): 8, (96, 40, 0): 8, (72, 64, 88): 7, (0, 0, 40): 15,
               (24, 24, 32): 6, (32, 32, 40): 6, (24, 40, 24): 5, (16, 32, 0): 5, (48, 64, 24): 11,
               (72, 96, 56): 12, (96, 128, 72): 12, (96, 128, 96): 12}
# Keep the seven stone shades distinct. The station shares its dark brass with the green display.
STATION_PAL = {5: (5, 3, 4), 6: (4, 3, 3), 7: (2, 2, 2), 9: (1, 1, 1), 10: (5, 7, 0),
               11: (2, 1, 2), 12: (3, 3, 1), 14: (6, 6, 4), 15: (4, 4, 3)}
STATION_SHARED = {(64, 48, 48): 11, (104, 104, 56): 12, (72, 72, 24): 7, (112, 168, 56): 15,
                  (80, 80, 0): 12, (128, 80, 96): 6, (24, 8, 16): 9}
# The statue needs gold and bronze. Separate the purple metal from the blue rock shadows.
GAUNTLET_PAL = {5: (4, 2, 0), 6: (1, 1, 2), 7: (0, 1, 1), 9: (2, 3, 2), 10: (1, 2, 1),
                11: (7, 5, 0), 12: (2, 1, 2), 14: (2, 2, 2), 15: (1, 0, 1)}
GAUNTLET_SHARED = {(168, 120, 184): 13, (112, 64, 88): 8, (24, 40, 24): 6,
                   (184, 112, 0): 5, (96, 40, 0): 5}
# 96BA: four browns of the brick, from the light edge to the shadow, purple lights and grey rails. The lightest grey and
# the frame of the ceiling door lean on the lilacs of the status bar; the six red lamps by the west door, on its pink.
CLIMB_PAL = {5: (5, 3, 3), 6: (3, 2, 2), 7: (2, 1, 1), 9: (1, 0, 0), 10: (1, 0, 2), 11: (2, 0, 4),
             12: (1, 1, 1), 14: (2, 2, 2), 15: (0, 0, 1)}
CLIMB_SHARED = {(88, 56, 48): 6, (104, 104, 104): 8, (152, 104, 120): 8, (216, 168, 184): 13, (32, 16, 48): 10,
                (200, 0, 0): 4, (144, 0, 0): 11, (248, 88, 48): 4}
# 9A44, 9879, 9804 and 97B5: violet brick and blue steel, plus the red lamps of the elevator.
STEEL_PAL = {5: (3, 2, 2), 6: (2, 1, 2), 7: (1, 1, 2), 9: (0, 1, 2), 10: (4, 4, 5), 11: (3, 3, 4), 12: (2, 2, 2),
             14: (0, 0, 1), 15: (6, 0, 0)}
STEEL_SHARED = {(224, 224, 248): 3, (32, 0, 40): 14, (144, 0, 0): 15, (248, 88, 48): 15}
# 9804: the four entries that its blocks leave free are the ones of the Bomb Torizo (scripts/build_torizo.py), who starts
# in the colors of the statue.
TORIZO_PAL = {**STEEL_PAL, 5: (5, 4, 4), 6: (4, 3, 3), 7: (2, 1, 1), 9: (7, 6, 5)}
TORIZO_SHARED = {**STEEL_SHARED, (248, 248, 248): 3, (184, 200, 184): 5, (128, 128, 120): 6, (96, 88, 80): 12, (40, 40, 40): 7}
# 93D5: gold plates, rusty pipes and green slime. The steel of the capsule leans on the lilacs of the status bar.
SAVE_PAL = {5: (4, 3, 0), 6: (3, 2, 0), 7: (2, 2, 0), 9: (2, 1, 0), 10: (5, 3, 0), 11: (3, 1, 1), 12: (2, 0, 0),
            14: (3, 5, 2), 15: (1, 1, 2)}
SAVE_SHARED = {(248, 176, 0): 10, (96, 40, 0): 9, (152, 152, 176): 13, (104, 104, 128): 8, (64, 64, 88): 8, (24, 24, 48): 15,
               (32, 8, 0): 9, (192, 224, 56): 14, (64, 104, 0): 7, (8, 40, 0): 1, (144, 80, 80): 11}
# 990D: mushrooms over violet rock.
FUNGUS_PAL = {5: (4, 3, 3), 6: (3, 2, 2), 7: (1, 1, 1), 9: (2, 1, 2), 10: (1, 1, 2), 11: (0, 1, 2), 12: (6, 5, 5),
              14: (4, 4, 3), 15: (2, 0, 4)}
FUNGUS_SHARED = {(96, 40, 0): 6, (184, 200, 184): 12}
# 975C: the brick of 96BA; the pedestal of the item takes its browns.
OLD_BRAIN_SHARED = {**CLIMB_SHARED, (96, 40, 0): 7, (184, 200, 184): 13, (128, 128, 120): 5}
# The blue rock of Brinstar, seven tones with the black, over the greys of the elevator and of the statue; the frames of
# the doors lean on the lilacs of the status bar. One gold for the two of the pedestal of the Morph Ball.
BLUE_PAL = {5: (4, 5, 6), 6: (2, 3, 6), 7: (1, 2, 4), 9: (1, 1, 3), 10: (0, 1, 2), 11: (0, 0, 1), 12: (2, 2, 2),
            14: (1, 1, 1), 15: (6, 4, 0)}
BLUE_SHARED = {(248, 176, 0): 15, (184, 112, 0): 15, (96, 40, 0): 14, (152, 152, 176): 13, (104, 104, 128): 8,
               (216, 168, 184): 13, (152, 104, 120): 8, (112, 72, 80): 12, (192, 192, 192): 13,
               # The faces and the eye on the rock.
               (112, 160, 240): 5, (88, 128, 200): 6, (0, 64, 144): 7}
# A107: the seven tones of the statue; only its door has the blue.
STATUE_PAL = {5: (4, 4, 5), 6: (3, 3, 4), 7: (2, 2, 2), 9: (1, 1, 1), 10: (6, 5, 5), 11: (4, 3, 3), 12: (3, 2, 2),
              14: (4, 5, 6), 15: (2, 3, 6)}
STATUE_SHARED = {(24, 64, 152): 2}
# The same faces, in the tones of 9A44.
FACE_SHARED = {(144, 168, 224): 10, (56, 112, 224): 11, (24, 64, 152): 7, (32, 40, 96): 7, (112, 160, 240): 10, (88, 128, 200): 11}
ROOMS = {'crateria_2': ('93AA', CRATERIA_PAL, CRATERIA_SHARED),
         'crateria_5': ('95D4', CRATERIA_PAL, {**CRATERIA_SHARED, (160, 160, 160): 13, (112, 112, 112): 8}),
         'crateria_6': ('98E2', FLYWAY_PAL, FLYWAY_SHARED),
         'crateria_7': ('948C', SHAFT_PAL, {(160, 160, 160): 13,
                                               # The frame of the floor door, below the 32 px of its sprites.
                                               (216, 168, 184): 13, (152, 104, 120): 8}),
         'crateria_8': ('95FF', MOAT_PAL, MOAT_SHARED),
         'crateria_9': ('9994', STATION_PAL, STATION_SHARED),
         'crateria_10': ('965B', GAUNTLET_PAL, GAUNTLET_SHARED),
         'crateria_11': ('96BA', CLIMB_PAL, CLIMB_SHARED),
         'crateria_12': ('93D5', SAVE_PAL, SAVE_SHARED), 'crateria_13': ('9A44', STEEL_PAL, {**STEEL_SHARED, **FACE_SHARED}),
         'crateria_14': ('9879', STEEL_PAL, STEEL_SHARED), 'crateria_15': ('9804', TORIZO_PAL, TORIZO_SHARED),
         'crateria_16': ('990D', FUNGUS_PAL, FUNGUS_SHARED), 'crateria_17': ('975C', CLIMB_PAL, OLD_BRAIN_SHARED),
         'crateria_18': ('97B5', STEEL_PAL, STEEL_SHARED),
         'brinstar_1': ('9E9F', BLUE_PAL, BLUE_SHARED), 'brinstar_2': ('9F11', BLUE_PAL, BLUE_SHARED),
         'brinstar_3': ('A107', STATUE_PAL, STATUE_SHARED)}


DARKEST = (0, 0, 0), (0, 8, 8), (8, 32, 24)  # The black of the rock and the teal of its dots.


def build(name):
    """Returns (art image, collision values as a rows x columns array)."""
    node, entries, shared = ROOMS[name]
    source = Image.open(ART / f'original-{node}.png')
    solid = np.array(Image.open(ART / f'original-{node}-solid.png'))
    original, colors = np.array(source), source.getpalette()
    palette = {**{i: color for i, color in HUD_COLORS.items()}, **{i: tuple(v * 32 for v in c) for i, c in entries.items()}}
    clear = np.zeros(original.shape, bool)
    doc = json.loads((ROOT / f'rooms/{name}.tmj').read_text(encoding='utf-8'))
    for x, y, w, h in door_rects(doc):
        clear[y:y + h, x:x + w] = True
    pixels = np.zeros_like(original)
    water = next((p['value'] for p in doc['properties'] if p['name'] == 'water'), len(original))
    converted = {}
    for index in np.unique(original[~clear]):
        if index:
            color = tuple(colors[index * 3:index * 3 + 3])
            level = tuple(round(v * 7 / 248) * 32 for v in color)
            slot = shared.get(color) or next((i for i, c in palette.items() if c == level), None)
            assert slot, f'{name}: color {color} ({level}) has no PAL0 entry'
            pixels[original == index] = slot
            converted[color] = tuple(v // 32 for v in palette[slot])
            if color in DARKEST:
                pixels[water:][original[water:] == index] = 0
    # Check actual VDP levels, since distinct slots can still display the same color.
    if node == '9994':
        stone = [(192, 144, 160), (160, 120, 136), (136, 104, 112), (112, 80, 96),
                 (88, 64, 72), (64, 48, 48), (48, 32, 40)]
        levels = [sum(converted[c]) for c in stone]
        assert all(a > b for a, b in zip(levels, levels[1:])), '9994: stone lost contrast'
    if node == '965B':
        assert converted[248, 176, 0] == (7, 5, 0), '965B: gold highlight'
    if node == '95FF':
        assert converted[0, 0, 40] != converted[0, 0, 0], '95FF: rock shadow lost in black'
    if node in ('95FF', '965B'):
        assert len({converted[c] for c in [(168, 120, 184), (112, 64, 120),
                                           (80, 40, 80), (24, 8, 40)]}) == 4, f'{node}: purple gradient'
    pixels[clear] = 0
    image = Image.fromarray(pixels, 'P')
    image.putpalette([v for i in range(16) for v in palette.get(i, (0, 0, 0))] + [0] * 720)
    rows, cols = solid.shape[0] // TILE, solid.shape[1] // TILE
    filled = (solid & ~clear).reshape(rows, TILE, cols, TILE).mean(axis=(1, 3))
    values = np.where(filled > 0.6, SOLID, OPEN)
    add_ramps(values)
    ceilings.apply(values, node)
    for layer in doc['layers']:  # An elevator at rest is a floor over its shaft. The game draws the platform.
        if layer['name'] == 'elevator':
            x, y, w = (round(layer['objects'][0][key]) // TILE for key in ('x', 'y', 'width'))
            values[y, x:x + w] = SOLID
    return image, values


def main(name):
    node = ROOMS[name][0]
    out, path = ART / f'fg-{node}.png', ROOT / f'rooms/{name}.tmj'
    image, values = build(name)
    source = path.read_text(encoding='utf-8')
    match = COLLISION_PATTERN.search(source)
    text = collision_text(values)
    steps = floor_steps(values)
    if steps:
        sys.exit(f'{name}: floor has 8 px steps that stop Samus at {steps[:8]}')
    if '--check' in sys.argv:
        old = Image.open(out)
        if not np.array_equal(np.array(old), np.array(image)) or old.getpalette()[:48] != image.getpalette()[:48] or \
                match[2].strip() != text:
            sys.exit(f'{name}: the art or the collision layer is out of date; run scripts/build_original_rooms.py')
        print(f'PASS {name}: art and collision match room {node} of the original')
    else:
        image.save(out, transparency=0)
        path.write_text(source[:match.start(2)] + text + source[match.end(2):], encoding='utf-8', newline='\n')
        print(f'wrote {out.name} and {path.name}: collision values', np.bincount(values.flatten(), minlength=6).tolist())


if __name__ == '__main__':
    for room in ROOMS:
        main(room)
