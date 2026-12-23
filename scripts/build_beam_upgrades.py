"""Builds the Ice Beam sheets (beam_ice.png, beam_ice_impact.png) and the Wave Beam palette (pal_beam_wave.png).

PAL3 is swapped as a whole for the beam in use, so both start from the Power Beam's and keep the ship's
entries 10-13. The ice palette is the room's PAL1 tinted blue, entry by entry: a frozen enemy, whose art uses
PAL1, only has to be drawn with PAL3 to look frozen. The Ice Beam pixels are then remapped to its nearest
entries. The original colors of these beams are not in the project; hues are a choice, brightness follows
the Power Beam.
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PLAYER = ROOT / 'res/images/player'
SHIP = range(10, 14)


def levels(flat):
    return [tuple(v >> 5 for v in flat[i:i + 3]) for i in range(0, 48, 3)]


def light(color):
    return (2 * color[0] + 4 * color[1] + color[2]) / 7


def tint(value, ramp):
    """Colour at brightness 0..7 on a ramp of eight colours."""
    return ramp[min(7, round(value))]


ICE = [(0, 0, 0), (0, 0, 3), (0, 1, 5), (0, 2, 6), (1, 4, 7), (2, 5, 7), (4, 6, 7), (7, 7, 7)]
WAVE = [(0, 0, 0), (2, 0, 3), (3, 0, 4), (5, 0, 5), (6, 1, 6), (7, 3, 7), (7, 5, 7), (7, 7, 7)]


def with_palette(image, colors):
    image.putpalette([v * 32 for c in colors for v in c] + [0] * 720)
    return image


def build():
    beam = Image.open(PLAYER / 'beam.png')
    power = levels(beam.getpalette())
    room = levels(Image.open(ROOT / 'res/images/maps/landing_site/foreground.png').getpalette()[48:])
    ice = [power[i] if i in SHIP or not i else tint(light(room[i]) + 1, ICE) for i in range(16)]
    wave = [power[i] if i in SHIP or not i else tint(light(power[i]) + 1, WAVE) for i in range(16)]
    table = np.zeros(16, np.uint8)
    for i in range(1, 16):
        target = tint(light(power[i]) + 1, ICE)
        table[i] = min((k for k in range(1, 16) if k not in SHIP),
                       key=lambda k: sum((a - b) ** 2 for a, b in zip(ice[k], target)))
    out = {}
    for source, target in (('beam.png', 'beam_ice.png'), ('beam_impact.png', 'beam_ice_impact.png')):
        out[target] = with_palette(Image.fromarray(table[np.array(Image.open(PLAYER / source))], 'P'), ice)
    out['pal_beam_wave.png'] = with_palette(Image.fromarray(np.arange(16, dtype=np.uint8).reshape(1, 16).repeat(8, 0), 'P'), wave)
    return out


if __name__ == '__main__':
    for name, image in build().items():
        path = PLAYER / name
        if '--check' in sys.argv:
            old = Image.open(path)
            assert np.array_equal(np.array(old), np.array(image)) and old.getpalette()[:48] == image.getpalette()[:48], f'{name} is out of date'
        else:
            image.save(path, transparency=0)
    if '--check' in sys.argv:
        print('PASS beam upgrade art is up to date')
