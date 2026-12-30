"""The Bomb Torizo (room 9804), from the original ROM: tiles, drawings and the lists that animate it.

Its parts stay in VRAM, as the hardware sprites of the original use them, and every drawing is a list of those parts:
nothing is sent to the VDP while it moves. Its colors go to PAL0, in the four entries that the room leaves free
(FREE) and in the ones that are the same all through the room.

  python scripts/build_torizo.py [ROM]          write res/images/enemies/torizo.png and the tables of src/core
  python scripts/build_torizo.py [ROM] --check  fail if any of them is out of date; without a ROM, only a notice
"""
from itertools import combinations
from pathlib import Path
import sys

import numpy as np
from PIL import Image

from extract_original_art import DEFAULT_ROM, SAMUS_SLOTS, Rom, colors, enemy_art, flip, load_rom, tiles
from hud_palette import HUD_COLORS

ROOT = Path(__file__).resolve().parents[1]
SHEET = ROOT / 'res/images/enemies/torizo.png'
SOURCE, HEADER = ROOT / 'src/core/torizo_data.c', ROOT / 'inc/core/torizo_data.h'
ENEMY, BANK = 0xEEFF, 0xAA
# PAL0 in the room: the entries that do not change, in levels of the VDP, and the free ones. The last of these is for the
# eye and the first three for the body.
FIXED = {**{i: tuple(v // 32 for v in HUD_COLORS[i]) for i in (1, 3, 8, 13)},
         10: (4, 4, 5), 11: (3, 3, 4), 12: (2, 2, 2), 14: (0, 0, 1)}
FREE = 5, 6, 7, 9
LIGHT, DARK = (0x86C7, 0x86E7), (0x8707, 0x8727)  # Palettes of the statue and of the Torizo: body and far limbs.
RUBBLE_COLORS, RUBBLE_TILES = 0x8687, (0xAD, 0xB200)
EYE = 12, 13, 14  # Colors of the main palette.
# Tiles that change: name, [(address or None for blank, first tile, how many)].
PATCHES = {
    'eye_1': [(0xB279, 0xD8, 2)], 'eye_2': [(0xB2B9, 0xD8, 2)], 'eye_3': [(0xB2F9, 0xD8, 2)], 'eye_4': [(0xB339, 0xD8, 2)],
    'belly': [(0xB479, 0x30, 2), (0xB679, 0x40, 2), (0xB4B9, 0xE7, 1), (0xB6B9, 0xF7, 1)],
    'head': [(0xB4D9, 0xE5, 1), (0xB6D9, 0xF5, 1), (None, 0xC8, 4), (None, 0xD8, 4), (None, 0xE8, 2), (None, 0xF8, 2), (None, 0x9F, 1)]}
# Lists of instructions: first address and where it ends. Only the ones that face left: the port mirrors them.
LISTS = {'WAKE': (0xB8FF, 0xB949), 'WALK_A': (0xB96C, 0xB9B6), 'WALK_B': (0xB9B6, 0xBA00), 'TURN': (0xB962, 0xB96C),
         'SPIT_A': (0xBA46, 0xBA84), 'SPIT_B': (0xBA04, 0xBA42), 'WAVES_A': (0xBAF2, 0xBB56), 'WAVES_B': (0xBA88, 0xBAEC),
         'CLAW_A': (0xBBDE, 0xBC5C), 'CLAW_B': (0xBB5C, 0xBBDA), 'JUMP': (0xBC96, 0xBCAA), 'FALL': (0xBCAE, 0xBCBA),
         'RUN_TURN': (0xBD0E, 0xBD18), 'RUN_A': (0xBD18, 0xBD52), 'RUN_B': (0xBD52, 0xBD8C)}
# What an instruction does, as a flag of the drawing that comes after it.
STEP, THUD, NEAR, BACK, CRY, SPIT, WAVE, CLAW = (1 << i for i in range(8))
FLAGS = 'STEP THUD NEAR BACK CRY SPIT WAVE CLAW'.split()
ARGUMENTS = {0x8123: 1, 0x8110: 1, 0x813A: 1, 0x80ED: 1, 0x806B: 1, 0xB09C: 1, 0xC2C9: 0, 0xC2D1: 0, 0xC2D9: 1, 0xC2ED: 1, 0xC2F7: 0,
             0xC34A: 0, 0xC35B: 0, 0xC36D: 0, 0xC377: 0, 0xC3A0: 0, 0xC3CC: 1, 0xC470: 1, 0xC4E5: 1, 0xC55A: 1, 0xC567: 1,
             0xC58B: 1, 0xC5CB: 0, 0xC5E3: 1, 0xC601: 1, 0xC610: 0, 0xC618: 0, 0xC2C8: 0, 0xB271: 0, 0xB94D: 0, 0xB951: 0}
WITH = {0xC470: STEP, 0xC4E5: STEP, 0xC3CC: STEP, 0xC618: THUD, 0xC567: NEAR, 0xC58B: BACK, 0xC610: CRY, 0xC5CB: SPIT, 0xC5E3: WAVE, 0xC601: CLAW}
LOOKS = {'ORB': 0x8C70, 'WAVE_1': 0x8CE9, 'WAVE_2': 0x8CFF, 'WAVE_3': 0x8D1F}  # Drawings of what it throws, in bank 8D.
DRIP = 0x70, 0x63, 0x67, 0x6A  # Tiles of what its open belly drops, falling and on the floor, in palette 5.
SHOT_SLOTS = {3: [0, 2, 2, 10, 14] + [0] * 11, 5: SAMUS_SLOTS}  # Palettes of those drawings, in PAL2.


def signed(value, bits=16):
    return (value ^ 1 << bits - 1) - (1 << bits - 1)


def read_list(rom, start, end):
    """[drawing, ticks, flags, argument] for each drawing of a list, with its loops written out."""
    out, flags, argument, address, turns, wait = [], 0, 0, start, 0, False
    while address < end:
        word = rom.word(BANK, address)
        if word < 0x8000 or word == 0x813A:  # 813A keeps the drawing.
            ticks, drawing = (word, rom.word(BANK, address + 2)) if word < 0x8000 else (rom.word(BANK, address + 2), out[-1][0])
            out.append([drawing, ticks, flags, argument])
            flags = argument = 0
            address += 4
            continue
        value = rom.word(BANK, address + 2)
        address += 2 + 2 * ARGUMENTS[word]
        if word == 0x8123:
            turns = value
        elif word == 0x8110:
            turns -= 1
            if turns:
                address = value
        elif word in WITH:
            assert not (flags and argument and word in (0xC470, 0xC4E5, 0xC5E3, 0xC601)), f'{address:04X}: two arguments'
            flags |= WITH[word]
            if word in (0xC470, 0xC4E5, 0xC5E3, 0xC601, 0xC3CC):
                argument = value // 2 if word != 0xC5E3 else value
    return out


def drawing_parts(rom, address):
    """Components of a drawing: (x, y, address of its sprites) and its first hitbox."""
    parts, box = [], None
    for k in range(rom.word(BANK, address) & 0xFF):
        x, y, sprites, hits = (rom.word(BANK, address + 2 + 8 * k + 2 * i) for i in range(4))
        x, y = signed(x), signed(y)
        parts.append((x, y, sprites))
        if rom.word(BANK, hits) and box is None:
            left, top, right, bottom = (signed(rom.word(BANK, hits + 2 + 2 * i)) for i in range(4))
            box = x + left, y + top, x + right, y + bottom
    return parts, box


def sprites_of(rom, address):
    for k in range(rom.word(BANK, address)):
        part = address + 2 + 5 * k
        x, y, attribute = rom.word(BANK, part), rom.data[rom.at(BANK, part + 2)], rom.word(BANK, part + 3)
        yield signed(x & 0x1FF, 9), signed(y, 8), x >> 15, (attribute & 0x1FF) - 0x100, (attribute >> 9 & 7) - 1, attribute >> 14


def levels(rgb):
    return np.round(np.asarray(rgb, float) * 7 / 248)


def pick_colors(rom, used):
    """Slot of every color of the body, of the far limbs and of the rubble, and the free entries as (light, dark)."""
    light = np.concatenate([levels(colors(rom.data[rom.at(BANK, a):][:32])) for a in LIGHT])
    dark = np.concatenate([levels(colors(rom.data[rom.at(BANK, a):][:32])) for a in DARK])
    eye = list(EYE)
    body = [c for c in range(32) if used[c] and c not in eye]
    fixed = np.array(list(FIXED.values()), float)

    def cost(choice):
        """Squared distance of every color to every slot, dark ones first: they are on the screen all the fight."""
        a, b = np.array(choice), fixed
        near = ((dark[body][:, None] - np.concatenate([a[:, 0], b])) ** 2).sum(2) * 3
        return near + ((light[body][:, None] - np.concatenate([a[:, 1], b])) ** 2).sum(2)
    weight = np.sqrt(np.array([used[c] for c in body], float))
    best = None
    for triple in combinations(body, 3):
        choice = [(dark[c], light[c]) for c in triple]
        total = (cost(choice).min(1) * weight).sum()
        if best is None or total < best[0]:
            best = total, triple, choice
    names = [*FREE[:3], *FIXED]
    slots = {c: names[k] for c, k in zip(body, cost(best[2]).argmin(1))}
    slots.update({eye[0]: FREE[3], eye[1]: FREE[3], eye[2]: FREE[best[1].index(min(best[1], key=lambda c: dark[c].sum()))]})
    free = [(light[c], dark[c]) for c in best[1]] + [(light[eye[0]], dark[eye[0]])]
    return slots, free


def rubble_slots(rom, free):
    """The rubble falls before the Torizo gets its dark colors, over the light ones."""
    shades = levels(colors(rom.data[rom.at(BANK, RUBBLE_COLORS):][:32]))
    table = {**{s: free[k][0] for k, s in enumerate(FREE)}, **FIXED}
    return [0] + [min(table, key=lambda s: ((np.array(table[s]) - shade) ** 2).sum()) for shade in shades[1:]]


def cut(image):
    """16x16 cells of a square image around its centre: [(x, y, cell)], the empty ones out."""
    half = len(image) // 2
    return [(x - half, y - half, image[y:y + 16, x:x + 16]) for y in range(0, len(image), 16) for x in range(0, len(image), 16)
            if image[y:y + 16, x:x + 16].any()]


def columns(block):
    """The tiles of a sprite of the VDP go down its columns."""
    return [block[y:y + 8, x:x + 8] for x in range(0, block.shape[1], 8) for y in range(0, block.shape[0], 8)]


def c_rows(items, width=8):
    items = list(items)
    return ',\n'.join('    ' + ', '.join(items[i:i + width]) for i in range(0, len(items), width))


def build(rom):
    art, _ = enemy_art(rom, ENEMY)
    art = np.concatenate([art, np.zeros((max(0, 0x100 - len(art)), 8, 8), np.uint8)])[:0x100]
    lists = {name: read_list(rom, *span) for name, span in LISTS.items()}
    drawings = []
    for steps in [[[0xAA12]], *lists.values()]:
        drawings += [step[0] for step in steps if step[0] not in drawings and step[0] != 0xAA12 or not drawings]
    drawings = list(dict.fromkeys(drawings))
    components, frames = [], []
    for address in drawings:
        parts, box = drawing_parts(rom, address)
        for *_, sprites in parts:
            if sprites not in components:
                components.append(sprites)
        frames.append((parts, box))
    used = np.zeros(32, int)
    for component in components:
        for x, y, big, n, palette, _ in sprites_of(rom, component):
            for tile in (n, n + 1, n + 16, n + 17) if big else (n,):
                used += np.bincount(art[tile].flatten() + 16 * palette, minlength=32)
    used[[0, 16]] = 0
    slots, free = pick_colors(rom, used)
    table = np.zeros(32, np.uint8)
    for color, slot in slots.items():
        table[color] = slot
    table[[c for c in range(1, 32) if c % 16 and not table[c]]] = FREE[0]  # Colors that no drawing shows.

    cells, sheet, owners = {}, [], []  # owners: tile and palette of the original behind each tile of the sheet.

    def cell(n, palette, big):
        if (n, palette, big) not in cells:
            cells[n, palette, big] = len(sheet)
            for tile in (n, n + 16, n + 1, n + 17) if big else (n,):
                pixels = art[tile]
                sheet.append(np.where(pixels > 0, table[pixels + 16 * palette], 0))
                owners.append((tile, palette))
        return cells[n, palette, big]
    pieces, spans = [], []
    for component in components:
        first = len(pieces)
        for x, y, big, n, palette, flips in sprites_of(rom, component):
            pieces.append((x, y, cell(n, palette, big) | big << 15 | flips << 11))
        spans.append((first, len(pieces) - first))
    patches = {}
    for name, changes in PATCHES.items():
        patches[name] = []
        for address, first, count in changes:
            new = np.zeros((count, 8, 8), np.uint8) if address is None else tiles(rom.data[rom.at(BANK, address):][:32 * count])
            for k in range(count):
                for place, (tile, palette) in enumerate(owners):
                    if tile == first + k:
                        patches[name].append((place, np.where(new[k] > 0, table[new[k] + 16 * palette], 0)))
    body_tiles = len(sheet)

    # Orbs and waves, in the colors of Samus's shots (PAL2), and the pieces of the statue.
    extra, extra_spans = [], []

    def add(image):
        first = len(extra)
        for x, y, block in cut(image):
            extra.append((x, y, len(sheet) | 1 << 15))
            sheet.extend(columns(block))
        extra_spans.append((first, len(extra) - first))

    def picture(address):
        image = np.zeros((64, 64), np.uint8)
        for k in reversed(range(rom.word(0x8D, address))):
            part = address + 2 + 5 * k
            x, y, attribute = rom.word(0x8D, part), rom.data[rom.at(0x8D, part + 2)], rom.word(0x8D, part + 3)
            n = (attribute & 0x1FF) - 0x100
            block = flip(np.block([[art[n], art[n + 1]], [art[n + 16], art[n + 17]]]) if x >> 15 else art[n], attribute)
            px, py = 32 + signed(x & 0x1FF, 9), 32 + signed(y, 8)
            place = image[py:py + len(block), px:px + len(block)]
            place[block > 0] = np.array(SHOT_SLOTS[attribute >> 9 & 7], np.uint8)[block[block > 0]]
        return image
    for address in LOOKS.values():
        add(picture(address))
    rubble = np.array(rubble_slots(rom, free), np.uint8)[tiles(rom.data[rom.at(*RUBBLE_TILES):][:0x400])]
    rubble_tile = len(sheet)
    for k in range(8):
        sheet.extend(rubble[i] for i in (2 * k, 2 * k + 16, 2 * k + 1, 2 * k + 17))

    drip_tile = len(sheet)
    sheet.extend(np.array(SHOT_SLOTS[5], np.uint8)[art[n]] for n in DRIP)
    while len(sheet) % 16:
        sheet.append(np.zeros((8, 8), np.uint8))
    image = Image.fromarray(np.array(sheet, np.uint8).reshape(-1, 16, 8, 8).swapaxes(1, 2).reshape(-1, 128), 'P')
    shown = {**FIXED, **{s: free[k][1] for k, s in enumerate(FREE)}}
    image.putpalette([int(v) * 32 for i in range(16) for v in shown.get(i, (0, 0, 0))] + [0] * 720)

    def word(rgb):
        return f'0x{int(rgb[2]) << 9 | int(rgb[1]) << 5 | int(rgb[0]) << 1:03X}'
    fade = [[word(a + np.round((b - a) * step / 16)) for a, b in free] for step in range(17)]
    header = f'''/* Generated by scripts/build_torizo.py from the original ROM; do not edit. */
#ifndef MM_TORIZO_DATA_H
#define MM_TORIZO_DATA_H

#define MM_TORIZO_TILES {len(sheet)}
#define MM_TORIZO_BODY_TILES {body_tiles}
#define MM_TORIZO_RUBBLE_TILE {rubble_tile} /* Eight pieces of 16x16 of the statue. */
#define MM_TORIZO_DRIP_TILE {drip_tile} /* Falling, and three on the floor. */
#define MM_TORIZO_FADE_STEPS 17
#define MM_TORIZO_FREE_COLORS {len(FREE)}
#define MM_TORIZO_STATUE_FRAME 0
/* What a step of a list does as its drawing shows up; arg goes with STEP, WAVE and CLAW. */
enum {{ {', '.join(f'MM_TORIZO_{name} = {1 << i}' for i, name in enumerate(FLAGS))} }};
typedef struct {{ unsigned char frame, ticks, flags, arg; }} MmTorizoStep;
enum {{ {', '.join('MM_TORIZO_' + name for name in LISTS)}, MM_TORIZO_LISTS }};
enum {{ {', '.join('MM_TORIZO_LOOK_' + name for name in LOOKS)}, MM_TORIZO_LOOKS }};
enum {{ {', '.join('MM_TORIZO_PATCH_' + name.upper() for name in PATCHES)}, MM_TORIZO_PATCHES }};
/* A hardware sprite: its corner and its tile with the flips, plus bit 15 for the ones of 16x16. */
typedef struct {{ signed char x, y; unsigned short tile; }} MmTorizoPiece;
typedef struct {{ unsigned short first, count; }} MmTorizoSpan;
typedef struct {{ signed char x, y; unsigned char component; }} MmTorizoPart;
/* The parts of a drawing, the one in front first, and what a shot or Samus touches. */
typedef struct {{ unsigned short first; unsigned char count; signed char left, top, right, bottom; }} MmTorizoFrame;
typedef struct {{ unsigned short tile; unsigned long pixels[8]; }} MmTorizoPatch;

extern const MmTorizoStep *const mm_torizo_lists[MM_TORIZO_LISTS];
extern const unsigned char mm_torizo_lengths[MM_TORIZO_LISTS];
extern const MmTorizoPiece mm_torizo_pieces[{len(pieces)}], mm_torizo_look_pieces[{len(extra)}];
extern const MmTorizoSpan mm_torizo_components[{len(spans)}], mm_torizo_looks[MM_TORIZO_LOOKS], mm_torizo_patch_spans[MM_TORIZO_PATCHES];
extern const MmTorizoPart mm_torizo_parts[{sum(len(p) for p, _ in frames)}];
extern const MmTorizoFrame mm_torizo_frames[{len(frames)}];
extern const MmTorizoPatch mm_torizo_patches[{sum(map(len, patches.values()))}];
extern const unsigned char mm_torizo_slots[MM_TORIZO_FREE_COLORS]; /* Entries of PAL0. */
extern const unsigned short mm_torizo_fade[MM_TORIZO_FADE_STEPS][MM_TORIZO_FREE_COLORS]; /* From the statue to the Torizo. */
#endif
'''
    body = ['/* Generated by scripts/build_torizo.py from the original ROM; do not edit. */', '#include "core/torizo_data.h"', '']
    for name, steps in lists.items():
        body.append(f'static const MmTorizoStep list_{name.lower()}[] = {{\n' +
                    c_rows((f'{{{drawings.index(d)}, {t}, {f}, {a}}}' for d, t, f, a in steps)) + '\n};')
    body.append('const MmTorizoStep *const mm_torizo_lists[MM_TORIZO_LISTS] = {\n' + c_rows((f'list_{n.lower()}' for n in lists)) + '\n};')
    body.append('const unsigned char mm_torizo_lengths[MM_TORIZO_LISTS] = {' + ', '.join(str(len(s)) for s in lists.values()) + '};')

    def spanned(kind, name, count, rows, width=8):
        body.append(f'const {kind} {name}[{count}] = {{\n' + c_rows(rows, width) + '\n};')
    spanned('MmTorizoPiece', 'mm_torizo_pieces', len(pieces), (f'{{{x}, {y}, 0x{t:04X}}}' for x, y, t in pieces))
    spanned('MmTorizoSpan', 'mm_torizo_components', len(spans), (f'{{{a}, {b}}}' for a, b in spans))
    parts = [part for p, _ in frames for part in p]
    spanned('MmTorizoPart', 'mm_torizo_parts', len(parts), (f'{{{x}, {y}, {components.index(c)}}}' for x, y, c in parts))
    first, rows = 0, []
    for p, box in frames:
        rows.append(f'{{{first}, {len(p)}, ' + ', '.join(map(str, box or (0, 0, 0, 0))) + '}')
        first += len(p)
    spanned('MmTorizoFrame', 'mm_torizo_frames', len(frames), rows, 4)
    spanned('MmTorizoPiece', 'mm_torizo_look_pieces', len(extra), (f'{{{x}, {y}, 0x{t:04X}}}' for x, y, t in extra))
    spanned('MmTorizoSpan', 'mm_torizo_looks', 'MM_TORIZO_LOOKS', (f'{{{a}, {b}}}' for a, b in extra_spans))
    first, rows = 0, []
    for changes in patches.values():
        rows.append(f'{{{first}, {len(changes)}}}')
        first += len(changes)
    spanned('MmTorizoSpan', 'mm_torizo_patch_spans', 'MM_TORIZO_PATCHES', rows)
    longs = [(place, [sum(int(v) << 28 - 4 * i for i, v in enumerate(line)) for line in pixels]) for c in patches.values() for place, pixels in c]
    spanned('MmTorizoPatch', 'mm_torizo_patches', len(longs),
            (f'{{{place}, {{' + ', '.join(f'0x{v:08X}' for v in lines) + '}}' for place, lines in longs), 1)
    body.append('const unsigned char mm_torizo_slots[MM_TORIZO_FREE_COLORS] = {' + ', '.join(map(str, FREE)) + '};')
    spanned('unsigned short', 'mm_torizo_fade[MM_TORIZO_FADE_STEPS]', 'MM_TORIZO_FREE_COLORS', ('{' + ', '.join(row) + '}' for row in fade), 4)
    return image, header, '\n'.join(body) + '\n', free, table


def main():
    arguments = [a for a in sys.argv[1:] if a != '--check']
    path = Path(arguments[0]) if arguments else DEFAULT_ROM
    if '--check' in sys.argv and not Path(path).exists():
        print('SKIP Bomb Torizo: no original ROM to compare with')
        return
    image, header, source, free, _ = build(Rom(load_rom(path)))
    if '--check' in sys.argv:
        old = Image.open(SHEET)
        if (not np.array_equal(np.array(old), np.array(image)) or HEADER.read_text(encoding='utf-8') != header or
                SOURCE.read_text(encoding='utf-8') != source):
            sys.exit('Bomb Torizo: the art or the tables are out of date; run scripts/build_torizo.py')
        print('PASS Bomb Torizo: art, drawings and lists match the original')
        return
    image.save(SHEET, transparency=0)
    HEADER.write_text(header, encoding='utf-8', newline='\n')
    SOURCE.write_text(source, encoding='utf-8', newline='\n')
    print(f'wrote {SHEET.name}: {image.height // 8 * 16} tiles; free entries of PAL0 (statue, Torizo): '
          + ', '.join(f'{s}: {tuple(map(int, a))} {tuple(map(int, b))}' for s, (a, b) in zip(FREE, free)))


if __name__ == '__main__':
    main()
