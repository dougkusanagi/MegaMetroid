"""Extract actual level collision fixtures; validate dimensions before C tests."""
from pathlib import Path
import re
import struct
from PIL import Image
import numpy as np

root = Path(__file__).resolve().parents[1]
fixtures = []
for index, rows, cols, image in [(1,156,288,'landing_site/foreground.png'), (2,32,64,'crateria/fg-93AA.png'),
                                 (3,32,160,'crateria/crateria_west_foreground.png'),
                                 (4,162,160,'crateria/crateria_west_lower_foreground.png')]:
    source = (root / f'src/map_crateria_{index}.c').read_text()
    cells, starts = (list(map(int, re.findall(r'\d+', re.search(name + r'\[\d*\] = \{(.*?)\};', source, re.S)[1])))
                     for name in (r'const u8 map_collision_\w+', r'static const u16 crateria_\d+_rows'))
    assert len(starts) == rows
    data_rows = [cells[at:at + cols] for at in starts]
    assert all(len(row) == cols for row in data_rows)
    assert all(n in range(6 + 32) for n in cells)  # 6 on: destructible blocks
    png = (root / 'res/images/maps' / image).read_bytes()
    assert struct.unpack('>II', png[16:24]) == (cols * 8, rows * 8)
    fixtures.append(f'static const unsigned char real_map_{index}[{rows}][{cols}] = {{\n' + ',\n'.join('{' + ', '.join(map(str, row)) + '}' for row in data_rows) + '};')
(root / 'tests/out/maps.h').write_text('\n'.join(fixtures))
print('PASS real level dimensions, tile values and image alignment')

# The VDP selects one of four palettes for each tile, never per pixel.
fg = np.array(Image.open(root / 'res/images/maps/landing_site/foreground.png'))
tiles = fg.reshape(156,8,288,8).transpose(0,2,1,3).reshape(-1,64)
for tile in tiles:
    opaque = tile[(tile & 15) != 0]
    assert len(set((opaque >> 4).tolist())) <= 1, 'Mixed palette banks in one tile'
assert fg.max() < 64
for target, source in [('beam', 'weapons_power_beam.png'), ('beam_impact', 'weapons_impact_r00.png')]:
    original = Image.open(root / 'res/images/weapons-original-sgdk' / source)
    if target == 'beam_impact': original = original.crop((0,0,80,16))
    converted = Image.open(root / f'res/images/player/{target}.png')
    a = np.array(original.convert('RGB'))
    b = np.array(converted.convert('RGB'))
    visible = np.any(a != [0,136,255], axis=2)
    assert np.array_equal((a//32)[visible], (b//32)[visible]), 'Changed beam hardware colors'
    assert np.array_equal(np.array(converted) != 0, visible), 'Changed beam transparency'
print('PASS four palette banks and unchanged beam/impact hardware colors')

# The missile sheet must keep PAL3's beam (and ship) tones in 10..15: its colors live in
# indices 0..9, except the two greens, which share the beam palette's slots 14 and 15.
beam = Image.open(root / 'res/images/player/beam.png')
missile = Image.open(root / 'res/images/player/missile.png')
beam_palette = [tuple(beam.getpalette()[i * 3:i * 3 + 3]) for i in range(16)]
missile_palette = [tuple(missile.getpalette()[i * 3:i * 3 + 3]) for i in range(16)]
assert missile_palette[10:16] == beam_palette[10:16], 'Missile palette recolors PAL3 ship tones in 10..15'
assert set(np.unique(np.array(missile))) <= set(range(16)) - {10, 11, 12, 13}, 'Missile uses indices 10..13'
original = [Image.open(root / f'res/images/weapons-original-sgdk/{name}').convert('RGB')
            for name in ['weapons_missile.png', 'weapons_super_missile.png']]
full = np.concatenate([np.array(image) for image in original], axis=1)
converted = np.array(missile.convert('RGB'))
visible = np.any(full != [0, 136, 255], axis=2)
assert np.array_equal((full // 32)[visible], (converted // 32)[visible]), 'Changed missile hardware colors'
assert np.array_equal(np.array(missile) != 0, visible), 'Changed missile transparency'
print('PASS missile sheet keeps PAL3 ship tones and unchanged hardware colors')

# The energy drops are on PAL0: they can only use what the status bar
# keeps the same in every room.
drops = np.array(Image.open(root / 'res/images/objects/drops.png'))
assert drops.shape == (64, 64)
assert set(np.unique(drops[:32])) <= {0, 1, 2, 3, 4, 8, 13}, 'A drop uses a color that changes with the room'
# The missiles blink without changing shape or palette.
assert all(np.array_equal(drops[32:48, :16] > 0, drops[32:48, x:x + 16] > 0) for x in (16, 32, 48)), 'The missile pickup changes shape'
print('PASS drops keep to the shared entries of PAL0')

# A door must not paint black outside its shape or leave a closed cap in the map.
from sys import path as module_path
module_path.insert(0, str(root/'scripts'))
from build_door_cap import COLORS, SHEET_SHIFT
source = np.array(Image.open(root/'res/images/doors-original-sgdk/doors_door_r00.png'))[:,:160]
source = np.hstack([np.pad(source[:,i*32+s:i*32+32], ((0,0),(0,s))) for i, s in enumerate(SHEET_SHIFT)])
converted = np.array(Image.open(root/'res/images/doors/door_cap.png'))
assert converted.shape == (64,160)
assert np.array_equal(converted, np.vectorize(COLORS.__getitem__)(source))
assert np.array_equal(converted == 0, source == 0), 'Door transparency was replaced with opaque black'
original = np.array(Image.open(root/'tests/reference/super_metroid/landing_site/foreground.png').convert('RGB'))
for x,y in [(0,608),(0,1120),(2272,352),(2272,1120)]:
    sky = np.all(original[y:y+64,x:x+32] == [53,133,186],axis=2)
    assert sky.any() and np.all(fg[y:y+64,x:x+32][sky] == 0), 'Door baked into original sky underlay'
    cap = np.isin(source[:,:32], [3,7,9])
    if x: cap = cap[:,::-1]
    assert np.all(fg[y:y+64,x:x+32][cap] == 0), 'Closed cap remains baked in map'
for i in range(1, 5):
    assert np.array_equal(converted[:,i*32:i*32+24], converted[:,:24]), f'Door frame {i}: the metal must not move'
print('PASS full door frames, transparent masks and preserved room underlay')

# The HUD reserves PAL0 slots without changing the room's hardware colors.
from hud_palette import HUD_COLORS, reserve
from build_hud import build_tiles
hud = Image.open(root / 'res/images/hud/hud_tiles.png')
font = Image.open(root / 'res/images/hud/hud_font.png')
assert hud.size == (122 * 8, 8)
import json
chart = json.loads((root / 'rooms/area-maps.json').read_text())
assert chart['shapes'][4] == '1' * 64
assert chart['Crateria'][4][27] == 19 and chart['Crateria'][0][23] == 255
assert chart['shapes'][chart['Crateria'][7][23]] == '22222222' + '21111112' * 2 + '21122112' * 2 + '21111112' * 2 + '22222222'
# The corridor of the Morph Ball: the first room of Brinstar takes eight cells of the third row of its place.
assert chart['Brinstar'][10][20:30] == [2, 6, 13, 34, 6, 25, 37, 11, 13, 22] and len(chart['shapes']) == 40
assert np.array_equal(np.array(hud), np.array(build_tiles())), 'HUD source glyphs changed'
for room in ('landing_site/foreground.png', 'crateria/fg-93AA.png'):
    image = Image.open(root / 'res/images/maps' / room)
    for i, color in HUD_COLORS.items():
        assert tuple(image.getpalette()[i*3:i*3+3]) == color
    assert np.array_equal(np.array(image), np.array(reserve(image)))
assert set(np.unique(np.array(hud))) <= set(HUD_COLORS)
assert np.all(np.array(hud)[:, :8] == 1)
assert font.size == (128, 48) and set(np.unique(np.array(font))) == {1, 3}
print('PASS original-size HUD glyphs and reserved PAL0 slots in both rooms')

# Palette repacking must preserve every room pixel at 3-bit VDP precision.
import hashlib
for room, expected in [('landing_site/foreground.png', 'c7a2c7d433fe18a65f741356316e936dde4c03608bbb09c2088382e17c950a1e')]:
    pixels = np.array(Image.open(root / "res/images/maps" / room).convert("RGB")) // 32
    assert hashlib.sha256(pixels.tobytes()).hexdigest() == expected, room + ": terrain hardware colors changed"

# The dark rock in front of the sky keeps its relief, in tones adapted to the VDP and apart from black (B50).
rock = [{tuple(c) for c in (np.array(Image.open(root / 'res/images/maps/landing_site/foreground.png').convert('RGB'))
         [(original == tone).all(2)] // 32).tolist()} for tone in [(0, 0, 8), (8, 8, 16), (24, 24, 32), (32, 32, 40)]]
assert rock == [{(0, 0, 1)}, {(1, 1, 2)}, {(1, 1, 2)}, {(3, 2, 2)}], 'The dark rock lost its relief'
print('PASS relief of the dark rock in the Landing Site')
