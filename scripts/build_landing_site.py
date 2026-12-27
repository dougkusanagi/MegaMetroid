"""Rebuild Landing Site art from cached original references, without an emulator.

The map uses palette attributes per 8x8 tile. PAL0 terrain, PAL1 sky/doors,
PAL2 unchanged Power Suit, PAL3 unchanged hardware beam colors plus ship shades.
No dithering, rescaling or hand-painted replacement tiles.
"""
from pathlib import Path
import json
import numpy as np
from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parents[1]
REF = ROOT / 'tests/reference/super_metroid/landing_site'
OUT = ROOT / 'res/images/maps/landing_site'


def hardware(color):
    return tuple(int(c) >> 5 for c in color)


def palette(image):
    p = image.getpalette()
    return [tuple(p[i:i+3]) for i in range(0, 48, 3)]


def save_indexed(data, colors, path):
    im = Image.fromarray(data.astype('uint8'))
    im = im.convert('P')
    im.putpalette([v for c in colors for v in c] + [0] * (768 - len(colors)*3))
    im.save(path, transparency=0)


# The sky of the ROM (extract_original_art.py), color by color. The greys are the ones on screen: the game
# lightens them while no lightning strikes. The VDP has three greys where the original has seven, all slightly blue
# on screen; a pair alternates its two entries pixel by pixel, a grey with a bluish one, for the tones between.
# 5, 6 and 7 are the clouds' alone: src/game.c flashes them.
SKY_COLORS = {(0, 8, 8): 1, (16, 16, 0): 1, (8, 32, 24): 2, (24, 40, 24): 3, (40, 48, 80): 4, (72, 64, 88): 4,
              (48, 64, 24): 8, (72, 96, 56): 8,
              (8, 8, 8): 3, (16, 8, 8): (3, 4), (24, 16, 16): (6, 4), (40, 32, 32): 6, (48, 40, 40): (6, 5),
              (56, 48, 48): (7, 5), (64, 56, 56): 7}
SKY_BANK = [(0, 0, 0), (0, 0, 0), (0, 1, 1), (1, 1, 1), (1, 1, 2), (2, 2, 3), (2, 2, 2), (3, 3, 3), (1, 2, 1)]


# The dark rock in front of the sky. Its five tones are too close for three bits a color: cut, they fall on black.
# They are adapted, lighter than the original's, with entries the terrain already has: navy, slate and a rosy light.
ROCK_COLORS = {(0, 0, 8): (0, 0, 32), (8, 8, 16): (32, 32, 64), (24, 24, 32): (32, 32, 64), (32, 32, 40): (96, 64, 64)}


def build_sky():
    art = np.array(Image.open(ROOT / 'res/images/maps/crateria/original-sky-91F8.png').convert('RGB'))
    out = np.zeros(art.shape[:2], np.uint8)
    odd = np.indices(out.shape).sum(axis=0) % 2
    for color, index in SKY_COLORS.items():
        pair = index if isinstance(index, tuple) else (index, index)
        here = (art == color).all(2)
        out[here] = np.where(odd, pair[1], pair[0])[here]
    assert out.all(), 'a color of the sky is not in SKY_COLORS'
    return out


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    (ROOT / 'tests/out').mkdir(parents=True, exist_ok=True)
    art = Image.open(REF/'foreground.png').convert('RGB')
    sky = np.all(np.array(art)==[53,133,186], axis=2)
    # Keep the reference terrain and sky beneath the doors. Door frames/caps are
    # transparent sprites; baking the closed cap here would leave it after opening.
    placements = [(0,608,False),(0,1120,False),(2272,352,True),(2272,1120,True)]
    # The reference sheet itself also contains the closed blue caps. Remove only
    # their exact source mask so opening reveals the sky, without erasing terrain.
    closed = np.array(Image.open(ROOT/'res/images/doors-original-sgdk/doors_door_r00.png'))[:,:32]
    cap_mask = np.isin(closed, [3,7,9])
    pixels = np.array(art)
    for x,y,flip in placements:
        mask = cap_mask[:,::-1] if flip else cap_mask
        pixels[y:y+64,x:x+32][mask] = [53,133,186]
        sky[y:y+64,x:x+32][mask] = True
    for color, tone in ROCK_COLORS.items(): pixels[(pixels==color).all(2)] = tone
    art = Image.fromarray(pixels)
    ship = Image.open(ROOT/'res/images/starship-original-sgdk/starship_hatch_00.png').convert('RGBA')
    art.paste(ship,(1057,1101),ship)
    # Any opaque object pixel must supersede the original sky placeholder.
    sky &= np.all(np.array(art)==[53,133,186], axis=2)
    rgb = np.array(art)
    # The rock is teal on screen; cutting its blue to three bits would turn it green. The darkest grass
    # shares the color: the status bar needs its entry.
    for dark in ((8,32,24),(24,40,24)): rgb[(rgb==dark).all(2)] = 8,32,32
    # Terrain colors sampled from the cached original room, not the edited map.
    terrain_colors = [(0,0,0),(0,0,8),(0,8,8),(8,8,16),(24,24,32),
                      (8,32,32),(32,32,40),(8,32,32),(40,48,80),(48,64,24),
                      (112,72,80),(72,64,88),(112,64,88),(72,96,56),(96,128,96)]
    terrain = [(0,0,0)] + [hardware(c) for c in terrain_colors]
    door_extra = [(0,68,152),(24,116,232),(120,172,232),(112,72,80),(144,104,112),(208,168,176)]
    bank1 = SKY_BANK + [hardware(c) for c in door_extra] + [(0,0,0)]
    # The last bank1 entry is free: keep it as the bright highlight for PAL1 enemies.
    bank1[15] = hardware((248,248,0))
    assert len(bank1)==16
    samus = [hardware(c) for c in palette(Image.open(ROOT/'res/images/samus-original-sgdk/palettes/pal_samus_power_suit.png'))]
    beam = Image.open(ROOT/'res/images/weapons-original-sgdk/weapons_power_beam.png')
    beam_colors = sorted({hardware(c) for c in np.array(beam.convert('RGB')).reshape(-1,3) if tuple(c)!=(0,136,255)})
    bank3 = [(0,0,0)] + beam_colors + [hardware(c) for c in [(0,0,0),(72,48,0),(128,96,0),(168,160,0),(0,160,72),(0,248,112)]]
    assert len(bank3)==16
    banks = np.array([terrain,bank1,samus,bank3],dtype=np.int16)
    h,w = rgb.shape[:2]
    tiles = (rgb//32).reshape(h//8,8,w//8,8,3).transpose(0,2,1,3,4).reshape(-1,64,3)
    mask = sky.reshape(h//8,8,w//8,8).transpose(0,2,1,3).reshape(-1,64)
    # Cache repeated source tiles; include transparency in the cache key.
    keys = np.concatenate((tiles.reshape(-1,192),mask),axis=1)
    unique,inverse=np.unique(keys,axis=0,return_inverse=True)
    pixels=unique[:,:192].reshape(-1,64,3).astype(np.int16)
    transparent=unique[:,192:].astype(bool)
    results=[]; errors=[]
    for number,bank in enumerate(banks):
        diff=pixels[:,:,None,:]-bank[None,None,1:,:]
        distance=(diff.astype(np.int32)**2 * [3,4,2]).sum(axis=3)
        if number==1:distance[:,:,4:7]=1000  # They flash with the sky.
        indices=distance.argmin(axis=2)+1
        error=distance.min(axis=2);error[transparent]=0
        results.append(indices);errors.append(error.sum(axis=1))
    chosen=np.array(errors).argmin(axis=0)
    indexed=np.zeros((len(unique),64),dtype=np.uint8)
    for i in range(4):
        selected=chosen==i
        indexed[selected]=results[i][selected]+16*i
    indexed[transparent]=0
    fg=indexed[inverse].reshape(h//8,w//8,8,8).transpose(0,2,1,3).reshape(h,w)
    colors=[tuple(int(v)*32 for v in c) for c in banks.reshape(-1,3)]
    save_indexed(fg,colors,OUT/'foreground.png')
    from hud_palette import reserve
    reserve(Image.open(OUT/'foreground.png')).save(OUT/'foreground.png', transparency=0)
    save_indexed(build_sky(),[tuple(v*32 for v in c) for c in bank1],OUT/'background.png')
    from build_beam_sheet import build as build_beam
    build_beam([tuple(v*32 for v in c) for c in bank3])
    report={'source':'tests/reference/super_metroid/landing_site/manifest.json',
        'ship':{'source':'starship_hatch_00.png','x':1057,'y':1101,'width':192,'height':80},
        'doors':[{'x':x,'y':y,'flip':flip} for x,y,flip in placements],
        'palette_tile_counts':np.bincount(chosen[inverse],minlength=4).tolist(),
        'limits':['Door underlay preserved; full doors rendered by sprites. Ship is static.',
                  'Per-tile palette choice approximates object colors to four CRAM banks.',
                  'Original beam colors preserved at 3-bit VDP precision; sky shades reduced to three greys and mixes with bluish ones.',
                  'Existing collision grid retained; ship is decorative.']}
    (OUT/'manifest.json').write_text(json.dumps(report,indent=2)+'\n')
    # A view composed from the actual indexed resources, useful for source-art QA.
    view=Image.open(OUT/'foreground.png').convert('RGBA')
    background=Image.open(OUT/'background.png').convert('RGB')
    for label,x,y in [('ship',1024,976),('west-door',0,1024),('east-door',2048,1024)]:
        preview=Image.new('RGB',(256,224))
        for row in range(224):preview.paste(background.crop((0,y+row,256,y+row+1)),(0,row))
        part=view.crop((x,y,x+256,y+224));preview.paste(part,(0,0),part)
        preview.resize((768,672),Image.Resampling.NEAREST).save(ROOT/'tests/out'/f'landing-{label}.png')
    print('Landing Site regenerated: terrain, sky, preserved door underlays, block tower and static ship.')


if __name__=='__main__': main()

