"""Build the title screen: the laboratory of the original (sheet 148611) and our own lettering.

The original logo, its trademark sign and the copyright line are not used. What they cover is rebuilt from the
unlit copy of the same scene on the sheet, with the colors the two copies pair up everywhere else, and from the
scene's own symmetry and vertical pipes.
"""
import argparse
from collections import Counter, defaultdict
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
SHEET = ROOT / 'res/images/referencias-spriters-resource/148611-title-screen.png'
OUT = ROOT / 'res/images/title'
SIZE = (256, 224)
LIT, UNLIT = (265, 245), (265, 1)
# In screen pixels: the logo, and the copyright line, which the unlit copy also shows.
LOGO, COPYRIGHT = (40, 14, 226, 82), (84, 189, 172, 203)
PIPES = (97, 159)  # Columns of the pipes behind the copyright line.
LETTERING = (208, 80)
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


def quantize(pixels, count):
    """Index image over count colors of the Mega Drive (3 bits a channel); index 0 stays black."""
    step = np.clip(np.rint(pixels.astype(float) / 255 * 7), 0, 7).astype(int)
    codes = step[..., 0] * 64 + step[..., 1] * 8 + step[..., 2]
    used = Counter(codes.ravel().tolist())
    colors = {c: np.array([c >> 6, c >> 3 & 7, c & 7]) for c in used}
    alias = {c: c for c in used}
    # Merge the pair that changes the picture least, until the bank is enough.
    while len(set(alias.values()) | {0}) > count:
        left = sorted(set(alias.values()))
        cost, gone, into = min((used[a] ** 0.6 * int((((colors[a] - colors[b]) ** 2) * (3, 4, 2)).sum()), a, b)
                               for a in left if a for b in left if a != b)
        used[into] += used[gone]
        alias = {c: into if t == gone else t for c, t in alias.items()}
    bank = [0] + sorted(set(alias.values()) - {0})
    table = {c: bank.index(t) for c, t in alias.items()}
    index = np.vectorize(table.get)(codes).astype('uint8')
    palette = []
    for c in bank:
        palette += [v * 36 for v in (c >> 6, c >> 3 & 7, c & 7)]
    return save_ready(index, palette)


def save_ready(index, palette):
    image = Image.fromarray(index, 'P')
    image.putpalette(palette + [0] * (768 - len(palette)))
    return image


def background():
    sheet = Image.open(SHEET).convert('RGB')
    lit, unlit = (np.array(sheet.crop((x, y, x + SIZE[0], y + SIZE[1]))) for x, y in (LIT, UNLIT))
    hidden = np.zeros(SIZE[::-1], bool)
    for left, top, right, bottom in (LOGO, COPYRIGHT):
        hidden[top:bottom, left:right] = True
    pairs = defaultdict(Counter)
    for dark, bright in zip(unlit[~hidden].tolist(), lit[~hidden].tolist()):
        pairs[tuple(dark)][tuple(bright)] += 1
    left, top, right, bottom = LOGO
    for y in range(top, bottom):
        for x in range(left, right):
            dark = max((tuple(unlit[y, i].tolist()) for i in (x, SIZE[0] - 1 - x)), key=sum)
            lit[y, x] = pairs[dark].most_common(1)[0][0] if dark in pairs else dark
    left, top, right, bottom = COPYRIGHT
    for y in range(top, bottom):
        lit[y, left:right] = lit[y, left - 8]
        lit[y, PIPES[0]:PIPES[1]] = lit[bottom + 6, PIPES[0]:PIPES[1]]
    return quantize(lit, 16)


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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='compare with the versioned files instead of writing them')
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    for name, image in (('background', background()), ('lettering', lettering())):
        path = OUT / f'{name}.png'
        if args.check:
            old = Image.open(path)
            if old.tobytes() != image.tobytes() or old.getpalette()[:48] != image.getpalette()[:48]:
                sys.exit(f'{path.relative_to(ROOT)} differs from its source; run scripts/build_title.py')
        else:
            image.save(path)
        cells = np.array(image)
        tiles = {cells[y:y + 8, x:x + 8].tobytes() for y in range(0, cells.shape[0], 8) for x in range(0, cells.shape[1], 8)}
        print(f'{path.relative_to(ROOT)}: {image.width}x{image.height}, {len(tiles)} different tiles')


if __name__ == '__main__':
    main()
