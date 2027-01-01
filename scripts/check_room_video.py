"""Verify room pixels from BlastEm VDP readback; render captures without desktop access."""
from pathlib import Path
import struct
import argparse
import numpy as np
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'tests/out'
HUD=32
NAMES=['ship','west-lower-door','east-lower-door','west-upper-door','east-upper-door','blocks','east-lower-open-overlap','east-open-overlap','zoomer','east-exit-overlap','east-exit-overlap']


def word(data,address):
    return int.from_bytes(data[address:address+2],'big')


def tile_pixel(vram,attr,x,y):
    if attr&0x800:x=7-x
    if attr&0x1000:y=7-y
    value=vram[(attr&0x7ff)*32+y*4+x//2]
    value=(value&15) if x&1 else value>>4
    return ((attr>>9)&0x30)+value if value else 0


def plane(vram,base,width,height,hscroll,vscroll):
    """hscroll: one value, or one for each of the 224 lines."""
    across=np.broadcast_to(hscroll,224)
    result=np.zeros((224,256),dtype='uint8')
    priority=np.zeros((224,256),dtype=bool)
    for y in range(224):
        for x in range(256):
            px=(x-int(across[y]))%(width*8);py=(y+vscroll)%(height*8)
            attr=word(vram,base+(py//8*width+px//8)*2)
            result[y,x]=tile_pixel(vram,attr,px%8,py%8)
            priority[y,x]=bool(attr&0x8000)
    return result,priority


def sprites(vram,base,only_palette=None,without_rain=False):
    result=np.zeros((224,256),dtype='uint8')
    priority=np.zeros((224,256),dtype=bool)
    # render_rain moves the engine's first entry to 64 - 5 columns * 7 rows.
    index=64-5*7 if without_rain else 0
    seen=set()
    while index not in seen:
        seen.add(index);entry=base+index*8
        y=(word(vram,entry)&1023)-128
        size=word(vram,entry+2);attr=word(vram,entry+4)
        x=(word(vram,entry+6)&511)-128
        width=((size>>10)&3)+1;height=((size>>8)&3)+1
        for sy in range(height*8) if only_palette is None or ((attr >> 13) & 3) == only_palette else []:
            for sx in range(width*8):
                xx=x+sx;yy=y+sy
                if not(0<=xx<256 and 0<=yy<224) or result[yy,xx]:continue
                tx=width*8-1-sx if attr&0x800 else sx
                ty=height*8-1-sy if attr&0x1000 else sy
                tile_attr=(attr&0xE000)|((attr&0x7ff)+(tx//8)*height+ty//8)
                pixel=tile_pixel(vram,tile_attr,tx%8,ty%8)
                if pixel:
                    result[yy,xx]=pixel;priority[yy,xx]=bool(attr&0x8000)
        index=size&127
        if not index:break
    return result,priority


def cave_view(name,h,vram,colors):
    if name in ('splash','bubbles'):
        # These views have no door or enemy sprites in PAL1.
        water,_=sprites(vram,h[70],only_palette=1)
        expected={20,24,30} if name=='splash' else {20,30}
        assert set(np.unique(water))-{0}==expected, f'{name}: unexpected water sprite colors'
        assert [h[i]&0xeee for i in (20,24,30)]==[0x444,0x666,0xaac], 'water shading'
    if name=='shaft':
        assert h[68:70]==(256,0), 'shaft visible before breaking the floor'
    if name=='map-station':
        assert h[68:70]==(0,0), 'unexpected map station camera'
    # The Landing Site has a sky: one scroll value a line, but not under the status bar.
    across=[[word(vram,h[72]+(4*max(y,HUD) if name.startswith('ship-') else 0)+2*p) for y in range(224)] for p in (0,1)]
    a,ap=plane(vram,h[64],h[66],h[67],across[0],h[73])
    b,bp=plane(vram,h[65],h[66],h[67],across[1],h[74])
    w,wp=plane(vram,h[75]&0xf800,32,32,0,0)
    height=(h[75]&0x7ff)*8
    a[:height],ap[:height]=w[:height],wp[:height]
    s,sp=sprites(vram,h[70])
    if name in ('watchers','watchers-jump'):
        # Read PAL1 separately to see the actual beam behind the suit, including streaming delay.
        row,col,top=(7,0,149) if name=='watchers' else (8,1,68)
        sheet=np.array(Image.open(ROOT/'res/images/player/samus_sheet.png'))
        suit=sheet[row*64:row*64+64,col*64:col*64+64]
        area=np.s_[top:top+64,96:160]
        inside=np.isin(sprites(vram,h[70],only_palette=1)[0][area],[19,23,24,27,28,29,30])
        bright=np.array([0,12,2,11,4,8,6,6,7,2,2,10,2,5,10,12])
        expected=32+np.where(inside,bright[suit],suit)
        opaque=suit!=0
        assert (inside & opaque).any() and (~inside & opaque).any(), 'suit must cross the beam edge'
        assert np.array_equal(s[area][opaque],expected[opaque]), name+': incorrect suit lighting'
        print(f'PASS VDP {name}: {(inside & opaque).sum()} suit pixels inside, {(~inside & opaque).sum()} outside')
    if name=='watchers-jump':
        # The vertical jump keeps the camera still while the angle changes. Check the actual VDP
        # planes under the light, excluding the pupil and any sprites in front of the beam.
        from build_watchers import EYE,LIT_ROCK,LIT_CAVE,take as remap
        assert h[71]==76 and h[68:70]==(962,512), 'unexpected eye jump camera'
        y,x=np.mgrid[:224,:256]
        distance=(x+h[68]-EYE[0])**2+(y+h[69]-EYE[1])**2
        beam=np.isin(s,[19,23,24,27,28,29,30]) & (y>=HUD) & (distance>18**2)
        expected=16+np.where(a,remap(a,LIT_ROCK),remap(b%16,LIT_CAVE))
        assert beam.sum()>4000 and np.any(beam & (a!=0)), 'missing light on the cave or rock'
        assert np.array_equal(s[beam],expected[beam]), 'eye light shifted relative to the room'
        print(f'PASS VDP eye: {beam.sum()} lit pixels match the cave and rock during the jump')
    result=np.zeros_like(a)
    for high in (False,True):
        for pixels,priority in ((b,bp),(a,ap),(s,sp)):
            take=(pixels!=0)&(priority==high)
            result[take]=pixels[take]
    Image.fromarray(colors[result]).save(OUT/f'blastem-{name}.png')
    print('VDP',name,'camera',h[68:70])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--menus',action='store_true')
    menus=parser.parse_args().menus
    suffix='-131072' if menus else ''
    headers=(OUT/f'scene-headers{suffix}.bin').read_bytes()
    data=(OUT/f'scene-vram{suffix}.bin').read_bytes()
    caves=['shaft','moat','splash','bubbles','map-entrance','map-station','terminal','region','gauntlet-entrance','gauntlet','statue','west-maw','climb','climb-alcove','climb-floor',
           'save-room','bombway','flyway','bomb-torizo','terminator','old-brain','elevator','save-station','old-brain-pit',
           'shaft-ride','blue-brinstar','morph-ball','watchers','watchers-jump','faces','construction','construction-floor','first-missile','brinstar-map','ride-back','elevator-top','red-door','red-door-brinstar','ship-hatch','ship-start',
           'torizo-statue','torizo-crumbling','torizo-eye','torizo-awake','torizo-orbs','torizo-waves','torizo-claw',
           'torizo-belly','torizo-headless','torizo-dying','torizo-prizes','torizo-gone',
           'menu-opening-1','menu-opening-text','menu-opening-2','menu-opening-3','menu-opening-back','menu-opening-last',
           'menu-title','menu-empty','menu-games','menu-copy','menu-sound','menu-over','menu-map','menu-equipment']
    names=[name for name in caves if name.startswith('menu-')] if menus else NAMES+caves
    count=len(names)
    assert len(headers)==count*152 and len(data)==count*65536,'Missing VDP readback'
    if not menus:
        fg=Image.open(ROOT/'res/images/maps/landing_site/foreground.png')
        bg=np.array(Image.open(ROOT/'res/images/maps/landing_site/background.png'))
    for i,name in enumerate(names):
        h=struct.unpack('>76H',headers[i*152:(i+1)*152]);vram=data[i*65536:(i+1)*65536]
        if menus:
            assert h[71]==56+i, f'Unexpected scene {h[71]} for {name}'
        colors=np.array([tuple(((c>>s)&7)*32 for s in (1,5,9)) for c in h[:64]],dtype='uint8')
        if menus:
            colors=colors//32*36  # The whole range, so that the pictures compare with the original's.
        if name in caves:
            cave_view(name,h,vram,colors)
            continue
        # The room has a sky: one scroll value a line. The game does not write those under the status bar.
        lines=[[word(vram,h[72]+4*max(y,HUD)+2*p) for y in range(224)] for p in (0,1)]
        a,ap=plane(vram,h[64],h[66],h[67],lines[0],h[73])
        b,bp=plane(vram,h[65],h[66],h[67],lines[1],h[74])
        expected=np.array(fg.crop((h[68],h[69],h[68]+256,h[69]+224)))
        # Transparent pixels have no palette identity in the VDP.
        expected[(expected&15)==0]=0
        mismatch=int(np.count_nonzero(a!=expected))
        if mismatch:
            Image.fromarray(colors[a]).save(OUT/f'blastem-{name}-plane.png')
        assert not mismatch,f'{name}: {mismatch} foreground pixels differ from source map (camera {h[68:70]})'
        # The whole frame, plus the one-tile collars above and below it, is high.
        yy,xx=np.indices((224,256));xx+=h[68];yy+=h[69]
        lips=np.zeros((224,256),dtype=bool)
        for dx,dy in ((0,608),(0,1120),(2272,352),(2272,1120)):
            lips |= (xx>=dx)&(xx<dx+32)&((yy>=dy-8)&(yy<dy+72))
        assert np.array_equal(ap,lips),name+': terrain priority escaped door frames'
        expected_bg=np.array([np.roll(bg[y+h[69]],lines[1][y]%256) for y in range(224)])+16
        assert np.array_equal(b[HUD:],expected_bg[HUD:]),name+': sky scroll/palette mismatch'
        # Check every CRAM entry used in the scene against the generated palette.
        source_palette=np.array(fg.getpalette()[:192],dtype='uint8').reshape(64,3)
        for pixel in np.unique(np.concatenate((a.ravel(),b.ravel()))):
            if pixel:assert np.array_equal(colors[pixel],source_palette[pixel]),f'{name}: CRAM {pixel}'
        # Etapa 7.1: the window replaces plane A over the status bar rows; the bar is opaque,
        # high priority (over the sprites) and drawn in the reserved terrain palette (PAL0).
        rows=h[75]&0x7ff
        if rows:
            w,wp=plane(vram,h[75]&0xf800,32,32,0,0)
            hud=slice(0,rows*8)
            assert np.all(w[hud]!=0) and np.all(wp[hud]),name+': status bar must be opaque and over the sprites'
            # The blinking centre of the 5x3 minimap alone can use PAL1.
            palettes=w[hud]//16
            allowed=np.zeros_like(palettes)
            allowed[16:24,224:232]=1
            assert np.all(palettes<=allowed),name+': unexpected status bar palette'
            a=a.copy();ap=ap.copy();a[hud]=w[hud];ap[hud]=wp[hud]
        s,sp=sprites(vram,h[70])
        composed=np.zeros((224,256),dtype='uint8')
        for pixels,pri,want_high in [(b,bp,False),(a,ap,False),(s,sp,False),
                                     (b,bp,True),(a,ap,True),(s,sp,True)]:
            take=(pixels!=0)&(pri==want_high);composed[take]=pixels[take]
        if 6 <= i < 8 or i >= 9:
            # Independently compare the open door sprite with its transparent source,
            # and prove the SAT order occludes actual Samus pixels at the metal jamb.
            door = np.array(Image.open(ROOT/'res/images/doors/door_cap.png'))[:,128:160][:,::-1]
            left = 2272 - h[68]
            top = 1120 - h[69]
            # Rain precedes the door in the SAT. Check the door against Samus underneath it.
            dry,_ = sprites(vram,h[70],without_rain=True)
            region = dry[top:top+64,left:left+32]
            solid = door != 0
            assert np.array_equal(region[solid], (door+16)[solid]), name+': door must lead the SAT'
            samus,_ = sprites(vram,h[70],only_palette=2)
            # The complete frame, including the central metal, is in front of Samus.
            overlap = solid & (samus[top:top+64,left:left+32] != 0)
            assert np.count_nonzero(overlap) > 0, name+': fixture does not overlap Samus'
            assert np.array_equal(composed[top:top+64,left:left+32][overlap], a[top:top+64,left:left+32][overlap]), name+': foreground frame must occlude Samus'
            assert not np.any((region[~solid] >= 16) & (region[~solid] < 32)), name+': opaque fill outside door shape'
            covered=lips[top:top+64,left:left+32] & (samus[top:top+64,left:left+32] != 0) & (a[top:top+64,left:left+32] != 0)
            assert np.count_nonzero(covered)>0,name+': fixture must overlap terrain frame'
            assert np.array_equal(composed[top:top+64,left:left+32][covered],a[top:top+64,left:left+32][covered]),name+': terrain frame must occlude Samus'
            exposed=(samus!=0)&~lips&(s==samus)
            print(f'PASS VDP {name}: {np.count_nonzero(covered)} Samus pixels behind terrain frame, {np.count_nonzero(exposed)} outside the frame')
            print(f'PASS VDP {name}: transparent underlay and {np.count_nonzero(overlap)} Samus pixels occluded by metal')
        Image.fromarray(colors[composed]).resize((768,672),Image.Resampling.NEAREST).save(OUT/f'blastem-{name}.png')
        print(f'PASS VDP {name}: foreground, palette and sky at {h[68]},{h[69]}')


if __name__=='__main__':main()
