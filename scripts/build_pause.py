"""Build the art of the pause screens (map and equipment) from the original ROM.

The outputs are versioned, so nobody needs the ROM to build the game. Everything is where the original has it. The
words are the port's: the names in Portuguese in letters as narrow as the original's, and the keys of the Mega Drive.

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
TILES, PALETTES, SPRITES = (0xB6, 0x8000, 0x4000), (0xB6, 0xF000, 0x200), (0xB6, 0xC000, 0x2000)
MAP_SCREEN, EQUIPMENT_SCREEN = (0xB6, 0xE000), (0xB6, 0xE800)
AREA_MAPS = {'Crateria': 0x9000, 'Brinstar': 0x8000}
OUTLINES, OUTLINE_BYTES = (0x82, 0xD521), 0x110  # Power Suit, with the boots, Varia, Varia with the boots.
COLUMNS, FIRST_ROW, ROWS = 32, 4, 24  # The status bar stays above.
OUTLINE_AT, OUTLINE_SIZE = (12, 7), (8, 17)
# PAL1 of the screens. The game lights the cell of the status bar's map Samus is in with 12 and 15.
BLACK, CURSOR, LIT_WALL, LIT = 1, 3, 12, 15
FIXED = {BLACK: (0, 0, 0), CURSOR: (0xFC, 0xD8, 0x24), LIT_WALL: (0xB4, 0, 0), LIT: (0xFC, 0xB4, 0x24)}
FREE = [2, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14]
# PAL2 has the two sprites of the map and PAL3 the buttons. In both, 1 and 3 are the box and the letters of the names.
SHARED = [2, *range(4, 16)]
BUTTON_BIT = 0x4000  # From PAL1 to PAL3.
BUTTON_ROW, LEFT, CENTRE, RIGHT = 25, (1, 10), (11, 21), (21, 31)  # The columns of each button; both rows of tiles.
CORNER, SHIP = 175, 143  # Sprites: a corner of the brackets around Samus's cell and half of her ship.
# More sprites: half of the arrow down, half of the arrow to the right, the ends of a lit key and the lit START, column by
# column. The first one's body and the glow are entries whose color the game changes; the ORANGE is the box of the names.
ARROW_DOWN, ARROW_RIGHT, KEY_ENDS, LIT_START = 0x9D, 0x9E, (0x28, 0x2A), ((0xB4, 0xC4), (0xB5, 0xC5), (0xB6, 0xC6), (0xB4, 0xC7))
ORANGE, GLOW, ARROW = 1, 14, 15
SPRITE_PALETTE = 14  # Of the ones in CGRAM: the seventh of the sprites, taken from the drawing in the ROM.

# The box of each label and its cells between the two ends of the line.
LABELS = {'RAIO': (15, 3, 9), 'TRAJE': (8, 20, 30), 'OUTROS': (12, 20, 30), 'BOTAS': (18, 20, 30)}
BEAMS = 3  # The first names: half as wide.
NAMES = ['CARGA', 'GELO', 'ONDA', 'VARIA', 'MORFOSFERA', 'BOMBAS', 'GIRATÓRIO', 'SALTO ALTO', 'ESPACIAL']
NAME_CELLS = 8
NAME_FONT = {  # As the original's: five lines, and wide letters.
    'A': '.### #..# #### #..# #..#', 'B': '###. #..# ###. #..# ###.', 'C': '.### #... #... #... .###',
    'D': '###. #..# #..# #..# ###.', 'E': '#### #... ###. #... ####', 'F': '#### #... ###. #... #...',
    'G': '.### #... #.## #..# .###', 'I': '# # # # #', 'J': '...# ...# ...# #..# .##.', 'L': '#... #... #... #... ####',
    'M': '##.## #.#.# #.#.# #...# #...#', 'N': '#..# ##.# ##.# #.## #..#', 'O': '.##. #..# #..# #..# .##.',
    'P': '###. #..# ###. #... #...', 'R': '###. #..# ###. #.#. #..#', 'S': '.### #... .##. ...# ###.',
    'T': '##### ..#.. ..#.. ..#.. ..#..', 'U': '#..# #..# #..# #..# .##.', 'V': '#..# #..# #..# .##. .##.', ' ': '... ... ... ... ...'}
LABEL_FONT = {
    'A': '.##. #..# #..# #### #..# #..#', 'B': '###. #..# ###. #..# #..# ###.', 'E': '#### #... ###. #... #... ####',
    'I': '# # # # # #', 'J': '...# ...# ...# ...# #..# .##.', 'O': '.##. #..# #..# #..# #..# .##.',
    'R': '###. #..# #..# ###. #.#. #..#', 'S': '.### #... .##. ...# ...# ###.', 'T': '##### ..#.. ..#.. ..#.. ..#.. ..#..',
    'U': '#..# #..# #..# #..# #..# .##.'}
EXIT_FONT = {'S': '.#### ##... .###. ...## ####.', 'A': '.###. ##.## ##### ##.## ##.##', 'I': '## ## ## ## ##',
             'R': '####. ##.## ####. ##.## ##.##'}
BUTTON_FONT = {'L': '##... ##... ##... ##... ##... ##... ##### #####', 'I': '## ## ## ## ## ## ## ##',
               'G': '.#### ##### ##... ##.## ##.## ##.## ##### .####', 'T': '###### ###### ..##.. ..##.. ..##.. ..##.. ..##.. ..##..',
               'R': '####. ##### ##.## ##.## ####. ##.## ##.## ##.##'}
KEY_FONT = {'A': '.##. #..# #### #..# #..#', 'B': '###. #..# ###. #..# ###.'}


def level(color):
    return tuple(int(c) >> 5 for c in color)


def glyph(font, c):
    return np.array([[p == '#' for p in row] for row in font[c].split()])


def write(image, text, font, x, y, color, gap=1):
    """Writes on a picture of levels; returns the column after the text."""
    for c in text:
        shape = glyph(font, {'Ó': 'O'}.get(c, c)) if not isinstance(font[c if c != 'Ó' else 'O'], np.ndarray) else font[c]
        image[y:y + shape.shape[0], x:x + shape.shape[1]][shape] = color
        if c == 'Ó':
            image[y - 2, x + 2] = image[y - 1, x + 1] = color
        x += shape.shape[1] + gap
    return x - gap


def width(text, font, gap=1):
    return write(np.zeros((16, 256, 3), np.uint8), text, font, 0, 4, 0, gap)


def screens(rom, art, palettes):
    """Pictures, in the levels of the VDP, of the map screen, of the equipment and of the four outlines over the grid."""
    def read(at, shape):
        return np.array([rom.word(at[0], at[1] + 2 * i) for i in range(shape[0] * shape[1])]).reshape(shape)

    def draw(words, under=None):
        out = np.zeros((words.shape[0] * 8, words.shape[1] * 8, 3), np.uint8) if under is None else under.copy()
        for (y, x), word in np.ndenumerate(words):
            shape = flip(art[word & 0x3FF], int(word))
            cell = out[y * 8:y * 8 + 8, x * 8:x * 8 + 8]
            cell[shape > 0] = (palettes[(word >> 10 & 7) * 16 + shape] >> 5)[shape > 0]
        return out
    area, old = read(MAP_SCREEN, (28, 32)), read(EQUIPMENT_SCREEN, (28, 32))
    dots = {'DOT_ON': draw(old[16:17, 4:5]), 'DOT_OFF': draw(old[9:10, 21:22])}
    area[5, 10:22] = area[4, 0]  # The name of the area is text.
    screen = draw(area)
    grid = screen.copy()
    grid[25 * 8:] = 0
    old[4:14, 1:12] = 0  # The reserve tanks, which the port does not have yet.
    old[25:] = 0
    for top, bottom, left, right in ((15, 21, 3, 9), (8, 11, 20, 30), (12, 17, 20, 30), (18, 22, 20, 30)):
        old[top + 1:bottom, left + 1:right] = 0
    equipment = draw(old, grid)
    for text, (row, left, right) in LABELS.items():
        line = list(old[row, left:right])
        start, end = (left + line.index(0x3943) + 1) * 8, (left + line.index(0x7943)) * 8  # Between the ends of the line.
        equipment[row * 8:row * 8 + 8, start:end] = 0
        write(equipment, text, LABEL_FONT, (start + end - width(text, LABEL_FONT)) // 2, row * 8 + 1, 7)
    x, y = OUTLINE_AT
    outlines = [draw(read((OUTLINES[0], OUTLINES[1] + OUTLINE_BYTES * k), OUTLINE_SIZE[::-1]), grid[y * 8:(y + 17) * 8, x * 8:(x + 8) * 8])
                for k in range(4)]
    return screen, equipment, outlines, dots


def buttons(screen):
    """The bars of the two screens, and the one of the key that puts an item on and off."""
    bar = screen[BUTTON_ROW * 8:BUTTON_ROW * 8 + 16].copy()
    orange, dark, grey, border, frame, paper = (tuple(map(int, bar[at])) for at in ((2, 41 + 8), (13, 50), (1, 9), (1, 45), (0, 8), (3, 130)))
    black, gold, blue, red = (0, 0, 0), (5, 4, 0), (0, 0, 7), tuple(map(int, bar[5, 100]))
    is_black = (bar == 0).all(2)
    font = {k: glyph(BUTTON_FONT, k) for k in BUTTON_FONT}
    font.update({c: is_black[4:12, 8 + a:8 + b] for c, a, b in (('M', 42, 49), ('A', 50, 55), ('P', 56, 61))})
    texts, keys = {'left': (41, 77), 'right': (177, 214)}, {'left': (9, 39), 'right': (217, 247)}

    def side(image, where, text, key):
        (x0, x1), (k0, k1) = texts[where], keys[where]
        cap = image[1:15, k0:k1]
        purple = (cap == border).all(2)
        cap[purple] = paper  # The letter of the Super Nintendo's key.
        if text is None:
            box = image[1:15, x0 - 1:x1 + 2]
            box[:] = blue
            box[1:-1, 1:-1] = paper
            return
        cap[(cap == grey).all(2) & ~inner] = gold
        write(image, key, KEY_FONT, (k0 + k1 - 4) // 2, 5, border)
        if text != 'SAMUS':
            image[2:13, x0:x1] = orange
            write(image, text, font, x0 + (x1 - x0 - width(text, font)) // 2, 4, black)
    # The grey around the key turns to gold; the one inside its outline is its shadow.
    inner = np.zeros((14, 30), bool)
    inner[4:11, 5:25] = True
    bar[6:11, 94 + 6:94 + 29] = red
    write(bar, 'SAIR', EXIT_FONT, 94 + 6 + (23 - width('SAIR', EXIT_FONT)) // 2, 6, black)
    out = {}
    for name, left, right in (('map', None, 'SAMUS'), ('equipment', 'MAPA', None), ('on', 'MAPA', 'TIRA'), ('off', 'MAPA', 'LIGA')):
        out[name] = bar.copy()
        side(out[name], 'left', left, 'B')
        side(out[name], 'right', right, 'B' if name == 'map' else 'A')
    return out


class Sheet:
    def __init__(self):
        self.tiles, self.seen = [], {}

    def add(self, cell):
        """Number of a tile, with the flips the VDP can do."""
        for flips in range(4):
            key = cell[::-1 if flips & 2 else 1, ::-1 if flips & 1 else 1].tobytes()
            if key in self.seen:
                return self.seen[key] | flips << 11
        self.seen[cell.tobytes()] = len(self.tiles)
        self.tiles.append(cell.copy())
        return len(self.tiles) - 1

    def picture(self, image, slots, free):
        """Tile words of a picture of levels; the colors it needs take the free entries."""
        out = np.zeros(image.shape[:2], np.uint8)
        for color in sorted({tuple(map(int, c)) for c in image.reshape(-1, 3)}):
            if color not in slots:
                slots[color] = free[sum(v in free for v in slots.values())]
            out[(image == color).all(2)] = slots[color]
        return np.array([[self.add(out[y:y + 8, x:x + 8]) for x in range(0, out.shape[1], 8)] for y in range(0, out.shape[0], 8)])


def build(rom):
    art, palettes = tiles(rom.data[rom.at(*TILES[:2]):][:TILES[2]]), colors(rom.data[rom.at(*PALETTES[:2]):][:PALETTES[2]])
    screen, equipment, outlines, dots = screens(rom, art, palettes)
    sheet, slots, bar_slots = Sheet(), {(0, 0, 0): BLACK}, {}
    sheet.add(np.full((8, 8), BLACK, np.uint8))
    bars = {name: sheet.picture(image, bar_slots, SHARED) + BUTTON_BIT for name, image in buttons(screen).items()}
    names = {'EMPTY': int(sheet.picture(screen[48:56, 8:16], slots, FREE)[0, 0])}
    names.update((k, int(sheet.picture(v, slots, FREE)[0, 0])) for k, v in dots.items())
    maps = []
    for image, bar in ((screen, 'map'), (equipment, 'equipment')):
        image = image.copy()
        image[BUTTON_ROW * 8:] = 0
        cells = sheet.picture(image, slots, FREE)
        cells[BUTTON_ROW:BUTTON_ROW + 2] = bars[bar]
        for y, x in zip(*np.nonzero(cells == BUTTON_BIT)):
            cells[y, x] = 0
        maps.append(cells[FIRST_ROW:])
    maps.append(np.array([sheet.picture(o, slots, FREE) for o in outlines]))
    actions = np.array([bars[k][:, RIGHT[0]:RIGHT[1]] for k in ('equipment', 'on', 'off')])
    words = []
    for i, text in enumerate(NAMES):
        line = np.ones((8, NAME_CELLS * 8, 1), np.uint8)
        end = write(line, text, NAME_FONT, 1, 2, CURSOR)
        assert end <= (NAME_CELLS // 2 if i < BEAMS else NAME_CELLS) * 8, text
        words.append([sheet.add(line[:, x:x + 8, 0]) for x in range(0, NAME_CELLS * 8, 8)])
    sprites, sprite_slots = tiles(rom.data[rom.at(*SPRITES[:2]):][:SPRITES[2]]), {}
    ship_colors = colors(rom.data[rom.at(0x8E, 0xE400):][:0x200])[-16:]
    for name, i in (('CORNER', CORNER), ('SHIP', SHIP)):
        out = np.zeros((8, 8), np.uint8)
        for y, x in zip(*np.nonzero(sprites[i])):
            color = level(ship_colors[sprites[i][y, x]])
            if color not in sprite_slots:
                sprite_slots[color] = SHARED[len(sprite_slots)]
            out[y, x] = sprite_slots[color]
        names[name] = len(sheet.tiles)
        sheet.tiles.append(out)

    def sprite(i, table):
        return np.array([table.get(c, 0) for c in range(16)], np.uint8)[sprites[i]]
    black, red = sprite_slots[0, 0, 0], sprite_slots[5, 0, 0]
    assert max(sprite_slots.values()) < GLOW
    lit = {3: GLOW, 4: ORANGE}
    start = {5: GLOW, 6: red, 7: black}
    added = {'ARROW_DOWN': [sprite(ARROW_DOWN, {11: ARROW, 14: black})], 'ARROW_RIGHT': [sprite(ARROW_RIGHT, {11: ARROW, 14: black})]}
    for key in 'BA':
        middle = np.full((8, 8), GLOW, np.uint8)
        middle[6], middle[7] = ORANGE, 0
        middle[1:6, 2:6][glyph(KEY_FONT, key)] = ORANGE
        added[f'KEY_{key}'] = [sprite(KEY_ENDS[0], lit), middle, sprite(KEY_ENDS[1], lit)]
    added['LIT_START'] = [sprite(i, start) for column in LIT_START for i in column]
    added['LIT_START'][-2] = added['LIT_START'][-2][:, ::-1]
    for name, drawings in added.items():
        names[name] = len(sheet.tiles)
        sheet.tiles += drawings

    def palette(slots):
        out = np.zeros((16, 3), np.uint8)
        for color, slot in slots.items():
            out[slot] = [c * 36 for c in color]
        return out
    screen_colors = palette(slots)
    for slot, color in FIXED.items():
        screen_colors[slot] = color
    return sheet.tiles, names, (*maps, actions, np.array(words)), (screen_colors, palette(sprite_slots), palette(bar_slots))


def words(values):
    values = list(values)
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
    sheet, names, (area, equipment, outlines, actions, item_names), palettes = build(rom)
    palette = palettes[0]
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
#define PAUSE_ACTION_COLUMN {RIGHT[0]}
#define PAUSE_ACTION_COLUMNS {RIGHT[1] - RIGHT[0]}
#define PAUSE_NAME_COLUMNS {NAME_CELLS}
#define OUTLINE_COLUMN {OUTLINE_AT[0]}
#define OUTLINE_ROW {OUTLINE_AT[1]}
#define OUTLINE_COLUMNS {OUTLINE_SIZE[0]}
#define OUTLINE_ROWS {OUTLINE_SIZE[1]}
#define PAUSE_GLOW_COLOR {GLOW} /* Of PAL2: the lit button and the body of the arrows. */
#define PAUSE_ARROW_COLOR {ARROW}
{defines}
/* Tiles counted from the first one of the sheet, with their flips. */
extern const u16 pause_map_screen[{COLUMNS} * PAUSE_ROWS];
extern const u16 pause_equipment_screen[{COLUMNS} * PAUSE_ROWS];
extern const u16 pause_outlines[4][OUTLINE_COLUMNS * OUTLINE_ROWS]; /* Plus 1 for the boots, plus 2 for the Varia. */
extern const u16 pause_actions[3][PAUSE_ACTION_COLUMNS * 2]; /* The button on the right: none, to take off and to put on. */
extern const u16 pause_names[{len(NAMES)}][PAUSE_NAME_COLUMNS]; /* In the order of the entries; 1 is the box and 3 the letters. */
extern const u16 pause_sprite_colors[16], pause_button_colors[16]; /* PAL2 and PAL3, but for the 1 and the 3. */
#endif
''', encoding='utf-8', newline='\n')

    def table(items):
        return ',\n'.join('    {\n' + words(o.ravel()) + '}' for o in items)

    def vdp(color):
        r, g, b = level(color)
        return b << 9 | g << 5 | r << 1
    rows = table(outlines)
    (ROOT / 'src/pause_art.c').write_text(f'''/* Generated by scripts/build_pause.py. */
#include "pause_art.h"

const u16 pause_map_screen[{COLUMNS} * PAUSE_ROWS] = {{
{words(area.ravel())}}};

const u16 pause_equipment_screen[{COLUMNS} * PAUSE_ROWS] = {{
{words(equipment.ravel())}}};

const u16 pause_outlines[4][OUTLINE_COLUMNS * OUTLINE_ROWS] = {{
{rows}}};

const u16 pause_actions[3][PAUSE_ACTION_COLUMNS * 2] = {{
{table(actions)}}};

const u16 pause_names[{len(NAMES)}][PAUSE_NAME_COLUMNS] = {{
{table(item_names)}}};

const u16 pause_sprite_colors[16] = {{
{words(map(vdp, palettes[1]))}}};

const u16 pause_button_colors[16] = {{
{words(map(vdp, palettes[2]))}}};
''', encoding='utf-8', newline='\n')
    print(f'{len(sheet)} tiles, {names}, colors {sorted(set(map(tuple, palette.tolist())))}')
    if args.preview:
        def draw(m):
            out = np.zeros((m.shape[0] * 8, m.shape[1] * 8, 3), np.uint8)
            for (y, x), w in np.ndenumerate(m):
                colors3 = palettes[2 if w & BUTTON_BIT else 0]
                out[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = colors3[flip(sheet[int(w) & 0x7FF], (int(w) >> 11 & 3) << 14)]
            return out
        full = equipment.copy()
        full[OUTLINE_AT[1] - FIRST_ROW:][:17, OUTLINE_AT[0]:OUTLINE_AT[0] + 8] = outlines[3]
        full[BUTTON_ROW - FIRST_ROW:][:2, RIGHT[0]:RIGHT[1]] = actions[1]
        for word, row, column in zip(item_names, (16, 17, 18, 9, 13, 14, 16, 19, 20), [5] * 3 + [22] * 6):
            full[row - FIRST_ROW, column:column + (4 if column < 9 else 8)] = word[:4 if column < 9 else 8]
        Image.fromarray(np.concatenate([draw(area), draw(full)], 1)).resize((1536, 576), 0).save(args.preview)


if __name__ == '__main__':
    main()
