"""Build the opening of the title: the three slow passes over the laboratory and the way back from the tank to the whole scene.

The original turns one picture into all of it, enlarged by its video chip. The Mega Drive cannot: here each pass is a
picture already enlarged, that scrolls, and the way back is a series of whole screens. Position, size and colors come from
a run of the original in Mesen (scripts/sm_opening_reference.lua), reduced by --measure to
tests/reference/super_metroid/title/opening.npz. Run it after scripts/build_title.py, whose palettes it shares.

  python scripts/build_opening.py [--measure FOLDER] [--java JAVA] [--sgdk SGDK]
  python scripts/build_opening.py --check
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image

from build_title import distance

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / 'tests/reference/super_metroid/title/opening.npz'
HEADER, SOURCE, DATA = ROOT / 'inc/opening_art.h', ROOT / 'src/opening_art.c', ROOT / 'res/images/title/opening.bin'
START = 400  # First frame of the measure.
IMAGES = 1441  # From here on there is also a picture every two frames.
PASSES = [(478, 692), (793, 941), (1041, 1259)]  # First frame of each, and the first one after it.
BLUE = 0, 2  # Passes where the original takes this from the red and the green, and only blue is left.
TAKEN = 198
BACK, BACK_END = 1441, 1819  # The way back: its frames.
PACE = (96, 4), (170, 5), (257, 6)  # How many frames each screen stays, while the size is below this: small ones change more.
LAST_STAY = 7
LIGHTS = 46, 47  # Colors of the computer screens, which change every frame.
CHUNK = 131  # Tiles sent in one VBlank: with their packed form, they fit the DMA buffer of SGDK.
NEXT = 0x8000  # In a packed map, in the place of the number: the tile after the last new one. The sign is quick to test.
PIECE = (136, 151), (121, 135)  # Lines and columns of the picture that move: the mouth of the Metroid.
SIGNED = 4096


def rgb(words):
    parts = np.stack([words & 31, words >> 5 & 31, words >> 10 & 31], -1).astype(int)
    return parts << 3 | parts >> 2


def enlarge(picture, size, x, y):
    """What the original shows in these screen columns and lines, already with the scroll."""
    at = lambda v, limit: ((v - 128) * size // 256 + 128).clip(0, limit - 1)
    return picture[np.ix_(at(y + 1, picture.shape[0]), at(x, picture.shape[1]))]


def measure(folder):
    rows = np.array([[int(v) for v in line.split(',')[:4]] for line in (folder / 'opening.csv').read_text().split()])
    size, x, y = rows[:, 1], (rows[:, 2] + SIGNED) % 8192 - SIGNED, (rows[:, 3] + SIGNED) % 8192 - SIGNED
    colors = np.fromfile(folder / 'opening-colors.bin', '<u2').reshape(-1, 128)
    pictures = []
    for vram in np.fromfile(folder / 'opening-images.bin', np.uint8).reshape(-1, 0x8000):
        tiles = vram[1::2].reshape(256, 8, 8)[vram[0::2].reshape(128, 128)]
        pictures.append(tiles.transpose(0, 2, 1, 3).reshape(1024, 1024)[:240, :256])
    (top, bottom), (left, right) = PIECE
    pieces = np.array([p[top:bottom, left:right] for p in pictures])
    whole = pictures[0].copy()
    whole[top:bottom, left:right] = 0
    for p, piece in zip(pictures, pieces):
        q = p.copy()
        q[top:bottom, left:right] = 0
        assert np.array_equal(q, whole), 'more of the picture moves'
    # What the original adds to each line, by how large the picture is: only some of the lines can tell, others follow.
    seen = {}
    for frame in range(1450, BACK_END, 10):
        shot = np.array(Image.open(folder / f'opening-{frame}.png').convert('RGB')).astype(int)
        i = frame - 2 - START  # The picture of a capture is two frames old.
        flat = rgb(colors[i])[enlarge(pictures[(frame - 2 - IMAGES) // 2], size[i], np.arange(256) + x[i], np.arange(224) + y[i])]
        line = np.full(224, np.nan)
        for v in range(224):
            for c in (1, 2):
                sure = (shot[v, :, c] > 0) & (shot[v, :, c] < 255) & (flat[v, :, c] > 0)
                if sure.any():
                    values, times = np.unique(shot[v, sure, c] - flat[v, sure, c], return_counts=True)
                    line[v] = values[times.argmax()]
                    break
        known = np.nonzero(~np.isnan(line))[0]
        seen.setdefault(int(size[i]) >> 4, []).append(np.interp(np.arange(224), known, line[known]))
    glow = np.array([np.median(seen[k], 0) if k in seen else np.zeros(224) for k in range(16)]).round().astype(np.int16)
    for k in range(16):
        if k not in seen:
            glow[k] = glow[min(seen, key=lambda s: abs(s - k))]
    REFERENCE.parent.mkdir(parents=True, exist_ok=True)
    np.savez_compressed(REFERENCE, picture=whole, pieces=pieces.astype(np.uint8), glow=glow, colors=colors[:, :112],
                        size=size.astype(np.int16), x=x.astype(np.int16), y=y.astype(np.int16))


def cut(pixels):
    """8x8 pieces of a picture, row by row."""
    height, width = pixels.shape
    return pixels.reshape(height // 8, 8, width // 8, 8).swapaxes(1, 2).reshape(-1, 8, 8)


class Tiles:
    """Tiles without repetition, mirrored ones included."""
    def __init__(self):
        self.list, self.table = [], {}

    def word(self, tile, bank=0):
        for flips in range(4):
            found = self.table.get(tile[::-1 if flips & 2 else 1, ::-1 if flips & 1 else 1].tobytes())
            if found is not None:
                return bank << 13 | flips << 11 | found
        self.table[tile.tobytes()] = len(self.list)
        self.list.append(tile)
        return bank << 13 | len(self.list) - 1


def nearest_level(pixels):
    """Without the pattern of the still scene: in a picture that moves it shimmers, and it doubles the size."""
    step = np.rint(pixels / 255 * 7).astype(int)
    return step[..., 0] * 64 + step[..., 1] * 8 + step[..., 2]


def vdp(level):
    return (level >> 6) << 1 | (level >> 3 & 7) << 5 | (level & 7) << 9


def one_pass(data, i):
    """A pass: its map, its tiles, two palettes (the lights on and off) and where the screen starts and ends."""
    first, end = (frame - START for frame in PASSES[i])
    x, y = data['x'][first:end], data['y'][first:end]
    left, top = int(x.min()), int(y.min())
    width, height = (-(-int(v.max() - v.min() + room) // 8) * 8 for v, room in ((x, 256), (y, 224)))
    shown = enlarge(data['picture'], int(data['size'][first]), np.arange(width) + left, np.arange(height) + top)
    slots, colors = {}, [[0], [0]]
    index = np.zeros_like(shown)
    for entry in np.unique(shown):
        pair = []
        for frame in (first, first + 1):
            color = rgb(data['colors'][frame])[entry]
            if i in BLUE:
                color = color - [TAKEN, TAKEN, 0]
            level = np.rint(color.clip(0, 255) / 255 * 7).astype(int)
            pair.append(int(level[0] << 6 | level[1] << 3 | level[2]))
        pair = tuple(sorted(pair, reverse=True)) if entry in LIGHTS else (pair[0],) * 2
        if pair == (0, 0):
            continue
        if pair not in slots:
            slots[pair] = len(slots) + 1
            for k in range(2):
                colors[k].append(pair[k])
        index[shown == entry] = slots[pair]
    assert len(slots) < 16, f'pass {i}: {len(slots)} colors'
    tiles = Tiles()
    tiles.word(np.zeros((8, 8), index.dtype))
    cells = [tiles.word(tile) for tile in cut(index)]
    move = [int(np.sign(v[-1] - v[0])) for v in (x, y)]
    print(f'pass {i}: {width}x{height}, {len(tiles.list)} tiles, {len(slots)} colors')
    return {'cells': cells, 'tiles': tiles.list, 'colors': [[vdp(c) for c in row] + [0] * (16 - len(row)) for row in colors],
            'columns': width // 8, 'rows': height // 8, 'x': int(x[0]) - left, 'y': int(y[0]) - top, 'move': move}


def title_palettes():
    text = re.search(r'title_colors\[64\] = \{(.*?)\}', (ROOT / 'src/title_art.c').read_text(encoding='utf-8'), re.S).group(1)
    words = [int(v, 16) for v in re.findall(r'0x\w+', text)]
    level = lambda w: (w >> 1 & 7) << 6 | (w >> 5 & 7) << 3 | (w >> 9 & 7)
    # The entry of the black text is only for the text: 0 is black already.
    return {bank: np.array([level(words[bank * 16 + i]) for i in range(16)]) for bank in (0, 2, 3)}


def by_column(values):
    """From row by row to column by column: a tile then follows the one above it, and often starts with its last line."""
    return [values[y * 32 + x] for x in range(32) for y in range(28)]


def way_back_frames(data):
    frames = [BACK]
    while frames[-1] < BACK_END:
        size = int(data['size'][frames[-1] - START])
        frames.append(min(BACK_END, frames[-1] + next(stay for limit, stay in PACE if size < limit)))
    return frames


def way_back(data):
    """The screens of the way back, in the palettes of the title, and what they look like."""
    banks = title_palettes()
    every = np.arange(512)
    nearest = {b: distance(every[:, None], colors[None]) for b, colors in banks.items()}
    slot = {b: d.argmin(1) for b, d in nearest.items()}
    error = {b: d.min(1) for b, d in nearest.items()}
    (top, bottom), (left, right) = PIECE
    screens = []
    for frame in way_back_frames(data):
        i = frame - START
        picture = data['picture'].copy()
        picture[top:bottom, left:right] = data['pieces'][(frame - IMAGES) // 2]
        size = int(data['size'][i])
        colors = rgb(data['colors'][i])
        colors[list(LIGHTS)] = (rgb(data['colors'][i])[list(LIGHTS)] + rgb(data['colors'][i + 1])[list(LIGHTS)]) // 2
        pixels = colors[enlarge(picture, size, np.arange(256) + int(data['x'][i]), np.arange(224) + int(data['y'][i]))]
        pixels[..., 1:] += data['glow'][min(size, 255) >> 4][:, None, None]
        grid = np.array(by_column(cut(nearest_level(pixels.clip(0, 255)))))
        costs = np.stack([error[b][grid].sum((1, 2)) for b in banks], 1)
        tiles, cells = Tiles(), []
        tiles.word(np.zeros((8, 8), np.uint8))
        for tile, bank in zip(grid, np.array(list(banks))[costs.argmin(1)]):
            drawn = slot[bank][tile].astype(np.uint8)
            cells.append(tiles.word(drawn, int(bank) if drawn.any() else 0))
        screens.append((cells, tiles.list))
    print(f'way back: {len(screens)} screens, {max(len(t) for _, t in screens)} tiles at most, {sum(len(t) for _, t in screens)} in all')
    return screens


def packed_tiles(tiles):
    """For each tile, a byte that tells which of its 8 lines differ from the one above (the first one, from the last of
    the tile before); then those lines. Enlarged pictures repeat many."""
    masks, lines, above = bytearray(), bytearray(), bytes(4)
    for tile in tiles:
        mask = 0
        for y, line in enumerate((np.asarray(tile)[:, 0::2] << 4 | np.asarray(tile)[:, 1::2]).astype(np.uint8)):
            line = line.tobytes()
            if line != above:
                mask |= 0x80 >> y
                lines += line
            above = line
        masks.append(mask)
    return bytes(masks + bytes(len(masks) & 1) + lines)


def packed_map(cells):
    """Most cells show a tile for the first time: they all get the same number, which packs well."""
    out, following = [], 1  # Tile 0 is the empty one.
    for word in cells:
        if word & 0x7FF == following:
            following += 1
            word = word & ~0x7FF | NEXT
        out.append(word)
    return np.array(out, '>u2').tobytes()


def pack(blocks, java, jar):
    """Each block as the console unpacks it, checked by unpacking it here."""
    with tempfile.TemporaryDirectory() as folder:
        def one(item):
            i, block = item
            source, packed, back = (Path(folder) / f'{i}.{k}' for k in ('raw', 'lz4w', 'back'))
            source.write_bytes(block)
            for command in (('p', source, packed), ('u', packed, back)):
                subprocess.run([java, '-jar', jar, *map(str, command), 'silent'], check=True, capture_output=True)
            assert back.read_bytes()[:len(block)] == block, f'block {i} does not unpack'
            data = packed.read_bytes()
            return data + bytes(len(data) & 1)
        with ThreadPoolExecutor(min(6, max(1, (os.cpu_count() or 2) // 2))) as pool:
            return list(pool.map(one, enumerate(blocks)))


def rows(values, form='0x%04X', size=16):
    return ',\n    '.join(', '.join(form % v for v in values[i:i + size]) for i in range(0, len(values), size))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--measure', type=Path, metavar='FOLDER')
    parser.add_argument('--check', action='store_true', help='compare with the versioned files, without packing them again')
    parser.add_argument('--java', default='java')
    parser.add_argument('--sgdk', default=os.environ.get('GDK', 'D:/apps/sgdk'))
    parser.add_argument('--preview', type=Path, metavar='FOLDER', help='also write some of the screens as pictures')
    args = parser.parse_args()
    if args.measure:
        measure(args.measure)
    data = dict(np.load(REFERENCE))
    passes, screens = [one_pass(data, i) for i in range(len(PASSES))], way_back(data)
    # The blocks: the tiles of each pass, and for each screen its map, a frame, and then its tiles.
    blocks, counts = [], []
    chunks = lambda tiles: [packed_tiles(tiles[i:i + CHUNK]) for i in range(0, len(tiles), CHUNK)]
    chunk_sizes = lambda tiles: [len(tiles[i:i + CHUNK]) for i in range(0, len(tiles), CHUNK)]
    for p in passes:
        p['first'] = len(blocks)
        blocks += chunks(p['tiles'])
        counts += chunk_sizes(p['tiles'])
    screens_at = []
    frames = way_back_frames(data)
    stays = [b - a for a, b in zip(frames, frames[1:])] + [LAST_STAY]
    for cells, tiles in screens:
        screens_at.append(len(blocks))
        whole = packed_map(cells)
        blocks.append(whole)
        counts.append(0)
        blocks += chunks(tiles)
        counts += chunk_sizes(tiles)
    screens_at.append(len(blocks))
    assert all(b - a <= stay for a, b, stay in zip(screens_at[1:], screens_at[2:], stays)), 'a screen is not ready in time'
    if args.preview:
        args.preview.mkdir(parents=True, exist_ok=True)
        look = [vdp(int(c)) for c in np.concatenate([title_palettes().get(b, np.zeros(16, int)) for b in range(4)])]
        for name, cells, tiles, columns, colors in [(f'pass-{i}', p['cells'], p['tiles'], p['columns'], p['colors'][0]) for i, p in enumerate(passes)] + \
                [(f'back-{i:02d}', c, t, 32, look) for i, (c, t) in enumerate((np.reshape(c, (32, 28)).T.ravel(), t) for c, t in screens) if i % 8 == 0 or i == len(screens) - 1]:
            table = np.array([[(c >> s & 7) * 36 for s in (1, 5, 9)] for c in colors], np.uint8)
            out = np.zeros((len(cells) // columns * 8, columns * 8, 3), np.uint8)
            for i, w in enumerate(cells):
                tile = tiles[w & 0x7FF][::-1 if w & 0x1000 else 1, ::-1 if w & 0x800 else 1]
                out[i // columns * 8:i // columns * 8 + 8, i % columns * 8:i % columns * 8 + 8] = table[(w >> 13) * 16 + tile]
            Image.fromarray(out).save(args.preview / f'{name}.png')
    source_hash = hashlib.sha256(b''.join(blocks) + repr([(p['cells'], p['colors'], p['x'], p['y'], p['move']) for p in passes]).encode()).hexdigest()
    if args.check:
        text = SOURCE.read_text(encoding='utf-8')
        packed_hash = hashlib.sha256(DATA.read_bytes()).hexdigest()
        if source_hash not in text or packed_hash not in text:
            sys.exit('The opening differs from its source; run scripts/build_opening.py')
        print('opening: art up to date')
        return
    packed = pack(blocks, args.java, f'{args.sgdk}/bin/lz4w.jar')
    data_out = b''.join(packed)
    offsets = [sum(len(p) for p in packed[:i]) for i in range(len(packed))]
    note = '/* Generated by scripts/build_opening.py. */\n'
    header = note + f'''#ifndef OPENING_ART_H
#define OPENING_ART_H
#include <genesis.h>

#define OPENING_PASSES {len(passes)}
#define OPENING_SCREENS {len(screens)}
#define OPENING_PASS_TILES {max(len(p['tiles']) for p in passes)} /* At most. */
#define OPENING_SCREEN_TILES {max(len(t) for _, t in screens)}
#define OPENING_CHUNK_TILES {CHUNK} /* In each block of tiles, but the last of its picture. */
#define OPENING_BLOCK_BYTES {max(map(len, blocks))} /* The largest one, unpacked. */
#define OPENING_NEXT_TILE 0x{NEXT:X} /* In a word of the map of a screen: the tile after the last new one, counted from 1. */
/* A picture larger than the screen, that scrolls a pixel and a half a frame: x and y are where the screen starts, in
   pixels, dx and dy which way it goes. The two palettes are the ones of the computers on and off. */
typedef struct {{ const u16 *cells; u16 columns, rows; s16 x, y, dx, dy; u16 frames, first_block, blocks; u16 colors[2][16]; }} OpeningPass;

extern const OpeningPass opening_passes[OPENING_PASSES];
/* First block of each screen of the way back: its map, column by column, and then its tiles; one more at the end. */
extern const u16 opening_screens[OPENING_SCREENS + 1];
extern const u8 opening_stays[OPENING_SCREENS]; /* Frames each one is shown: at least as many as the blocks of the next. */
/* Where each block starts in opening_blocks, and its tiles; none in a map. */
extern const u32 opening_offsets[{len(blocks)}];
extern const u16 opening_tiles[{len(blocks)}];
#endif
'''
    source = note + f'/* Source {source_hash}\n   Packed {hashlib.sha256(data_out).hexdigest()} */\n#include "opening_art.h"\n\n'
    items = []
    for i, p in enumerate(passes):
        source += f'static const u16 pass_{i}[] = {{\n    {rows(p["cells"])}\n}};\n'
        blocks_of = -(-len(p['tiles']) // CHUNK)
        items.append(f'    {{pass_{i}, {p["columns"]}, {p["rows"]}, {p["x"]}, {p["y"]}, {p["move"][0]}, {p["move"][1]}, {PASSES[i][1] - PASSES[i][0]}, '
                     f'{p["first"]}, {blocks_of}, {{{{{", ".join("0x%03X" % c for c in p["colors"][0])}}},\n     {{{", ".join("0x%03X" % c for c in p["colors"][1])}}}}}}}')
    source += 'const OpeningPass opening_passes[OPENING_PASSES] = {\n' + ',\n'.join(items) + '\n};\n'
    source += f'const u16 opening_screens[OPENING_SCREENS + 1] = {{\n    {rows(screens_at, "%d")}\n}};\n'
    source += f'const u8 opening_stays[OPENING_SCREENS] = {{\n    {rows(stays, "%d")}\n}};\n'
    source += f'const u32 opening_offsets[{len(blocks)}] = {{\n    {rows(offsets, "%d")}\n}};\n'
    source += f'const u16 opening_tiles[{len(blocks)}] = {{\n    {rows(counts, "%d")}\n}};\n'
    HEADER.write_text(header, encoding='utf-8', newline='\n')
    SOURCE.write_text(source, encoding='utf-8', newline='\n')
    DATA.write_bytes(data_out)
    print(f'opening: {len(blocks)} blocks, {len(data_out)} bytes')


if __name__ == '__main__':
    main()
