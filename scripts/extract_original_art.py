"""Read the enemy frames, cave backgrounds and rooms of the original ROM, with their own palettes.

The outputs are versioned, so nobody needs the ROM to build the game; run this only to add art.
Every enemy frame is assembled from the spritemap the original draws, on a sheet whose cells keep the
enemy's centre at a fixed place. A room is its art plus a mask of what is solid, slopes included.
scripts/build_cave_art.py and scripts/build_original_rooms.py turn these files into the ones of the game.

  python scripts/extract_original_art.py [path to the .zip or .sfc]
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

from ceilings import FALL_LEFT, FALL_RIGHT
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
    # Four steps, wing back, mouth opening, about to spit, just spat, looking up.
    'alcoon': (0xE9BF, (20, 28), (40, 56), [(0xA8, 0xDBE9, 1), (0xA8, 0xDBEF, 1), (0xA8, 0xDBF5, 1), (0xA8, 0xDBFB, 1),
                                            (0xA8, 0xDC03, 3), (0xA8, 0xDC15, 1), (0xA8, 0xDC4B, 1)]),
    # Pincers open, half open and closed: facing up, up and right, right.
    'maw': (0xE7BF, (24, 24), (48, 48), [(0xA8, 0x9F6F, 2), (0xA8, 0x9F79, 1), (0xA8, 0x9F85, 2), (0xA8, 0x9F8F, 1),
                                         (0xA8, 0x9F9B, 2), (0xA8, 0x9FA5, 1)]),
}


def spritemaps(bank, *addresses):
    """Lists given by the drawings themselves, for the instruction lists that have commands between the frames."""
    return [(bank, address, 0) for address in addresses]


SHEETS.update({
    'zebbo': (0xF1D3, (8, 8), (16, 16), spritemaps(0xB3, 0x8A82, 0x8A89, 0x8A90, 0x8A6D, 0x8A74, 0x8A7B)),
    'mellow': (0xD0FF, (8, 8), (16, 16), spritemaps(0xA2, 0xB1E8, 0xB1EF, 0xB1F6, 0xB1FD)),
    'rio': (0xD27F, (16, 16), (32, 32), spritemaps(0xA2, 0xBD6C, 0xBD82, 0xBD98, 0xBDAE, 0xBDC4, 0xBDDA, 0xBDF0, 0xBE06)),
    'sciser': (0xD77F, (16, 16), (32, 32), spritemaps(0xA3, 0x9703, 0x9719, 0x972F)),       # on a floor
    'sciser_wall': (0xD77F, (16, 16), (32, 32), spritemaps(0xA3, 0x97C9, 0x97DF, 0x97F5)),  # on a wall on its right
    # Flying (3), swooping (5), hopping (3) and spitting (5), all facing left.
    'kihunter': (0xEABF, (32, 24), (64, 56), spritemaps(0xA8, 0xEB2E, 0xEB58, 0xEB82, 0xECEA, 0xED14, 0xECC0, 0xED3E,
                                                        0xED68, 0xEE64, 0xEE8E, 0xEEB8, 0xEFB4, 0xEFDE, 0xF00D,
                                                        0xF03C, 0xF06B)),
    'kihunter_wings': (0xEABF, (24, 28), (48, 32), spritemaps(0xA8, 0xEBAC, 0xEBC2, 0xEBCE)),
    'kihunter_wings_loose': (0xEABF, (16, 8), (32, 16), spritemaps(0xA8, 0xECA8)),
    # Its acid, spat to the left: leaving the mouth (4), in flight, and splashing on the floor (5).
    'acid': (0xEABF, (24, 8), (48, 16), spritemaps(0x8D, 0x9925, 0x992C, 0x9938, 0x993F, 0x9957, 0x995E, 0x9965, 0x9976,
                                                   0x998C, 0x99A2)),
})
SHEETS.update({
    # A stone face looking ahead, half way and to its right; the other side is the mirror image.
    'face': (0xEA7F, (8, 8), (16, 16), spritemaps(0xA8, 0xE92C, 0xE942, 0xE958)),
    # The eye that finds Samus looking up and on, clockwise (16), then closed and half open; and its base, at its own place.
    'eye': (0xE6BF, (16, 8), (24, 16), spritemaps(0xA8, 0x9210, 0x9210, 0x9217, 0x921E, 0x9225, 0x922C, 0x9233, 0x923A,
                                                0x9209, 0x9202, 0x91FB, 0x91F4, 0x91ED, 0x91E6, 0x91DF, 0x91DF, 0x926D, 0x9283)),
    'eye_base': (0xE6BF, (8, 8), (24, 16), spritemaps(0xA8, 0x92B1)),
})
# Parts drawn apart from the enemy: tiles of its set, with their flips.
PARTS = {'fireball': (0xE9BF, [[0x2C, 0xA02D, 0xE02C, 0x602D]]), 'maw_body': (0xE7BF, [[0x0A, 0x0B], [0x1A, 0x1B]]),
         'skree_chip': (0xDB7F, [[0x15]])}
ROOMS = [0x93AA, 0x95D4, 0x98E2, 0x948C, 0x95FF, 0x9994, 0x965B, 0x96BA, 0x93D5, 0x9A44, 0x9879, 0x9804, 0x990D, 0x975C, 0x97B5,
         0x9E9F, 0x9F11, 0xA107]
# Enemies that never move: part of the art here. Header, drawing (its spritemap) and centre. EA7F: stone faces. The ones of
# 9E9F turn to Samus, so the game draws them (scripts/build_watchers.py), and the eye too.
FACE = 0xEA7F, 0xE92C
STAMPS = {0x9A44: [(*FACE, x, y) for x in (0x80, 0x100, 0x180) for y in (0x48, 0xB8)],
          0x9F11: [(*FACE, x, y) for x, y in ((0x48, 0x88), (0xB8, 0x88), (0xE8, 0x116), (0xE8, 0x166), (0x18, 0x116))]}
# Blocks that an object of the room puts over the level when she enters: the statue that holds the bombs.
OBJECTS = {0x9804: {(13, 10): 0x8045, (14, 10): 0x8046, (12, 11): 0x8064, (13, 11): 0x8065, (14, 11): 0x8066,
                    (12, 12): 0x8047, (13, 12): 0x8048, (14, 12): 0x8049}}
# Rooms whose sloped ceilings are read, with the address of the state the port shows: the one of a new game.
CEILINGS = {0x91F8: 0x9213, 0x93AA: 0x93B7, 0x92B3: 0x92C5, 0x92FD: 0x9314, 0x95D4: 0x95E1, 0x98E2: 0x98EF, 0x948C: 0x9499,
            0x95FF: 0x960C, 0x9994: 0x99A1, 0x965B: 0x9668, 0x96BA: 0x96D1,
            0x93D5: 0x93E2, 0x9A44: 0x9A56, 0x9879: 0x9890, 0x9804: 0x981B, 0x990D: 0x991A, 0x975C: 0x976D, 0x97B5: 0x97C6,
            0x9E9F: 0x9EB1, 0x9F11: 0x9F23, 0xA107: 0xA114}
SKY = 'original-sky-91F8.png', 0xAD9C, 5  # Tile maps of the scrolling sky of the Landing Site, a screen each.
# Rain of the Landing Site: tile map in bank 8A, instruction list of its five animated tiles in bank 87, and
# the first of them. The port draws it with 32x32 sprites of a single color, entry 13 of PAL0 (the HUD's grey).
RAIN = 'original-rain.png', 0xA100, 0x82CF, 0x50
RAIN_COLORS = 13, 13, 8, 0  # Slots of its tones, from the brightest; color 3 is no rain.
RAIN_CLUSTERS = 4
# Background: address of its library entry and the tile set of the rooms that use it (state + 3); its tiles come from there.
BACKGROUNDS = {'original-bg-B899.png': (0xB899, 0), 'original-bg-B8B4.png': (0xB8B4, 0), 'original-bg-B920.png': (0xB920, 2),
               'original-bg-B905.png': (0xB905, 3), 'original-bg-B905-2.png': (0xB905, 2), 'original-bg-B8CF.png': (0xB8CF, 2),
               'original-bg-B8EA.png': (0xB8EA, 2), 'original-bg-B956.png': (0xB956, 2),
               'original-bg-BAF4.png': (0xBAF4, 6), 'original-bg-BABE.png': (0xBABE, 6)}
# Rooms that draw their background as a second layer of blocks.
LAYERED = [0x9994, 0x93D5, 0x97B5]
# Water of the Moat: a layer added to the picture, whose tile map in bank 8A starts with a row of the status bar. The
# rows of the surface come first; the other four repeat to the bottom. Tiles in $9A:B200, colors by $89:AA02 + 0x48.
WATER = 'original-water.png', 0x9080, 0xAA4A
# Effects and drops: drawings in the common sprite tiles ($9A:D200), as (tile, x, y, flips) from their centre, one row
# of a sheet for each kind. The slots are the ones of the port's palettes closest to the original's colors.
def ring(tile, size): return [(tile, x, y, flips) for x, y, flips in ((-size, -size, 0), (0, -size, 1), (-size, 0, 2), (0, 0, 3))]
# Four copies of a tile, mirrored around the centre; (x, y) is the place of the one at the bottom right.
def quad(t, x, y, size): return [(t, -x - size, -y - size, 0), (t, x, -y - size, 1), (t, -x - size, y, 2), (t, x, y, 3)]
SMALL_TILES = {0xB2, 0xB7, 0xBA, 0xBB, 0xC2, 0xC7, 0xCA}  # 8x8 in spite of their numbers.
SAMUS_SLOTS = [0, 6, 2, 10, 14, 9, 15, 15, 4, 4, 13, 7, 8, 5, 3, 3]        # PAL2
ROOM_SLOTS = [0, 3, 3, 13, 8, 4, 8, 1, 13, 13, 8, 13, 8, 8, 1, 1]         # PAL0, the entries of the status bar
ORB_SLOTS = [0, 3, 3, 13, 8, 4, 4, 8, 13, 13, 8, 13, 8, 8, 1, 1]          # PAL0 too: a small drop with the pinks lighter
FLASH_SLOTS = [0, 14, 2, 3, 4, 5, 6, 7, 8, 4, 14, 14, 12, 5, 6, 3]         # PAL2, for the drops that blink
# PAL1 of the rooms with an elevator. The first drawing is all brown and the second hardly has any: the game turns the brown
# into the lilac of the lights while it shows the second, whose few brown pixels take the one of the doors.
PLATFORM_SLOTS, LIT_PLATFORM_SLOTS = [0, 0, 0, 0, 8] + [0] * 11, [0, 8, 15, 7, 12] + [0] * 11
EFFECTS = ROOT / 'res/images/objects'
EFFECT_SHEETS = {
    'explosion': (32, [[(ring(t, 16) if t >= 0x90 else ring(t, 8) if t == 0x8A else [(t, -4, -4, 0)], SAMUS_SLOTS)
                        for t in (0x5F, 0x8A, 0x90, 0x92, 0x94, 0x96)]]),
    'super_explosion': (48, [[(parts, SAMUS_SLOTS) for parts in (
        quad(0x8A, 0, 0, 8), quad(0x90, 0, 0, 16), quad(0x92, 0, 0, 16),
        quad(0xB0, 0, 0, 16) + quad(0xB2, 0, 16, 8) + quad(0xC2, 16, 0, 8),
        quad(0xB3, 0, 8, 16) + quad(0xB5, 8, 0, 16),
        quad(0xB8, 8, 8, 16) + quad(0xB7, 16, 0, 8) + quad(0xBB, 0, 16, 8))]]),
    'step_splash': (8, [[([(t, -4, -4, 0)], SAMUS_SLOTS) for t in (0x2C, 0x2D, 0x2E, 0x2F)]]),
    'smoke': (8, [[([(t, -4, -4, 0)], SAMUS_SLOTS) for t in (0x48, 0x49, 0x4A, 0x4B)]]),
    'drops': (16, [
        [([(t, -4, -4, 0)], ORB_SLOTS) for t in (0x3E, 0x3D, 0x41, 0x42)],
        [(ring(t, 8), ROOM_SLOTS) for t in (0x44, 0x45, 0x46)] + [([(0x42, -4, -4, 0)], ORB_SLOTS)],
        [([(0x59, -3, -9, 0), (0x5A, -3, -1, 0)], slots) for slots in (ROOM_SLOTS, FLASH_SLOTS)],
        [([(0x69, -4, -8, 0), (0x6A, -4, 0, 0)], slots) for slots in (SAMUS_SLOTS, FLASH_SLOTS)]]),
    # The platform of an elevator: its lights change every 2 ticks.
    'elevator': ((32, 8), [[([(0x6C, -14, -4, 0), (0x6C, 6, -4, 0), (0x6C, 0, -4, 0), (0x6C, -8, -4, 1)], PLATFORM_SLOTS),
                            ([(0x6E, 0, -4, 0), (0x6D, 8, -4, 0), (0x6E, -8, -4, 1), (0x6D, -16, -4, 1)], LIT_PLATFORM_SLOTS)]], (16, 4)),
}
# The water around Samus: drawings of her own set, by number, in cells of (width, height) with their origin at (x, y).
WATER_SLOTS = [0] * 11 + [14, 8, 4, 0, 0]  # PAL1: door highlight and two grays
WATER_SHEETS = {'splash': ((32, 48), (16, 24), range(399, 408)), 'bubbles': ((24, 32), (8, 24), range(390, 398))}
CRE_TILES, CRE_BLOCKS, CRATERIA_TILESET = (0xB9, 0x8000), (0xB9, 0xA09D), 0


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


def enemy_art(rom, header):
    """The tiles of an enemy and its 16 colors."""
    size = rom.word(0xA0, header) & 0x7FFF
    art = rom.at(*rom.pointer(0xA0, header + 54))
    start = rom.at(rom.data[rom.at(0xA0, header) + 12], rom.word(0xA0, header + 2))
    return tiles(rom.data[art:art + size]), colors(rom.data[start:start + 32])


def spritemap(rom, art, bank, address):
    """The pieces of a drawing, the one on top last: pixels and corner from the centre."""
    parts = [address + 2 + 5 * k for k in range(rom.word(bank, address))]
    for part in reversed(parts):  # the first one is drawn on top
        x, y, attribute = rom.word(bank, part), rom.data[rom.at(bank, part + 2)], rom.word(bank, part + 3)
        number = (attribute & 0x1FF) - 0x100
        block = np.block([[art[number], art[number + 1]], [art[number + 16], art[number + 17]]]) if x >> 15 else art[number]
        yield flip(block, attribute), ((x & 0x1FF) ^ 0x100) - 0x100, (y ^ 0x80) - 0x80


def enemy_sheet(rom, header, centre, cell, lists):
    art, shades = enemy_art(rom, header)
    maps = [(source, address) for source, address, count in lists if not count]
    maps += [(source, rom.word(source, address + 4 * k + 2)) for source, address, count in lists for k in range(count)]
    sheet = np.zeros((cell[1], cell[0] * len(maps)), np.uint8)
    for index, (bank, address) in enumerate(maps):
        frame = sheet[:, index * cell[0]:(index + 1) * cell[0]]
        for block, x, y in spritemap(rom, art, bank, address):
            x, y = x + centre[0], y + centre[1]
            # A tile may stick out of the cell, but nothing visible may be lost.
            for dy, dx in np.argwhere(block):
                assert 0 <= y + dy < cell[1] and 0 <= x + dx < cell[0], f'{header:04X} frame {index} leaves its cell'
                frame[y + dy, x + dx] = block[dy, dx]
    image = Image.fromarray(sheet, 'P')
    image.putpalette(shades.flatten().tolist() + [0] * 720)
    return image


def enemy_part(rom, header, rows):
    art = tiles(rom.data[rom.at(*rom.pointer(0xA0, header + 54)):][:0x800])
    start = rom.at(rom.data[rom.at(0xA0, header) + 12], rom.word(0xA0, header + 2))
    image = Image.fromarray(np.block([[flip(art[n & 0xFF], n) for n in row] for row in rows]).astype(np.uint8), 'P')
    image.putpalette(colors(rom.data[start:start + 32]).flatten().tolist() + [0] * 720)
    return image


def tileset(rom, number):
    """Tiles, palette and 16x16 block table (four tile words a block) of a tile set, common elements included."""
    entry = rom.word(0x8F, 0xE7A7 + 2 * number)
    graphics = bytearray(0x8000)
    room, common = rom.decompress(*rom.pointer(0x8F, entry + 3)), rom.decompress(*CRE_TILES)
    graphics[:len(room)] = room
    graphics[0x5000:0x5000 + len(common)] = common
    blocks = np.frombuffer(rom.decompress(*CRE_BLOCKS) + rom.decompress(*rom.pointer(0x8F, entry)), '<u2').reshape(-1, 4)
    return tiles(bytes(graphics)), colors(rom.decompress(*rom.pointer(0x8F, entry + 6))), blocks


def draw_tile(art, word):
    tile = flip(art[word & 0x3FF], word)
    return np.where(tile > 0, (word >> 10 & 7) * 16 + tile, 0)


def compact(image, palette):
    """An indexed image with only the colors it uses; 0 stays transparent even when no pixel uses it."""
    used = np.union1d([0], image)
    table = np.zeros(256, np.uint8)
    table[used] = range(len(used))
    out = Image.fromarray(table[image], 'P')
    out.putpalette([int(v) for i in used for v in (palette[i] if i else (0, 0, 0))] + [0] * (768 - 3 * len(used)))
    return out


def library_background(rom, address, number):
    """A 32x32 tile background, drawn with a tile set."""
    art, palette, _ = tileset(rom, number)
    assert rom.word(0x8F, address) == 4, 'only backgrounds that start by decompressing a tile map'
    words = np.frombuffer(rom.decompress(*rom.pointer(0x8F, address + 2))[:0x800], '<u2')
    image = np.zeros((256, 256), np.uint8)
    for k, word in enumerate(words):
        y, x = k // 32 * 8, k % 32 * 8
        image[y:y + 8, x:x + 8] = draw_tile(art, int(word))
    return compact(image, palette)


def scrolling_sky(rom, table, screens):
    """The whole sky of the Landing Site. The game keeps two screens of it in video memory and swaps rows as
    the camera climbs, so no picture of that memory has it all."""
    art, palette, _ = tileset(rom, CRATERIA_TILESET)
    image = np.zeros((screens * 256, 256), np.uint8)
    for screen in range(screens):
        words = np.frombuffer(rom.data[rom.at(0x8A, rom.word(0x88, table + 2 * screen)):][:0x800], '<u2')
        for k, word in enumerate(words):
            y, x = screen * 256 + k // 32 * 8, k % 32 * 8
            image[y:y + 8, x:x + 8] = draw_tile(art, int(word))
    return compact(image, palette)


def water(rom, tile_map, shades):
    """The 32x64 px the water repeats: its surface and, below, the rest. Colors 1 to 3 as they are added."""
    words = np.frombuffer(rom.data[rom.at(0x8A, tile_map) + 64:][:0x200], '<u2').reshape(8, 32)
    assert all(np.array_equal(words[:, :4], words[:, k:k + 4]) for k in range(4, 32, 4)), 'the water repeats every 32 px'
    planes = np.frombuffer(rom.data[rom.at(0x9A, 0xB200):][:0x4000], np.uint8).reshape(-1, 8, 2)
    bits = np.unpackbits(planes, axis=2).reshape(-1, 8, 2, 8)
    art = bits[:, :, 0] + 2 * bits[:, :, 1]
    image = Image.fromarray(np.block([[flip(art[w & 0x3FF], int(w)) for w in row[:4]] for row in words]), 'P')
    start = rom.at(0x89, shades)
    image.putpalette([0, 0, 0] + colors(rom.data[start:start + 6]).flatten().tolist() + [0] * 756)
    return image


def rain(rom, tile_map, frames, first):
    """The densest pieces of 4x4 tiles of the rain that do not overlap, side by side, for each of the frames.
    Those have nearly twice its average, which makes up for the sprites that cover half of the screen."""
    words = np.frombuffer(rom.data[rom.at(0x8A, tile_map) + 64:][:0x800], '<u2').reshape(32, 32)
    wet = (words & 0x3FF) - first < 5
    count = sum(np.roll(wet, (-y, -x), (0, 1)) for y in range(4) for x in range(4))[:29, :29]
    places = []
    for place in np.argsort(-count, axis=None, kind='stable'):
        y, x = divmod(int(place), 29)
        if all(abs(y - v) >= 4 or abs(x - u) >= 4 for v, u in places):
            places.append((y, x))
        if len(places) == RAIN_CLUSTERS:
            break
    sheet = np.zeros((32, 5 * RAIN_CLUSTERS * 32), np.uint8)
    for frame in range(5):
        address = rom.at(0x87, rom.word(0x87, frames + 4 * frame + 2))
        planes = np.frombuffer(rom.data[address:address + 80], np.uint8).reshape(5, 8, 2)
        bits = np.unpackbits(planes, axis=2).reshape(5, 8, 2, 8)
        dots = np.array(RAIN_COLORS, np.uint8)[bits[:, :, 0] + 2 * bits[:, :, 1]]
        for k, (y, x) in enumerate(places):
            for v, u in np.ndindex(4, 4):
                word, left = int(words[y + v, x + u]), ((frame * RAIN_CLUSTERS + k) * 4 + u) * 8
                if wet[y + v, x + u]:
                    sheet[v * 8:v * 8 + 8, left:left + 8] = flip(dots[(word & 0x3FF) - first], word & 0xC000)
    image = Image.fromarray(sheet, 'P')
    colors = [0] * 48
    for color, shade in zip(RAIN_COLORS[1:3], (160, 96)):
        colors[color * 3:color * 3 + 3] = [shade] * 3
    image.putpalette(colors)
    return image


def samus_drawing(rom, number):
    """The parts of one of the drawings that go with Samus, the one on top last."""
    address = rom.word(0x92, 0x808D + 2 * number)
    parts = []
    for part in range(address + 2, address + 2 + 5 * rom.word(0x92, address), 5):
        x, y, attribute = rom.word(0x92, part), rom.data[rom.at(0x92, part + 2)], rom.word(0x92, part + 3)
        n = attribute & 0xFF
        assert (x >> 15 == 1) == (n >= 0x90 and n not in SMALL_TILES)
        parts.insert(0, (n, ((x & 0x1FF) ^ 0x100) - 0x100, (y ^ 0x80) - 0x80, attribute >> 14))
    return parts


def effect_sheet(rom, size, rows, origin=None):
    """A sheet of cells of size, one number or (width, height). Tiles from 0x90 on are 16x16, but for SMALL_TILES, and the rest 8x8, as the drawings use them."""
    def tile(n):
        planes = np.frombuffer(rom.data[rom.at(0x9A, 0xD200) + 32 * n:][:32], np.uint8).reshape(2, 8, 2)
        bits = np.unpackbits(planes, axis=2).reshape(2, 8, 2, 8)
        return bits[0, :, 0] + 2 * bits[0, :, 1] + 4 * bits[1, :, 0] + 8 * bits[1, :, 1]
    width, height = size if origin else (size, size)
    from_left, from_top = origin or (size // 2, size // 2)
    sheet = np.zeros((len(rows) * height, max(map(len, rows)) * width), np.uint8)
    for v, row in enumerate(rows):
        for u, (parts, slots) in enumerate(row):
            for n, x, y, flips in parts:
                art = tile(n) if n < 0x90 or n in SMALL_TILES else np.block([[tile(n), tile(n + 1)], [tile(n + 16), tile(n + 17)]])
                art = flip(np.array(slots, np.uint8)[art], flips << 14)
                top, left = v * height + from_top + y, u * width + from_left + x
                clip = max(0, v * height - top)  # The nose of the missile is a pixel taller than its cell.
                cell = sheet[top + clip:top + len(art), left:left + len(art)]
                cell[art[clip:] > 0] = art[clip:][art[clip:] > 0]
    return Image.fromarray(sheet, 'P')


def solid_block(rom, kind, bts):
    """Mask of the solid pixels of a 16x16 block. Doors, air and scroll triggers are open; the rest, spikes
    and blocks that a weapon breaks included, is solid."""
    mask = np.zeros((16, 16), bool)
    if kind in (0, 2, 3, 4, 6, 7, 9):
        return mask
    if kind != 1:
        assert kind not in (5, 13), 'extension blocks outside a door are not decoded'
        return ~mask
    heights = rom.data[rom.at(0x94, 0x8B2B) + 16 * (bts & 31):][:16]  # First solid row of each column.
    for x, height in enumerate(heights):
        mask[height:, x] = True
    return flip(mask, (bts & 0xC0) << 8)


def resolve_block(blocks, bts, x, y):
    """The place whose type a block has: extension blocks (5 across, 13 down) repeat the one BTS blocks away."""
    while blocks[y, x] >> 12 in (5, 13) and bts[y, x]:
        step = (int(bts[y, x]) ^ 0x80) - 0x80
        x, y = (x + step, y) if blocks[y, x] >> 12 == 5 else (x, y + step)
    return x, y


def level(rom, header, state):
    """The blocks of a room and their BTS, a number of 8 bits whose meaning depends on the type of the block."""
    head = rom.at(0x8F, header)
    width, height = rom.data[head + 4] * 16, rom.data[head + 5] * 16
    data = rom.decompress(*rom.pointer(0x8F, state))
    size = width * height
    assert data[0] | data[1] << 8 == size * 2
    return (np.frombuffer(data[2:2 + size * 2], '<u2').reshape(height, width),
            np.frombuffer(data[2 + size * 2:2 + size * 3], np.uint8).reshape(height, width))


def ceilings(rom, header, state):
    """The 8x8 tiles of the 45 degree ceilings, as the collision values of the port (scripts/ceilings.py). The gentle
    ones (990D) stay in steps of 8 px: nobody walks on them."""
    blocks, bts = level(rom, header, state)
    out = np.zeros((len(blocks) * 2, len(blocks[0]) * 2), np.uint8)
    x, y = np.meshgrid(range(8), range(8))
    for by, bx in zip(*np.where((blocks >> 12 == 1) & (bts >= 0x80))):
        mask = solid_block(rom, 1, int(bts[by, bx]))
        for v, u in np.ndindex(2, 2):
            tile = mask[v * 8:v * 8 + 8, u * 8:u * 8 + 8]
            if np.array_equal(tile, y < x): out[by * 2 + v, bx * 2 + u] = FALL_RIGHT
            elif np.array_equal(tile, y < 7 - x): out[by * 2 + v, bx * 2 + u] = FALL_LEFT
    return Image.fromarray(out)


def room(rom, header, background=False):
    """The art of the level layer and its solid mask, in the state of CEILINGS."""
    state = CEILINGS[header]
    blocks_of, bts = level(rom, header, state)
    if header in OBJECTS and not background:
        blocks_of, bts = blocks_of.copy(), bts.copy()
        for (x, y), word in OBJECTS[header].items():
            blocks_of[y, x], bts[y, x] = word, 0
    height, width = blocks_of.shape
    layer = blocks_of
    if background:
        # Layer 2 follows the two-byte size, layer 1 and one BTS byte per block.
        data = rom.decompress(*rom.pointer(0x8F, state))
        layer = np.frombuffer(data, '<u2', blocks_of.size, 2 + 3 * blocks_of.size).reshape(height, width)
    art, palette, blocks = tileset(rom, rom.data[rom.at(0x8F, state) + 3])
    image, solid = np.zeros((height * 16, width * 16), np.uint8), np.zeros((height * 16, width * 16), bool)
    for y in range(height):
        for x in range(width):
            word = int(layer[y, x])
            u, v = resolve_block(blocks_of, bts, x, y)
            kind, number = int(blocks_of[v, u]) >> 12, int(bts[v, u])
            quarters = [draw_tile(art, int(w)) for w in blocks[word & 0x3FF]]
            block = flip(np.block([quarters[:2], quarters[2:]]), (word & 0xC00) << 4)
            image[y * 16:y * 16 + 16, x * 16:x * 16 + 16] = block
            door = kind == 13 or kind == 12 and number in range(0x40, 0x44)  # Its cap: the game draws it.
            solid[y * 16:y * 16 + 16, x * 16:x * 16 + 16] = solid_block(rom, 0 if door else kind, number)
    first = {}  # Of the colors of each enemy.
    for enemy, drawing, x, y in [] if background else STAMPS.get(header, []):
        art, shades = enemy_art(rom, enemy)
        if enemy not in first:
            first[enemy] = len(palette)
            palette = np.concatenate([palette, shades])
        for block, dx, dy in spritemap(rom, art, 0xA8, drawing):
            place = image[y + dy:y + dy + len(block), x + dx:x + dx + len(block)]
            place[block > 0] = first[enemy] + block[block > 0]
    return compact(image, palette), Image.fromarray(solid)


if __name__ == '__main__':
    rom = Rom(load_rom(Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_ROM))
    ENEMIES.mkdir(parents=True, exist_ok=True)
    for name, spec in SHEETS.items():
        enemy_sheet(rom, *spec).save(ENEMIES / f'{name}.png', transparency=0)
    for name, spec in PARTS.items():
        enemy_part(rom, *spec).save(ENEMIES / f'{name}.png', transparency=0)
    drawn = {name: effect_sheet(rom, *spec) for name, spec in EFFECT_SHEETS.items()}
    for name, (size, origin, numbers) in WATER_SHEETS.items():
        drawn[name] = effect_sheet(rom, size, [[(samus_drawing(rom, n), WATER_SLOTS) for n in numbers]], origin)
    for name, sheet in drawn.items():
        if name in WATER_SHEETS:
            from build_cave_art import MOAT, palette
            sheet.putpalette(palette(MOAT)[:48])
        elif name == 'elevator':
            from build_cave_art import ELEVATOR, palette
            sheet.putpalette(palette(ELEVATOR)[:48])
        else:
            sheet.putpalette(Image.open(ROOT / 'res/images/samus-original-sgdk/palettes/pal_samus_power_suit.png').getpalette()[:48])
        if name == 'drops':
            from build_missile_drop import paint
            sheet = paint(sheet) # The missiles are the port's own.
        sheet.save(EFFECTS / f'{name}.png', transparency=0)
    for header, state in CEILINGS.items():
        used = rom.word(0x8F, state + 22), rom.data[rom.at(0x8F, state) + 3]
        # The rooms of the saved map share the picture of tile set 0 (see BACKGROUNDS of build_cave_art.py).
        assert not used[0] or header == 0x91F8 or used in BACKGROUNDS.values(), f'{header:04X} draws the background {used[0]:04X} with tile set {used[1]}'
    for name, source in BACKGROUNDS.items():
        library_background(rom, *source).save(MAPS / name)
    scrolling_sky(rom, *SKY[1:]).save(MAPS / SKY[0])
    rain(rom, *RAIN[1:]).save(MAPS / RAIN[0], transparency=0)
    water(rom, *WATER[1:]).save(MAPS / WATER[0])
    for header in LAYERED:
        room(rom, header, background=True)[0].save(MAPS / f'original-bg-{header:04X}.png')
    for header in ROOMS:
        art, solid = room(rom, header)
        art.save(MAPS / f'original-{header:04X}.png', transparency=0)
        solid.save(MAPS / f'original-{header:04X}-solid.png')
    for header, state in CEILINGS.items():
        ceilings(rom, header, state).save(MAPS / f'original-ceilings-{header:04X}.png')
    print(f'wrote {len(SHEETS) + len(PARTS)} enemy sheets, {len(BACKGROUNDS) + len(LAYERED)} backgrounds, the rain, the water, {len(ROOMS)} rooms and the ceilings of {len(CEILINGS)}')
