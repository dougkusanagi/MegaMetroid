"""Build the art of the pause screens (map and equipment) from the original ROM.

The outputs are versioned, so nobody needs the ROM to build the game. The frames, Samus's outline and the dots are the
original's; the boxes are laid out again for names in Portuguese, which the game writes with the status bar's font.

  python scripts/build_pause.py [path to the .zip or .sfc] [--preview out.png]
"""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image

from extract_original_art import Rom, colors, flip, tiles
from extract_world import DEFAULT_ROM, load_rom

ROOT = Path(__file__).resolve().parents[1]
SHEET = ROOT / 'res/images/pause/pause_tiles.png'
TILES, PALETTES = (0xB6, 0x8000, 0x4000), (0xB6, 0xF000, 0x200)
MAP_SCREEN, EQUIPMENT_SCREEN = (0xB6, 0xE000), (0xB6, 0xE800)
AREA_MAPS = {'Crateria': 0x9000, 'Brinstar': 0x8000}
OUTLINES, OUTLINE_BYTES = (0x82, 0xD521), 0x110  # Power Suit, with the boots, Varia, Varia with the boots.
COLUMNS, FIRST_ROW, ROWS = 32, 4, 24  # The status bar stays above.
OUTLINE_AT, OUTLINE_SIZE = (11, 7), (8, 17)
# PAL1 of the screens. 1 and 3 are what the font uses; the game lights the map cell Samus is in with 12 and 15.
BLACK, CURSOR, LIT_WALL, LIT = 1, 3, 12, 15
FIXED = {BLACK: (0, 0, 0), CURSOR: (0xFC, 0xD8, 0x24), LIT_WALL: (0xB4, 0, 0), LIT: (0xFC, 0xB4, 0x24)}
FREE = [2, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14]


def layout(rom):
    """Tile words of the map screen, of the equipment screen and of the four outlines."""
    def read(at, count):
        return [rom.word(at[0], at[1] + 2 * i) for i in range(count)]
    area = np.array(read(MAP_SCREEN, 32 * 28)).reshape(28, 32)
    old = np.array(read(EQUIPMENT_SCREEN, 32 * 28)).reshape(28, 32)
    area[5, 10:22] = 0
    area[25:] = 0
    new = np.zeros_like(old)
    new[5, 8:23] = old[5, 9:24]
    new[5, 12:18] = 0  # The name of the screen is text.
    for top, bottom, left, right, at, width, label in ((15, 21, 3, 9, 1, 8, 4), (8, 11, 20, 30, 19, 13, 5),
                                                       (12, 17, 20, 30, 19, 13, 6), (18, 22, 20, 30, 19, 13, 5)):
        end = at + width - 1
        new[top, at:end + 1] = old[8, 21]
        new[bottom, at:end + 1] = old[bottom, left + 1]
        for row in range(top, bottom + 1):
            new[row, at], new[row, end] = old[row, left], old[row, right]
        first = at + (width - label) // 2
        new[top, first - 1], new[top, first + label] = old[8, 23], old[8, 27]
        new[top, first:first + label] = 0
    new[15:18, 9:11] = old[15:18, 10:12]
    outlines = np.array([read((OUTLINES[0], OUTLINES[1] + OUTLINE_BYTES * k), 8 * 17) for k in range(4)]).reshape(4, 17, 8)
    return area, new, outlines, old


def build(rom):
    art, palettes = tiles(rom.data[rom.at(*TILES[:2]):][:TILES[2]]), colors(rom.data[rom.at(*PALETTES[:2]):][:PALETTES[2]])
    slots, sheet, seen = {(0, 0, 0): BLACK}, [], {}

    def tile(word):
        """Number of a tile in the sheet, with the flips the VDP can do."""
        word = int(word)
        shape = flip(art[word & 0x3FF], word)
        out = np.full((8, 8), BLACK, np.uint8)
        for y, x in zip(*np.nonzero(shape)):
            color = tuple(int(c) for c in palettes[(word >> 10 & 7) * 16 + shape[y, x]] >> 5)
            if color not in slots:
                slots[color] = FREE[len(slots) - 1]
            out[y, x] = slots[color]
        for flips in range(4):
            key = out[::-1 if flips & 2 else 1, ::-1 if flips & 1 else 1].tobytes()
            if key in seen:
                return seen[key] | flips << 11
        seen[out.tobytes()] = len(sheet)
        sheet.append(out)
        return len(sheet) - 1

    area, equipment, outlines, old = layout(rom)
    tile(0)
    names = {'EMPTY': tile(area[6, 1]), 'DOT_ON': tile(old[16, 4]), 'DOT_OFF': tile(old[9, 21])}
    maps = [np.vectorize(tile)(m).astype(np.uint16) for m in (area[FIRST_ROW:], equipment[FIRST_ROW:], outlines)]
    palette = np.zeros((16, 3), np.uint8)
    for color, slot in slots.items():
        palette[slot] = [c * 36 for c in color]
    for slot, color in FIXED.items():
        palette[slot] = color
    return sheet, names, maps, palette


def words(values):
    return ',\n'.join('    ' + ', '.join(str(int(v)) for v in values[i:i + 24]) for i in range(0, len(values), 24))


def area_maps(rom):
    """The drawings of the cells and, for each region, which one goes in each cell. The regions share the drawings."""
    shapes = []
    return {'shapes': shapes, **{name: area_map(rom, start, shapes) for name, start in AREA_MAPS.items()}}


def area_map(rom, address, shapes):
    # Two 32x32 pages. The first row is padding above the room coordinates.
    start = rom.at(0xB5, address)
    pages = np.frombuffer(rom.data[start:start + 4096], '<u2').reshape(2, 32, 32)
    words = np.hstack(pages)
    assert np.all((words[0] & 1023) == 31)
    art = tiles(rom.data[rom.at(*TILES[:2]):][:TILES[2]])
    grid = []
    for row in np.roll(words, -1, axis=0):
        cells = []
        for word in row:
            if word & 1023 == 31:
                cells.append(255)
                continue
            shape = flip(art[word & 1023], int(word))
            pixels = ''.join(str(int(c)) for c in shape.flat)
            if pixels not in shapes:
                shapes.append(pixels)
            cells.append(shapes.index(pixels))
        grid.append(cells)
    return grid


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('rom', nargs='?', default=DEFAULT_ROM)
    parser.add_argument('--preview')
    args = parser.parse_args()
    rom = Rom(load_rom(args.rom))
    sheet, names, (area, equipment, outlines), palette = build(rom)
    data = area_maps(rom)
    with (ROOT / 'rooms/area-maps.json').open('w', encoding='utf8', newline='\n') as f:
        f.write('{' + ',\n'.join(f'"{key}": [\n' + ',\n'.join(map(json.dumps, rows)) + ']' for key, rows in data.items()) + '}\n')
    SHEET.parent.mkdir(parents=True, exist_ok=True)
    image = Image.fromarray(np.concatenate(sheet, 1), 'P')
    image.putpalette(palette.tobytes())
    image.save(SHEET, transparency=0)
    defines = ''.join(f'#define PAUSE_{name} {value}\n' for name, value in names.items())
    (ROOT / 'inc/pause_art.h').write_text(f'''/* Generated by scripts/build_pause.py. */
#ifndef PAUSE_ART_H
#define PAUSE_ART_H
#include <genesis.h>

#define PAUSE_TILES {len(sheet)}
#define PAUSE_ROW {FIRST_ROW}
#define PAUSE_ROWS {ROWS}
#define OUTLINE_COLUMN {OUTLINE_AT[0]}
#define OUTLINE_ROW {OUTLINE_AT[1]}
#define OUTLINE_COLUMNS {OUTLINE_SIZE[0]}
#define OUTLINE_ROWS {OUTLINE_SIZE[1]}
{defines}
/* Tiles counted from the first one of the sheet, with their flips. */
extern const u16 pause_map_screen[{COLUMNS} * PAUSE_ROWS];
extern const u16 pause_equipment_screen[{COLUMNS} * PAUSE_ROWS];
extern const u16 pause_outlines[4][OUTLINE_COLUMNS * OUTLINE_ROWS]; /* Plus 1 for the boots, plus 2 for the Varia. */
#endif
''', encoding='utf-8', newline='\n')
    rows = ',\n'.join('    {\n' + words(o.ravel()) + '}' for o in outlines)
    (ROOT / 'src/pause_art.c').write_text(f'''/* Generated by scripts/build_pause.py. */
#include "pause_art.h"

const u16 pause_map_screen[{COLUMNS} * PAUSE_ROWS] = {{
{words(area.ravel())}}};

const u16 pause_equipment_screen[{COLUMNS} * PAUSE_ROWS] = {{
{words(equipment.ravel())}}};

const u16 pause_outlines[4][OUTLINE_COLUMNS * OUTLINE_ROWS] = {{
{rows}}};
''', encoding='utf-8', newline='\n')
    print(f'{len(sheet)} tiles, {names}, colors {sorted(set(map(tuple, palette.tolist())))}')
    if args.preview:
        def draw(m):
            out = np.zeros((m.shape[0] * 8, m.shape[1] * 8), np.uint8)
            for (y, x), w in np.ndenumerate(m):
                out[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = flip(sheet[int(w) & 0x7FF], (int(w) >> 11 & 3) << 14)
            return out
        full = equipment.copy()
        full[OUTLINE_AT[1] - FIRST_ROW:][:17, OUTLINE_AT[0]:OUTLINE_AT[0] + 8] = outlines[3]
        Image.fromarray(palette[np.concatenate([draw(area), draw(full)], 1)]).resize((1536, 576), 0).save(args.preview)


if __name__ == '__main__':
    main()
