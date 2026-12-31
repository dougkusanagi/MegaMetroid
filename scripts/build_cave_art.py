"""Cave backgrounds and enemies of Crateria in the colors of the Mega Drive.

PAL1 is shared by the room's background, its doors and its enemies. The door caps need entries 1, 3 and 9-14
as they are in the Landing Site; the other seven belong to the room, and each cave spends them on the enemies
the original puts there. Sources come from the original ROM (scripts/extract_original_art.py). Every color
goes to the nearest one of the VDP, or to the nearest entry the palette can afford: those choices are below.

  python scripts/build_cave_art.py          write res/images/enemies/*.png and res/images/maps/crateria/bg-*.png
  python scripts/build_cave_art.py --check  fail if any of them is out of date
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ENEMIES = ROOT / 'res/images/enemies'
ORIGINAL = ROOT / 'res/images/enemies-original-rom'
MAPS = ROOT / 'res/images/maps/crateria'
LANDING = ROOT / 'res/images/maps/landing_site/background.png'
DOOR_ENTRIES = (0, 1, 3, 9, 10, 11, 12, 13, 14)
# Entries of each cave. 2 and 4 are the background's teal and blue in both.
SHAFT = {2: (0, 32, 32), 4: (32, 32, 96), 5: (32, 64, 32), 6: (192, 32, 96), 7: (128, 160, 96),
         8: (128, 96, 160), 15: (224, 224, 0)}  # 92FD: Skrees, Zoomers and Rippers
CAVE = {2: (0, 32, 32), 4: (32, 32, 96), 5: (160, 160, 96), 6: (192, 0, 64), 7: (96, 96, 32),
        8: (128, 96, 160), 15: (224, 224, 160)}  # 92B3: Wavers and Yapping Maws
PIPES = {2: (0, 32, 32), 4: (32, 32, 96), 5: (224, 96, 0), 6: (192, 32, 0), 7: (128, 0, 0),
         8: (224, 160, 0), 15: (224, 224, 0)}  # 93AA: Alcoons
# 98E2: the three tones of the dark brick wall and its reliefs, the Rio's yellow and green and the Mellows' red. The status
# bar blinks with 15, which must be yellow.
FLYWAY = {2: (0, 0, 64), 4: (32, 32, 64), 5: (64, 32, 64), 6: (224, 32, 64), 7: (128, 128, 0),
          8: (0, 160, 0), 15: (224, 224, 0)}
FLYWAY_COLORS = {(0, 0, 8): 1, (0, 16, 48): 2, (24, 24, 64): 4, (56, 40, 72): 5}
HIVE = {2: (0, 32, 32), 4: (32, 32, 96), 5: (224, 96, 0), 6: (160, 32, 0), 7: (64, 128, 64),
        8: (224, 32, 128), 15: (224, 224, 0)}  # 948C: Scisers, Kihunters and their acid
# 96BA: panels of dark metal, with red and purple lights. No enemies yet.
CLIMB = {2: (0, 0, 32), 4: (32, 32, 64), 5: (192, 0, 0), 6: (128, 0, 0), 7: (64, 0, 128), 8: (32, 0, 64), 15: (224, 224, 0)}
# 990D: purple fungus, with the entries the sheets of the Wavers and the Zoomers use.
FUNGUS = {2: (32, 0, 64), 4: (32, 32, 96), 5: (64, 0, 128), 6: (192, 0, 64), 7: (32, 0, 32), 8: (128, 96, 160), 15: (224, 224, 0)}
FUNGUS_COLORS = {(48, 0, 88): 2, (64, 16, 136): 5, (32, 0, 40): 7, (16, 0, 32): 7, (0, 0, 16): 1}
# 93D5: the bronze pipes behind the save station. 97B5: the pink machine of the elevator.
SAVE = {2: (64, 32, 0), 4: (32, 32, 0), 5: (32, 0, 0), 15: (224, 224, 0)}
SAVE_COLORS = {(56, 32, 0): 2, (48, 24, 0): 4, (40, 16, 0): 5, (32, 8, 0): 5, (16, 8, 0): 1, (8, 0, 0): 1, (0, 0, 0): 1}
PLATFORM = {7: (160, 128, 0), 8: (128, 64, 0)}  # The gold and the brown of its platform, in both rooms it links.
ELEVATOR = {2: (96, 0, 96), 4: (64, 0, 64), 5: (64, 0, 32), 6: (32, 0, 32), **PLATFORM, 15: (224, 224, 0)}
ELEVATOR_COLORS = {(120, 0, 104): 2, (88, 0, 72): 4, (64, 0, 48): 5, (32, 0, 16): 6, (0, 0, 0): 1}
# 9E9F, 9F11 and A107: the far blue rock of Brinstar, and the pupil of the eye on its wall.
BLUE_CAVE = {2: (0, 32, 64), 4: (0, 0, 32), 5: (32, 32, 96), 6: (0, 224, 224), **PLATFORM, 15: (224, 224, 0)}
BLUE_CAVE_COLORS = {(48, 48, 96): 5, (16, 24, 72): 2, (8, 8, 40): 4, (0, 0, 16): 1, (0, 0, 0): 1}
CLIMB_COLORS = {(0, 0, 0): 1, (0, 0, 8): 1, (0, 0, 24): 2, (8, 8, 40): 4, (32, 16, 48): 8, (48, 0, 88): 8,
                (64, 16, 136): 7, (144, 0, 0): 6, (200, 0, 0): 5}
# 95FF: the cave and, below the surface, the four sums of its two darkest colors and the two of the water.
# Share the sparse highlights of dry rock and deep water with the splash and bubbles.
MOAT = {2: (0, 32, 32), 4: (64, 64, 64), 5: (0, 32, 64), 6: (0, 64, 64), 7: (32, 64, 96), 8: (96, 96, 96)}
# Original palette entry -> PAL1 entry, for each sheet.
SPRITES = {
    'skree': (SHAFT, {1: 7, 2: 7, 3: 5, 4: 1, 5: 7, 6: 7, 7: 5, 8: 5, 10: 15, 11: 15, 12: 12, 13: 14, 14: 6, 15: 12}),
    'zoomer': (SHAFT, {1: 14, 2: 8, 3: 4, 4: 1, 5: 8, 6: 8, 7: 4, 9: 11, 10: 10, 11: 9, 12: 9, 13: 15, 14: 13, 15: 12}),
    'ripper': (SHAFT, {1: 14, 2: 12, 3: 12, 4: 1, 5: 14, 6: 13, 7: 13, 8: 12, 13: 15, 14: 7, 15: 5}),
    'waver': (CAVE, {1: 14, 2: 8, 3: 4, 4: 1, 5: 8, 6: 4, 7: 4, 8: 4, 9: 6, 10: 6, 11: 12, 12: 12, 13: 11, 14: 10, 15: 9}),
    'maw': (CAVE, {1: 15, 2: 15, 3: 3, 4: 1, 5: 15, 6: 5, 7: 7, 8: 7}),
    'mellow': (FLYWAY, {1: 14, 2: 13, 3: 4, 4: 1, 5: 11, 6: 12, 7: 4, 9: 8, 10: 8, 11: 7, 12: 7, 13: 6, 14: 6, 15: 5}),
    'rio': (FLYWAY, {1: 15, 2: 7, 3: 7, 4: 1, 5: 15, 6: 7, 7: 7, 9: 8, 10: 8, 11: 8, 12: 3, 13: 11, 14: 10, 15: 9}),
    'sciser': (HIVE, {1: 14, 4: 1, 5: 5, 6: 5, 7: 6, 8: 6, 13: 7, 14: 7, 15: 2}),
    'kihunter': (HIVE, {1: 14, 3: 2, 4: 1, 5: 7, 6: 7, 7: 7, 8: 2, 9: 8, 10: 8, 11: 6, 12: 1, 13: 15, 14: 5, 15: 6}),
    'alcoon': (PIPES, {1: 8, 2: 5, 3: 7, 4: 1, 5: 5, 6: 6, 7: 6, 8: 7, 9: 14, 10: 13, 11: 12, 12: 3, 13: 15, 14: 8, 15: 7}),
}
SPRITES['skree_chip'] = SPRITES['skree']
SPRITES['fireball'] = SPRITES['alcoon']
SPRITES['maw_body'] = SPRITES['maw']
SPRITES['zebbo'] = (CAVE, {1: 15, 2: 7, 4: 1, 5: 5, 6: 7, 7: 7, 8: 2, 9: 13, 10: 6, 11: 6,
                           12: 4, 13: 14, 14: 8, 15: 8})
SPRITES['zoomer_wall'] = SPRITES['zoomer']
SPRITES['sciser_wall'] = SPRITES['sciser']
SPRITES['kihunter_wings'] = SPRITES['kihunter_wings_loose'] = SPRITES['acid'] = SPRITES['kihunter']
# Room: background, PAL1 and the entry of each original color.
TEAL, BLUE, LILAC, BLACK = (8, 32, 24), (40, 48, 80), (72, 64, 88), (0, 8, 8)
CAVE_COLORS = {BLACK: 1, TEAL: 2, BLUE: 4, LILAC: 4, (0, 0, 0): 1}
WALL_COLORS = {**FLYWAY_COLORS, (0, 0, 0): 1, (0, 24, 104): 4, (144, 0, 0): 6, (200, 0, 0): 6}
BACKGROUNDS = {
    'bg-93D5.png': ('original-bg-93D5.png', SAVE, SAVE_COLORS),
    'bg-97B5.png': ('original-bg-97B5.png', ELEVATOR, ELEVATOR_COLORS),
    'bg-990D.png': ('original-bg-B8CF.png', FUNGUS, FUNGUS_COLORS),
    'bg-9879.png': ('original-bg-B8EA.png', FLYWAY, WALL_COLORS),
    'bg-9A44.png': ('original-bg-B956.png', FLYWAY, WALL_COLORS),
    'bg-9804.png': ('original-bg-B905-2.png', FLYWAY, WALL_COLORS),
    # No enemies in the station. Use all six free colors plus black for the curved wall.
    'bg-9994.png': ('original-bg-9994.png',
                    {2: (96, 0, 32), 4: (64, 0, 32), 5: (32, 0, 32), 6: (64, 32, 32),
                     7: (96, 0, 64), 8: (64, 0, 64), 15: (224, 224, 0)},
                    {(72, 16, 24): 6, (64, 8, 40): 7, (56, 8, 32): 2, (48, 0, 24): 8,
                     (40, 0, 32): 4, (32, 0, 24): 5, (24, 0, 24): 1}),
    'bg-92B3.png': ('original-bg-B899.png', CAVE, CAVE_COLORS),
    'bg-92FD.png': ('original-bg-B8B4.png', SHAFT, CAVE_COLORS),
    'bg-93AA.png': ('original-bg-B8B4.png', PIPES, CAVE_COLORS),
    'bg-98E2.png': ('original-bg-B920.png', FLYWAY, FLYWAY_COLORS),
    'bg-948C.png': ('original-bg-B8B4.png', HIVE, CAVE_COLORS),
    'bg-9E9F.png': ('original-bg-BAF4.png', BLUE_CAVE, BLUE_CAVE_COLORS),
    'bg-9F11.png': ('original-bg-BABE.png', BLUE_CAVE, BLUE_CAVE_COLORS),
    'bg-96BA.png': ('original-bg-B905.png', CLIMB, CLIMB_COLORS),
}


# Room: background, water, PAL1, first row under water and height. A row more than the room, as the view may cut one.
WATER = {'bg-95FF.png': ('original-bg-B8B4.png', 'original-water.png', MOAT, 176, 520)}
WATER_SURFACE = 32  # Rows of the drawing before the ones that repeat.


def palette(entries):
    colors = Image.open(LANDING).getpalette()[:48]
    for index, color in entries.items():
        assert index not in DOOR_ENTRIES
        colors[index * 3:index * 3 + 3] = color
    return colors + [0] * 720


def remap(source, table, colors):
    pixels = np.array(source)
    lut = np.zeros(256, np.uint8)
    for index in np.unique(pixels):
        assert index == 0 or index in table, f'color {index} has no PAL1 entry'
        lut[index] = table.get(index, 0)
    image = Image.fromarray(lut[pixels], 'P')
    image.putpalette(colors)
    return image


def flood(wall, water, entries, surface, height):
    """The background with the water added to it. The original adds a layer to the other as it draws; here each sum
    is a color of PAL1, the nearest at the levels of the VDP."""
    colors, shades = np.array(wall.getpalette()[:48]).reshape(-1, 3), np.array(water.getpalette()[:12]).reshape(-1, 3)
    dry = {i: CAVE_COLORS[tuple(colors[i])] for i in np.unique(np.array(wall))}
    wall, water, out = np.array(wall), np.array(water), np.zeros((height, 256), np.uint8)
    y, x = np.mgrid[:height, :256]
    wall = wall[y % len(wall), x]
    down = np.maximum(y - surface, -1)
    rows = np.where(down < WATER_SURFACE, down, WATER_SURFACE + (down - WATER_SURFACE) % (len(water) - WATER_SURFACE))
    water = water[rows, x % 32]
    wet = [i for i in entries if i >= 5]
    for i, slot in dry.items():
        out[(wall == i) & (down < 0)] = slot
        for k in np.unique(water):
            total = np.minimum(colors[i] + shades[k], 248) * 7 / 248 * 32
            nearest = min(wet, key=lambda e: sum((total - entries[e]) ** 2))
            out[(wall == i) & (water == k) & (down >= 0)] = nearest
    image = Image.fromarray(out, 'P')
    image.putpalette(palette(entries))
    return image


def build():
    out = {}
    for name, (entries, table) in SPRITES.items():
        out[ENEMIES / f'{name}.png'] = remap(Image.open(ORIGINAL / f'{name}.png'), table, palette(entries))
    for name, (source, entries, colors) in BACKGROUNDS.items():
        image = Image.open(MAPS / source)
        flat = image.getpalette()
        table = {i: colors[tuple(flat[i * 3:i * 3 + 3])] for i in np.unique(np.array(image))}
        out[MAPS / name] = remap(image, table, palette(entries))
        if name == 'bg-9994.png':
            assert len(out[MAPS / name].convert('RGB').getcolors()) == 7, '9994: wall lost shading'
    for name, (wall, water, *rest) in WATER.items():
        out[MAPS / name] = flood(Image.open(MAPS / wall), Image.open(MAPS / water), *rest)
    return out


if __name__ == '__main__':
    stale = []
    for path, image in build().items():
        if '--check' not in sys.argv:
            image.save(path, transparency=0)
        elif not path.exists() or not np.array_equal(np.array(Image.open(path)), np.array(image)) or \
                Image.open(path).getpalette()[:48] != image.getpalette()[:48]:
            stale.append(path.name)
    if stale:
        sys.exit(f'out of date: {stale}; run scripts/build_cave_art.py')
    print('PASS cave backgrounds and enemies carry their room\'s PAL1' if '--check' in sys.argv else 'wrote the cave art')
