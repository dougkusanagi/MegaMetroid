"""Build the title screen: the laboratory of the original, its animation and our own lettering.

The scene comes from a run of the original in Mesen (scripts/sm_title_reference.lua), reduced by --measure to
tests/reference/super_metroid/title/title.npz. The original logo, its trademark sign and the copyright line are not
used: what they cover comes from the picture in its video memory.
"""
import argparse
from collections import Counter
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageDraw

from build_pause import NAME_FONT

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / 'tests/reference/super_metroid/title/title.npz'
OUT = ROOT / 'res/images/title'
HEADER, SOURCE = ROOT / 'inc/title_art.h', ROOT / 'src/title_art.c'
SIZE = (256, 224)
# Of the captures: the scene is whole and still from CLEAN on, with the logo still black; the animation is read from
# FIRST to LAST. In screen pixels, what moves: the tank with the Metroid, and each of the two screens.
CLEAN, FIRST, LAST = 1822, 1890, 2700
LOGO = (40, 14, 226, 82)
PARTS = {'tank': (112, 104, 144, 168), 'left': (56, 136, 88, 168), 'right': (168, 136, 208, 168)}
# Entries of PAL0, PAL2 and PAL3 the scene can use. 0 is black everywhere; the text has 1 and 3 of the last two.
BANKS = {0: range(1, 16), 2: [2, *range(4, 16)], 3: [2, *range(4, 16)]}
LETTERING = (208, 80)
NOTICE = 'PROJETO DE FÃ, NÃO OFICIAL'  # In narrow letters, to stay on the floor and off the scene.
TEXT_DARK, TEXT_LIGHT = 1, 3
SCALE = 8  # Supersampling of the lettering.
# Centre lines of each letter in a 10x14 box.
GLYPHS = {
    'M': [[(0, 14), (0, 0), (5, 8), (10, 0), (10, 14)]],
    'E': [[(9, 0), (0, 0), (0, 14), (9, 14)], [(0, 7), (7, 7)]],
    'G': [[(10, 0), (2, 0), (0, 2), (0, 12), (2, 14), (10, 14), (10, 7), (6, 7)]],
    'A': [[(0, 14), (0, 3), (3, 0), (7, 0), (10, 3), (10, 14)], [(0, 9), (10, 9)]],
    'T': [[(0, 0), (10, 0)], [(5, 0), (5, 14)]],
    'R': [[(0, 14), (0, 0), (8, 0), (10, 2), (10, 5), (8, 7), (0, 7)], [(5, 7), (10, 14)]],
    'O': [[(2, 0), (8, 0), (10, 2), (10, 12), (8, 14), (2, 14), (0, 12), (0, 2), (2, 0), (4, 0)]],
    'I': [[(0, 0), (0, 14)]],
    'D': [[(0, 0), (6, 0), (10, 4), (10, 10), (6, 14), (0, 14), (0, 0), (2, 0)]],
}
RAMP = [(252, 252, 108), (252, 216, 36), (252, 180, 0), (252, 144, 0), (252, 108, 0), (252, 72, 0), (216, 36, 0)]
EDGE, SIDE_LIGHT, SIDE = (252, 252, 252), (144, 0, 36), (72, 0, 72)


def save_ready(index, palette):
    image = Image.fromarray(index, 'P')
    image.putpalette(palette + [0] * (768 - len(palette)))
    return image


def measure(folder):
    """Reduces the captures and the video memory of a run to what the screen needs."""
    shot = lambda frame: np.array(Image.open(folder / f'title-{frame:04d}.png').convert('RGB'))
    vram, colors = np.fromfile(folder / 'title-vram.bin', np.uint8), np.fromfile(folder / 'title-cgram.bin', '<u2')
    tiles = vram[1:0x8000:2].reshape(256, 8, 8)[vram[0:0x8000:2].reshape(128, 128)]
    picture = colors[tiles.transpose(0, 2, 1, 3).reshape(1024, 1024)[1:SIZE[1] + 1, :SIZE[0]]]
    scene = shot(CLEAN)
    # The original adds a gradient to the picture, a color for each line: what a color became beside the logo is what
    # it is behind it, or in the nearest line that has it.
    left, top, right, bottom = LOGO
    seen = []
    for y in range(SIZE[1]):
        out = np.ones(SIZE[0], bool)
        if top <= y < bottom:
            out[left:right] = False
        seen.append(dict(zip(picture[y, out].tolist(), scene[y, out].tolist())))
    for y in range(top, bottom):
        for x in range(left, right):
            color = int(picture[y, x])
            near = min((v for v in range(SIZE[1]) if color in seen[v]), key=lambda v: abs(v - y))
            scene[y, x] = seen[near][color]
    data = {'scene': scene}
    frames = {frame: shot(frame) for frame in range(FIRST, LAST + 1, 2)}
    for name, (left, top, right, bottom) in PARTS.items():
        states, index, steps = [], {}, []
        for frame in frames.values():
            crop = frame[top:bottom, left:right]
            state = index.setdefault(crop.tobytes(), len(index))
            if state == len(states):
                states.append(crop)
            if steps and steps[-1][0] == state:
                steps[-1][1] += 2
            else:
                steps.append([state, 2])
        data[name], data[name + '_steps'] = np.array(states), np.array(steps[:-1], np.uint8)
        print(name, len(states), 'drawings', len(steps), 'steps')
    REFERENCE.parent.mkdir(parents=True, exist_ok=True)
    np.savez_compressed(REFERENCE, **data)


def levels(pixels, top=0):
    """The 512 colors of the Mega Drive, with a 2x2 pattern where the original is halfway between two of them."""
    pattern = np.array([[-3, 1], [3, -1]]) / 16
    y, x = np.indices(pixels.shape[:2])
    step = np.clip(np.rint(pixels / 255 * 7 + pattern[(y + top) & 1, x & 1][..., None] * 1.5), 0, 7).astype(int)
    step[pixels < 12] = 0  # Black stays clean.
    return step[..., 0] * 64 + step[..., 1] * 8 + step[..., 2]


def distance(a, b):
    a, b = (np.stack([v >> 6, v >> 3 & 7, v & 7], -1) for v in (np.asarray(a), np.asarray(b)))
    return ((a - b) ** 2 * (3, 4, 2)).sum(-1)


def reduce_colors(counts, size, fixed):
    """Up to size colors, besides the fixed ones, merging the pair that changes the picture least."""
    colors = sorted(c for c in counts if c not in fixed)
    if len(colors) <= size:
        return colors
    # Keep the original tie order. Only the two merged rows and the removed column change.
    weights = np.array([counts[c] for c in colors], float)
    others = np.array(colors + fixed)
    distances = distance(others[:len(colors), None], others[None]).astype(float)
    np.fill_diagonal(distances, np.inf)
    cost = distances * weights[:, None]
    for _ in range(len(colors) - size):
        gone, into = np.unravel_index(cost.argmin(), cost.shape)
        weights_gone = weights[gone]
        weights[gone] = 0
        cost[gone] = np.inf
        distances[:, gone] = cost[:, gone] = np.inf
        if into < len(colors):
            weights[into] += weights_gone
            cost[into] = distances[into] * weights[into]
    return [c for c, weight in zip(colors, weights) if weight]


def share_colors(amounts, shades, weight, fixed, bank_of):
    """Which bank each cell uses, and their colors: they follow each other until nothing changes."""
    shades = np.array(shades)
    for _ in range(12):
        banks = {}
        for bank, slots in BANKS.items():
            total = (amounts[bank_of == bank] * weight[bank_of == bank, None]).sum(0)
            left = {int(c): float(n) for c, n in zip(shades, total) if n}
            banks[bank] = np.array(fixed[bank] + reduce_colors(left, len(slots), fixed[bank]), int)
        errors = np.stack([amounts @ distance(shades[:, None], banks[b][None]).min(1) for b in banks], 1) * weight[:, None]
        new = np.array(list(banks))[errors.argmin(1)]
        if (new == bank_of).all():
            break
        bank_of = new
    return errors.min(1).sum(), bank_of, banks


def scene():
    """Tiles, their map and the palettes of the scene, and the cells of each drawing of what moves."""
    data = np.load(REFERENCE)
    split = lambda codes: codes.reshape(codes.shape[0] // 8, 8, -1, 8).swapaxes(1, 2)
    grid = split(levels(data['scene'].astype(float)))
    cells = [grid[y, x] for y in range(28) for x in range(32)]
    spots = {}
    for name, (left, top, right, bottom) in PARTS.items():
        for state, pixels in enumerate(data[name]):
            part = split(levels(pixels.astype(float), top))
            spots[name, state] = range(len(cells), len(cells) + part.shape[0] * part.shape[1])
            cells += [part[y, x] for y in range(part.shape[0]) for x in range(part.shape[1])]
    cells = np.array(cells)
    counts = [Counter(c.ravel().tolist()) for c in cells]
    weight = np.array([1] * 896 + [0.5] * (len(cells) - 896))
    weight[24 * 32:26 * 32] = 6  # The crystals: the wrong tone around them shows as a block.
    fixed = {0: [0], 2: [0, 511], 3: [0, 7 * 64 + 6 * 8 + 1]}
    shades = sorted({color for cell in counts for color in cell})
    amounts = np.array([[cell[color] for color in shades] for cell in counts])
    best = None
    for seed in range(12):  # The result depends on where it starts: keep the closest of many.
        result = share_colors(amounts, shades, weight, fixed, np.random.default_rng(seed).choice(list(BANKS), len(cells)))
        if best is None or result[0] < best[0]:
            best = result
    error, bank_of, banks = best
    print(f'error of the scene: {error:.0f}')
    slots = {b: [0] + ([3] if b else []) + list(BANKS[b]) for b in BANKS}
    tiles, table, words = [np.zeros((8, 8), np.uint8)], {}, []
    table[tiles[0].tobytes()] = (0, 0)
    for cell, bank in zip(cells, bank_of):
        tile = np.array(slots[bank], np.uint8)[distance(cell[..., None], banks[bank]).argmin(-1)]
        for flips in range(4):
            turned = tile[::-1 if flips & 2 else 1, ::-1 if flips & 1 else 1]
            if turned.tobytes() in table:
                break
        else:
            flips = 0
            table[tile.tobytes()] = len(tiles), 0
            tiles.append(tile)
            turned = tile
        words.append(int(bank) << 13 | flips << 11 | table[turned.tobytes()][0])
    palettes = {b: [0] * 16 for b in BANKS}
    for b in BANKS:
        for slot, color in zip(slots[b], banks[b]):
            palettes[b][slot] = int(color)
    return np.array(tiles), words, palettes, spots, data


def word(text, width, height, stroke, gap):
    """Mask of a word, supersampled: upright letters of the same width, except the I."""
    widths = [stroke if c == 'I' else width for c in text]
    mask = Image.new('L', (sum(widths) + gap * (len(text) - 1), height))
    draw, x = ImageDraw.Draw(mask), 0
    for c, w in zip(text, widths):
        half = stroke / 2
        for line in GLYPHS[c]:
            points = [(x + half + px / 10 * (w - stroke), half + py / 14 * (height - stroke)) for px, py in line]
            draw.line(points, fill=255, width=stroke, joint='curve')
            for px, py in (points[0], points[-1]):
                draw.rectangle((px - half, py - half, px + half - 1, py + half - 1), fill=255)
        x += w + gap
    return mask


def lettering():
    S = SCALE
    full = Image.new('L', (LETTERING[0] * S, LETTERING[1] * S))
    for text, width, height, stroke, gap, top in (('MEGA', 24, 25, 7, 4, 2), ('METROID', 27, 38, 8, 3, 31)):
        mask = word(text, width * S, height * S, stroke * S, gap * S)
        full.paste(mask, ((full.width - mask.width) // 2 - S * 2, top * S))
    # The whole sign leans and opens towards its foot.
    w, h = full.size
    full = full.transform(full.size, Image.Transform.QUAD,
                          (-w * 0.07, 0, 0, h, w, h, w * 1.07, 0), Image.Resampling.BICUBIC)
    face = np.array(full.resize(LETTERING, Image.Resampling.BOX)) > 127
    index = np.zeros(LETTERING[::-1], 'uint8')

    def shifted(dx, dy):
        out = np.zeros_like(face)
        out[dy:, dx:] = face[:face.shape[0] - dy, :face.shape[1] - dx]
        return out
    for depth in range(6, 0, -1):
        index[shifted(depth // 2, depth)] = len(RAMP) + (2 if depth > 3 else 1)
    rows = np.zeros(LETTERING[1], int)
    ramp_of = lambda y, top, height: min(len(RAMP) - 1, max(0, (y - top) * len(RAMP) // height))
    for y in range(LETTERING[1]):
        rows[y] = ramp_of(y, 2, 25) if y < 29 else ramp_of(y, 31, 38)
    for y, x in zip(*np.nonzero(face)):
        step = rows[y]
        # A checkerboard row between two tones, as in the art of the time.
        if y + 1 < LETTERING[1] and rows[y + 1] > step and (x + y) & 1:
            step = rows[y + 1]
        above = y == 0 or not face[y - 1, x]
        index[y, x] = len(RAMP) + 3 if above else step + 1
    palette = [0, 0, 0]
    for color in RAMP + [SIDE_LIGHT, SIDE, EDGE]:
        palette += color
    return save_ready(index, palette)


def notice():
    """The line at the foot, outlined: a picture of two rows of tiles, with the entries the text has."""
    shapes, x = [], 1
    for c in NOTICE:
        if c == ',':
            shape = np.array([[0, 0]] * 4 + [[0, 1], [1, 0]], bool)
        else:
            shape = np.array([[p == '#' for p in row] for row in NAME_FONT[{'Ã': 'A'}.get(c, c)].split()])
        shapes.append((c, x, shape))
        x += shape.shape[1] + 1
    width = -(-(x + 1) // 8) * 8
    light = np.zeros((16, width), bool)
    for c, x, shape in shapes:
        x += (width - shapes[-1][1] - shapes[-1][2].shape[1]) // 2
        light[4:4 + shape.shape[0], x:x + shape.shape[1]] |= shape
        if c == 'Ã':
            light[2, x + 1] = light[2, x + 3] = light[1, x + 2] = True
            light[2, x], light[1, x + 1], light[2, x + 1], light[1, x + 3], light[2, x + 3], light[2, x + 2], light[1, x + 2] = 1, 1, 0, 1, 0, 1, 0
    padded = np.pad(light, 1)
    around = np.zeros_like(light)
    for dy in (0, 1, 2):
        for dx in (0, 1, 2):
            around |= padded[dy:dy + 16, dx:dx + width]
    return save_ready(np.where(light, TEXT_LIGHT, np.where(around, TEXT_DARK, 0)).astype(np.uint8), [0, 0, 0, 0, 0, 0, 0, 0, 0, 252, 252, 252])


def preview(tiles, words, palettes):
    image = np.zeros((*SIZE[::-1], 3), np.uint8)
    for i, word in enumerate(words[:896]):
        tile = tiles[word & 0x7FF][::-1 if word & 0x1000 else 1, ::-1 if word & 0x800 else 1]
        color = np.array(palettes[word >> 13])[tile]
        image[i // 32 * 8:i // 32 * 8 + 8, i % 32 * 8:i % 32 * 8 + 8] = np.stack([color >> 6, color >> 3 & 7, color & 7], -1) * 36
    return image


def code(tiles, words, palettes, spots, data):
    """The map, the palettes and the steps of the animation, as C."""
    vdp = lambda c: (c >> 6) << 1 | (c >> 3 & 7) << 5 | (c & 7) << 9
    rows = lambda values, form='0x%04X': ',\n    '.join(', '.join(form % v for v in values[i:i + 16]) for i in range(0, len(values), 16))
    note = '/* Generated by scripts/build_title.py. */\n'
    header = note + f"""#ifndef TITLE_ART_H
#define TITLE_ART_H
#include <genesis.h>

#define TITLE_TILES {len(tiles)}
#define TITLE_PARTS {len(PARTS)}
/* What moves on the screen: its place in cells, the map of each drawing, and pairs of drawing and frames. */
typedef struct {{ u8 x, y, columns, rows; const u16 *cells; const u8 *steps; u16 step_count; }} TitlePart;

extern const u16 title_map[32 * 28];
extern const u16 title_colors[64]; /* PAL1 is the lettering's. */
extern const TitlePart title_parts[TITLE_PARTS];
#endif
"""
    colors = [vdp(c) for b in range(4) for c in palettes.get(b, [0] * 16)]
    source = note + f'#include "title_art.h"\n\nconst u16 title_map[32 * 28] = {{\n    {rows(words[:896])}\n}};\n'
    source += f'const u16 title_colors[64] = {{\n    {rows(colors)}\n}};\n'
    parts = []
    for name, (left, top, right, bottom) in PARTS.items():
        cells = [words[i] for state in range(len(data[name])) for i in spots[name, state]]
        steps = data[name + '_steps'].ravel().tolist()
        source += f'static const u16 {name}_cells[] = {{\n    {rows(cells)}\n}};\nstatic const u8 {name}_steps[] = {{\n    {rows(steps, "%d")}\n}};\n'
        parts.append(f'    {{{left // 8}, {top // 8}, {(right - left) // 8}, {(bottom - top) // 8}, {name}_cells, {name}_steps, {len(steps) // 2}}}')
    source += 'const TitlePart title_parts[TITLE_PARTS] = {\n' + ',\n'.join(parts) + '\n};\n'
    return header, source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='compare with the versioned files instead of writing them')
    parser.add_argument('--measure', type=Path, metavar='FOLDER', help='read the captures of scripts/sm_title_reference.lua')
    parser.add_argument('--preview', type=Path, help='also write the scene as the console shows it')
    args = parser.parse_args()
    if args.measure:
        measure(args.measure)
    OUT.mkdir(parents=True, exist_ok=True)
    tiles, words, palettes, spots, data = scene()
    # A sheet of tiles in order, 32 to a row.
    sheet = np.zeros((-(-len(tiles) // 32) * 32, 8, 8), np.uint8)
    sheet[:len(tiles)] = tiles
    sheet = save_ready(sheet.reshape(-1, 32, 8, 8).swapaxes(1, 2).reshape(-1, 256), [v * 17 for i in range(16) for v in (i, i, i)])
    for name, image in (('scene', sheet), ('lettering', lettering()), ('notice', notice())):
        path = OUT / f'{name}.png'
        if args.check:
            old = Image.open(path)
            if old.tobytes() != image.tobytes() or old.getpalette()[:48] != image.getpalette()[:48]:
                sys.exit(f'{path.relative_to(ROOT)} differs from its source; run scripts/build_title.py')
        else:
            image.save(path)
    for path, text in zip((HEADER, SOURCE), code(tiles, words, palettes, spots, data)):
        if args.check:
            if path.read_text(encoding='utf-8') != text:
                sys.exit(f'{path.relative_to(ROOT)} differs from its source; run scripts/build_title.py')
        else:
            path.write_text(text, encoding='utf-8', newline='\n')
    if args.preview:
        Image.fromarray(preview(tiles, words, palettes)).save(args.preview)
    print(f'title: {len(tiles)} tiles')


if __name__ == '__main__':
    main()
