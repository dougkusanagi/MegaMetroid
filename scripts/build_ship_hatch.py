"""Build the hatch of the ship (res/images/ship_hatch.png): what each drawing has over the shut one, in PAL0 of the Landing Site."""
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'res/images/starship-original-sgdk'
PALETTE = ROOT / 'res/images/maps/landing_site/foreground.png'
OUT = ROOT / 'res/images/ship_hatch.png'
FRAMES, BOX = 10, (80, 1, 112, 9)  # Of the ship's drawing; the hatch is 1 px in from its left.


def main():
    colors = Image.open(PALETTE).getpalette()[:48]
    bank = np.array(colors, int).reshape(16, 3)
    frames = [np.array(Image.open(SOURCE / f'starship_hatch_{i:02d}.png').convert('RGBA').crop(BOX)).astype(int) for i in range(FRAMES)]
    strips = []
    for frame in frames:
        rgb = frame[:, :, :3]
        solid = (frame[:, :, 3] > 0) & (rgb != (242, 29, 255)).any(2) & (frame != frames[0]).any(2)
        near = 1 + ((rgb[:, :, None] - bank[None, None, 1:]) ** 2).sum(3).argmin(2)
        strips.append(np.where(solid, near, 0))
    image = Image.fromarray(np.concatenate(strips, 1).astype('uint8'), 'P')
    image.putpalette(colors + [0] * (768 - 48))
    image.save(OUT, transparency=0)
    print(f'wrote {OUT.relative_to(ROOT)}')


if __name__ == '__main__':
    main()
