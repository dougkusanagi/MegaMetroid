"""Draws the port's own figures for the enemies of the shafts (rooms 98E2 and 948C).

The shapes are original: simple drones and machines, not copies of the original game's art. Only the
behaviour follows it. Colours are entries of the room's PAL1 that every cave shares (the door's), so the
same sheet works in any room. Sheet sizes and frame order are the ones src/game.c animates.
"""
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'res/images/enemies'
# Index: colour. 0 is transparent; the others match the shared entries of the cave palettes.
PALETTE = [(255, 0, 255), (0, 0, 0)] + [(0, 0, 0)] * 7 + [
    (0, 64, 128), (0, 96, 224), (96, 160, 224), (96, 64, 64), (128, 96, 96), (192, 160, 160), (224, 224, 0)]
EDGE, DARK, MID, LIGHT, SHADE, BODY, PALE = 1, 9, 10, 11, 12, 13, 14


def sheet(name, width, height, frames, draw, turn=None):
    image = Image.new('P', (width * frames, height), 0)
    image.putpalette([channel for colour in PALETTE for channel in colour])
    for frame in range(frames):
        cell = Image.new('P', (width, height), 0)
        cell.putpalette(image.getpalette())
        draw(ImageDraw.Draw(cell), frame)
        image.paste(cell.transpose(turn) if turn is not None else cell, (frame * width, 0))
    image.save(OUT / f'{name}.png')


def orb(d, f):
    """A small hovering orb with two lights going round it."""
    d.ellipse((3, 4, 12, 11), fill=MID, outline=EDGE)
    d.rectangle((6, 6, 8, 7), fill=LIGHT)
    for x, y in [((1, 7), (14, 7)), ((2, 4), (13, 10)), ((7, 2), (8, 13)), ((13, 4), (2, 10))][f]:
        d.rectangle((x - 1, y, x, y + 1), fill=PALE)


def kite(d, f):
    """A kite of four points; its side tips beat."""
    lift = (0, -3, 2, 4, 1, -1, -6, 5)[f]
    d.polygon([(1, 16 + lift), (16, 9), (31, 16 + lift), (16, 23)], fill=BODY, outline=EDGE)
    d.polygon([(10, 15), (16, 11), (22, 15), (16, 20)], fill=SHADE, outline=EDGE)
    d.rectangle((14, 14, 17, 16), fill=PALE)


def crawler(d, f):
    """A low box on two treads, one bolt of which moves."""
    d.rounded_rectangle((8, 9, 23, 19), 4, fill=BODY, outline=EDGE)
    d.rectangle((12, 12, 19, 14), fill=DARK)
    d.rectangle((13, 12, 14, 13), fill=LIGHT)
    for x in (7, 17):
        d.rounded_rectangle((x, 19, x + 8, 23), 2, fill=SHADE, outline=EDGE)
        d.point((x + 2 + f * 2, 21), fill=PALE)


def hopper(d, f):
    """A tall pod with a nozzle on the left and two jointed legs."""
    squash = (0, 0, 0, 0, 0, 0, 0, 0, 2, 5, 8, 0, 0, 0, 0, 0)[f]
    tilt = (0, 0, 0, -1, -2, -3, -3, -2, 0, 0, 0, 0, -1, -2, -2, 0)[f]
    nozzle = 2 + max(0, f - 10)
    top = 8 + squash
    d.line([(29, top + 20), (25, 36), (27, 41)], fill=EDGE, width=3)
    d.line([(35, top + 20), (40, 34 + (f % 3 if f < 3 else 0)), (37, 41)], fill=EDGE, width=3)
    d.rounded_rectangle((25 + tilt, top, 39 + tilt, top + 24), 7, fill=BODY, outline=EDGE)
    d.rectangle((27 + tilt, top + 6, 33 + tilt, top + 10), fill=DARK)
    d.rectangle((28 + tilt, top + 7, 29 + tilt, top + 8), fill=LIGHT)
    d.rectangle((26 + tilt - nozzle, top + 14, 26 + tilt, top + 17), fill=SHADE, outline=EDGE)
    d.line([(29 + tilt, top + 20), (35 + tilt, top + 20)], fill=PALE)


def rotors(d, f):
    """Two rotor blades on a short mast."""
    spread = (11, 7, 3)[f]
    d.line([(24, 8), (24, 16)], fill=EDGE, width=2)
    for side in (-1, 1):
        x = 24 + side * 12
        d.line([(24, 9), (x, 9)], fill=EDGE)
        d.ellipse((x - spread, 6, x + spread, 11), fill=LIGHT, outline=EDGE)


def drop(d, f):
    """A drop growing at the nozzle (0-3), falling (4) and splashing (5-9)."""
    if f < 5:
        r = (1, 2, 3, 3, 4)[f]
        d.ellipse((24 - r, 8 - r, 24 + r, 8 + r + (f == 4) * 2), fill=LIGHT, outline=MID)
        return
    spread = (4, 8, 12, 16, 20)[f - 5]
    for side in (-1, 1):
        d.ellipse((24 + side * spread - 2, 10 + (f - 5) // 2, 24 + side * spread + 2, 14), fill=LIGHT, outline=MID)
    if f < 8:
        d.ellipse((24 - spread // 2, 11, 24 + spread // 2, 14), fill=MID)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    sheet('mellow', 16, 16, 4, orb)
    sheet('rio', 32, 32, 8, kite)
    sheet('sciser', 32, 32, 3, crawler)
    sheet('sciser_wall', 32, 32, 3, crawler, Image.Transpose.ROTATE_90)  # The wall on its right.
    sheet('kihunter', 64, 56, 16, hopper)
    sheet('kihunter_wings', 48, 32, 3, rotors)
    sheet('acid', 48, 16, 10, drop)
    print('wrote 7 enemy sheets')


if __name__ == '__main__':
    main()
