"""Build the art of the menus outside the game, from the original ROM: Zebes and the stars, the two fonts, the frame of
the headings and the sprites of the screen where the original chooses the game.

The outputs are versioned, so nobody needs the ROM to build the game. The accents, the slash and the arrows are the port's.

  python scripts/build_menu.py [ROM]          write res/images/menu and src/menu_art.c
  python scripts/build_menu.py [ROM] --check  fail if any of them is out of date; without a ROM, only a notice
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

from extract_original_art import DEFAULT_ROM, Rom, colors, flip, load_rom, tiles

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'res/images/menu'
HEADER, SOURCE = ROOT / 'inc/menu_art.h', ROOT / 'src/menu_art.c'
TILES, SPRITES = (0x8E, 0x8000, 0x5C00), (0xB6, 0xC000, 0x2000)
BACKDROP, PALETTES = (0x8E, 0xDC00), (0x8E, 0xE400)
BACKDROP_PALETTE, SPRITE_PALETTE = 4, 15
FIRST, LAST = ' ', 'Z'
SHADOW, LETTER = 1, 3  # Entries of PAL0, the ones the text of the title has too.
# Tiles of each letter of the big font, top and bottom: the original shares halves between letters. 15 is blank.
BIG = {**{str(i): (i, 16 + i) for i in range(9)}, '9': (0, 0x19), 'A': (0x0A, 0x1A), 'B': (0x0B, 0x1B), 'C': (0x0C, 0x1C),
       'D': (0x0D, 0x1D), 'E': (0x0E, 0x1E), 'F': (0x0E, 0x1F), 'G': (0x0C, 0x30), 'H': (0x21, 0x31), 'I': (0x22, 0x11),
       'J': (0x23, 0x33), 'K': (0x24, 0x34), 'L': (0x25, 0x35), 'M': (0x26, 0x36), 'N': (0x27, 0x37), 'O': (0, 0x10),
       'P': (0x0B, 0x38), 'Q': (0, 0x39), 'R': (0x0B, 0x3A), 'S': (0x2B, 0x3B), 'T': (0x2C, 0x11), 'U': (0x2D, 0x10),
       'V': (0x2D, 0x3E), 'W': (0x2F, 0x3F), 'X': (0x40, 0x50), 'Y': (0x41, 0x11), 'Z': (0x42, 0x52), '?': (0x44, 0x54)}
SMALL = {**{str(i): 0x60 + i for i in range(10)}, **{chr(65 + i): 0x6A + i for i in range(26)},
         **dict(zip('!?+-.,():', range(0x84, 0x8D)))}
# Drawn here: the marks go in the tile over the letter (the cedilla, in the one below), the arrows in < and >.
MARKS = {'ACUTE': ['', '', '', '....##', '...##', '..##'], 'TILDE': ['', '', '', '..##.#', '.#.##'],
         'CIRCUMFLEX': ['', '', '', '...#', '..#.#', '.#...#'], 'CEDILLA': ['...#', '....#', '..##']}
SLASH = ['.....##', '....##', '...##', '..##', '.##', '##']
ARROWS = {'<': ['', '....#', '...##', '..###', '...##', '....#'], '>': ['', '..#', '..##', '..###', '..##', '..#']}
TANKS = {'TANK_FULL': 0x98, 'TANK_EMPTY': 0x99}
# Sprites: the missile turns and, in the game chosen, the helmet turns to the front and its visor shines.
MISSILE = [(0xEE, 0xFF), (0xDF, 0xEF), (0xC8, 0xFF), (0xFE, 0xCC)]
HELMETS = [0xD0, 0xD3, 0xD6]
SHINE = [0xD9, 0xDB, 0xDD, 0xE9, 0xEB]
FRAME = {'TOP_LEFT': 0xF9, 'TOP_RIGHT': 0xFB, 'BOTTOM_LEFT': 0xFC, 'BOTTOM_RIGHT': 0xFD, 'ACROSS': 0xFA, 'DOWN': 0xED}


def drawn(rows):
    """A mark, with the shadow the letters have: a pixel to the right and one below."""
    out = np.zeros((8, 8), np.uint8)
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c == '#':
                out[y, x] = LETTER
    for y, x in zip(*np.nonzero(out == LETTER)):
        for v, u in ((y, x + 1), (y + 1, x), (y + 1, x + 1)):
            if v < 8 and u < 8 and not out[v, u]:
                out[v, u] = SHADOW
    return out


def build(rom):
    art, sprites = (tiles(rom.data[rom.at(*at[:2]):][:at[2]]) for at in (TILES, SPRITES))
    palettes = colors(rom.data[rom.at(*PALETTES):][:0x200])
    names, font = {}, []

    def letter(i):
        return np.choose(np.searchsorted([13, 14], art[i]), [SHADOW, LETTER, 0]) * (art[i] > 0)
    blank = np.zeros((8, 8), np.uint8)
    characters = [chr(c) for c in range(ord(FIRST), ord(LAST) + 1)]
    names['SMALL'] = 0
    for c in characters:
        font.append(drawn(ARROWS[c]) if c in ARROWS else drawn(SLASH) if c == '/' else letter(SMALL[c]) if c in SMALL else blank)
    names['BIG'] = len(font)
    for c in characters:
        font += [letter(i) for i in BIG[c]] if c in BIG else [blank, blank]
    for name, rows in MARKS.items():
        names[name] = len(font)
        font.append(drawn(rows))
    text = np.zeros((16, 3), np.uint8)
    text[SHADOW], text[LETTER] = palettes[13], palettes[14]
    entries = {}
    for name, i in TANKS.items():
        names[name] = len(font)
        out = np.zeros((8, 8), np.uint8)
        for y, x in zip(*np.nonzero(art[i])):
            color = tuple(palettes[art[i][y, x]])
            entry = entries.setdefault(color, 4 + len(entries))
            text[entry], out[y, x] = color, entry
        font.append(out)

    words = np.frombuffer(bytes(rom.data[rom.at(*BACKDROP):][:32 * 28 * 2]), '<u2')
    sheet, seen, cells = [], {}, []
    for word in words:
        shape = flip(art[word & 0x3FF], int(word))
        assert not shape.any() or word >> 10 & 7 == BACKDROP_PALETTE
        for flips in range(4):
            key = shape[::-1 if flips & 2 else 1, ::-1 if flips & 1 else 1].tobytes()
            if key in seen:
                cells.append(seen[key] | flips << 11)
                break
        else:
            seen[shape.tobytes()] = len(sheet)
            cells.append(len(sheet))
            sheet.append(shape)

    pieces, places = [], {}
    places['MISSILE'] = 0
    pieces += [sprites[i] for pair in MISSILE for i in pair]
    places['HELMET'] = len(pieces)
    pieces += [sprites[at + x + 16 * y] if (at + x + 16 * y) in range(0xD0, 0xF9) else blank for at in HELMETS for x in range(3) for y in range(3)]
    places['SHINE'] = len(pieces)
    pieces += [sprites[at + x] for at in SHINE for x in range(2)]
    for name, i in FRAME.items():
        places[name] = len(pieces)
        pieces.append(sprites[i])
    colors4 = [text, palettes[BACKDROP_PALETTE * 16:][:16], palettes[SPRITE_PALETTE * 16:][:16], np.zeros((16, 3), np.uint8)]
    return font, names, sheet, cells, pieces, places, colors4


def picture(sheet, palette):
    image = Image.fromarray(np.concatenate(sheet, 1).astype(np.uint8), 'P')
    image.putpalette(np.uint8(palette).tobytes())
    return image


def outputs(rom):
    font, names, sheet, cells, pieces, places, colors4 = build(rom)
    images = {'font.png': picture(font, colors4[0]), 'backdrop.png': picture(sheet, colors4[1]), 'sprites.png': picture(pieces, colors4[2])}
    defines = ''.join(f'#define MENU_{k} {v}\n' for k, v in names.items())
    defines += ''.join(f'#define MENU_SPRITE_{k} {v}\n' for k, v in places.items())
    header = f'''/* Generated by scripts/build_menu.py. */
#ifndef MENU_ART_H
#define MENU_ART_H
#include <genesis.h>

/* Tiles of each sheet. In the font, the small letters from FIRST to LAST and then the big ones, two tiles each. */
#define MENU_FIRST '{FIRST}'
#define MENU_LAST '{LAST}'
#define MENU_FONT_TILES {len(font)}
#define MENU_BACKDROP_TILES {len(sheet)}
#define MENU_SPRITE_TILES {len(pieces)}
{defines}
extern const u16 menu_backdrop_map[32 * 28];
extern const u16 menu_colors[64]; /* Text, backdrop, sprites and nothing. */
#endif
'''
    levels = [(int(r) >> 5, int(g) >> 5, int(b) >> 5) for p in colors4 for r, g, b in p]
    # The planet sits behind the white labels. Compress only its highlights, keeping the stars.
    for i in range(17, 24):
        levels[i] = tuple((channel * 3 + 2) // 5 for channel in levels[i])
    for i in range(0, 64, 16):
        levels[i] = 0, 0, 0
    values = [f'0x{b << 9 | g << 5 | r << 1:03X}' for r, g, b in levels]

    def rows(items, size):
        return ',\n'.join('    ' + ', '.join(map(str, items[i:i + size])) for i in range(0, len(items), size))
    source = f'''/* Generated by scripts/build_menu.py. */
#include "menu_art.h"

const u16 menu_backdrop_map[32 * 28] = {{
{rows(cells, 32)}}};

const u16 menu_colors[64] = {{
{rows(values, 16)}}};
'''
    return images, {HEADER: header, SOURCE: source}


def main():
    check = '--check' in sys.argv
    paths = [a for a in sys.argv[1:] if not a.startswith('--')]
    path = Path(paths[0]) if paths else Path(DEFAULT_ROM)
    if check and not path.exists():
        print('menu: no original ROM here, nothing compared')
        return
    images, texts = outputs(Rom(load_rom(path)))
    if check:
        for name, image in images.items():
            old = Image.open(OUT / name)
            if not np.array_equal(np.array(old), np.array(image)) or old.getpalette()[:48] != image.getpalette()[:48]:
                raise SystemExit(f'{name} is out of date: run scripts/build_menu.py')
        for file, text in texts.items():
            if file.read_text(encoding='utf-8') != text:
                raise SystemExit(f'{file.name} is out of date: run scripts/build_menu.py')
        print('menu: art up to date')
        return
    OUT.mkdir(parents=True, exist_ok=True)
    for name, image in images.items():
        image.save(OUT / name, transparency=0)
    for file, text in texts.items():
        file.write_text(text, encoding='utf-8', newline='\n')
    print(', '.join(f'{name}: {image.width // 8} tiles' for name, image in images.items()))


if __name__ == '__main__':
    main()
