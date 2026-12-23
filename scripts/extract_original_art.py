"""Read the enemy frames and cave backgrounds of the original ROM, with their own palettes.

The outputs are versioned, so nobody needs the ROM to build the game; run this only to add art.
Every enemy frame is assembled from the spritemap the original draws, on a sheet whose cells keep the
enemy's centre at a fixed place. scripts/build_cave_art.py turns these files into the ones of the game.

  python scripts/extract_original_art.py [path to the .zip or .sfc]
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

from extract_world import DEFAULT_ROM, load_rom

ROOT = Path(__file__).resolve().parents[1]
ENEMIES = ROOT / 'res/images/enemies-original-rom'
MAPS = ROOT / 'res/images/maps/crateria'
# Sheet: enemy header, centre of the enemy in a cell, cell size, and the instruction lists read in order
# as (bank, address of the first timer, frames).
SHEETS = {
    'skree': (0xDB7F, (12, 12), (24, 32), [(0xA3, 0xC65E, 1), (0xA3, 0xC676, 1), (0xA3, 0xC662, 3)]),
    'ripper': (0xD47F, (12, 8), (24, 16), [(0xA2, 0xE48B, 2), (0xA2, 0xE497, 1)]),
    'waver': (0xD63F, (16, 12), (32, 24), [(0xA3, 0x86BB, 2), (0xA3, 0x86A7, 1), (0xA3, 0x86B3, 2)]),
    'zoomer': (0xDCFF, (12, 12), (24, 24), [(0xA3, 0xE2B4, 5)]),       # standing on a floor
    'zoomer_wall': (0xDCFF, (12, 12), (24, 24), [(0xA3, 0xE27C, 5)]),  # clinging to a wall on its right
}
BACKGROUNDS = {'original-bg-B899.png': 0xB899, 'original-bg-B8B4.png': 0xB8B4}
CRE_TILES, CRATERIA_TILESET = (0xB9, 0x8000), 0


class Rom:
    def __init__(self, data):
        self.data = data

    def at(self, bank, address):
        return (bank & 0x7F) * 0x8000 + (address & 0x7FFF)

    def word(self, bank, address):
        i = self.at(bank, address)
        return self.data[i] | self.data[i + 1] << 8

    def pointer(self, bank, address):
        return self.data[self.at(bank, address) + 2], self.word(bank, address)

    def decompress(self, bank, address):
        """The original's LZ variant: literal, byte, word, rising byte and four kinds of copy."""
        data, i, out = self.data, self.at(bank, address), bytearray()
        while data[i] != 0xFF:
            command, i = data[i], i + 1
            kind, count = command >> 5, (command & 31) + 1
            if kind == 7:
                kind, count, i = command >> 2 & 7, ((command & 3) << 8 | data[i]) + 1, i + 1
            if kind == 0:
                out += data[i:i + count]; i += count
            elif kind == 1:
                out += bytes([data[i]]) * count; i += 1
            elif kind == 2:
                out += (data[i:i + 2] * count)[:count]; i += 2
            elif kind == 3:
                out += bytes((data[i] + k) & 255 for k in range(count)); i += 1
            else:
                if kind in (4, 5):
                    start = data[i] | data[i + 1] << 8; i += 2
                else:
                    start = len(out) - data[i]; i += 1
                for k in range(count):
                    out.append(out[start + k] ^ (255 if kind & 1 else 0))
        return bytes(out)


def tiles(data):
    """4bpp SNES tiles as (n, 8, 8) color indices."""
    bits = np.unpackbits(np.frombuffer(data[:len(data) // 32 * 32], np.uint8).reshape(-1, 32), axis=1).reshape(-1, 32, 8)
    return bits[:, 0:16:2] | bits[:, 1:16:2] << 1 | bits[:, 16:32:2] << 2 | bits[:, 17:32:2] << 3


def colors(data):
    words = np.frombuffer(data, '<u2')
    return np.stack([(words >> shift & 31) * 8 for shift in (0, 5, 10)], 1).astype(np.uint8)


def flip(tile, attribute):
    if attribute & 0x4000:
        tile = tile[:, ::-1]
    return tile[::-1] if attribute & 0x8000 else tile


def enemy_sheet(rom, header, centre, cell, lists):
    size = rom.word(0xA0, header) & 0x7FFF
    bank = rom.data[rom.at(0xA0, header) + 12]
    art = rom.at(*rom.pointer(0xA0, header + 54))
    art = tiles(rom.data[art:art + size])
    start = rom.at(bank, rom.word(0xA0, header + 2))
    maps = [rom.word(source, address + 4 * k + 2) for source, address, count in lists for k in range(count)]
    sheet = np.zeros((cell[1], cell[0] * len(maps)), np.uint8)
    for index, address in enumerate(maps):
        frame = sheet[:, index * cell[0]:(index + 1) * cell[0]]
        parts = [address + 2 + 5 * k for k in range(rom.word(bank, address))]
        for part in reversed(parts):  # the first one is drawn on top
            x, y, attribute = rom.word(bank, part), rom.data[rom.at(bank, part + 2)], rom.word(bank, part + 3)
            large = x >> 15
            x = ((x & 0x1FF) ^ 0x100) - 0x100 + centre[0]
            y = (y ^ 0x80) - 0x80 + centre[1]
            number = (attribute & 0x1FF) - 0x100
            block = np.block([[art[number], art[number + 1]], [art[number + 16], art[number + 17]]]) if large else art[number]
            block = flip(block, attribute)
            # A tile may stick out of the cell, but nothing visible may be lost.
            for dy, dx in np.argwhere(block):
                assert 0 <= y + dy < cell[1] and 0 <= x + dx < cell[0], f'{header:04X} frame {index} leaves its cell'
                frame[y + dy, x + dx] = block[dy, dx]
    image = Image.fromarray(sheet, 'P')
    image.putpalette(colors(rom.data[start:start + 32]).flatten().tolist() + [0] * 720)
    return image


def library_background(rom, address):
    """A 32x32 tile background; the tile set is the one of Crateria (0)."""
    entry = rom.word(0x8F, 0xE7A7 + 2 * CRATERIA_TILESET)
    graphics = bytearray(0x8000)
    room, common = rom.decompress(*rom.pointer(0x8F, entry + 3)), rom.decompress(*CRE_TILES)
    graphics[:len(room)] = room
    graphics[0x5000:0x5000 + len(common)] = common
    art, palette = tiles(bytes(graphics)), colors(rom.decompress(*rom.pointer(0x8F, entry + 6)))
    assert rom.word(0x8F, address) == 4, 'only backgrounds that start by decompressing a tile map'
    words = np.frombuffer(rom.decompress(*rom.pointer(0x8F, address + 2))[:0x800], '<u2')
    image = np.zeros((256, 256), np.uint8)
    for k, word in enumerate(words):
        tile = flip(art[word & 0x3FF], word)
        y, x = k // 32 * 8, k % 32 * 8
        image[y:y + 8, x:x + 8] = np.where(tile > 0, (word >> 10 & 7) * 16 + tile, 0)
    used = np.union1d([0], image)  # 0 stays transparent even when no pixel uses it
    table = np.zeros(256, np.uint8)
    table[used] = range(len(used))
    out = Image.fromarray(table[image], 'P')
    out.putpalette([int(v) for i in used for v in (palette[i] if i else (0, 0, 0))] + [0] * (768 - 3 * len(used)))
    return out


if __name__ == '__main__':
    rom = Rom(load_rom(Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_ROM))
    ENEMIES.mkdir(parents=True, exist_ok=True)
    for name, spec in SHEETS.items():
        enemy_sheet(rom, *spec).save(ENEMIES / f'{name}.png', transparency=0)
    for name, address in BACKGROUNDS.items():
        library_background(rom, address).save(MAPS / name)
    print(f'wrote {len(SHEETS)} enemy sheets and {len(BACKGROUNDS)} backgrounds')
