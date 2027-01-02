"""Build sounds and short pieces of music from the sound program of the original.

The state of the sound processor saved for the title (scripts/build_title_music.py) holds the program, its samples and
the common tracks. Asking it for another number, as the game does through its ports, plays that sound: ffmpeg (with
libgme) renders it. The outputs are versioned. Only a track of another music set needs the ROM, for its data.
"""
import argparse
import gzip
import subprocess
import tempfile
import wave
from pathlib import Path

import numpy as np

from build_title_music import REFERENCE, ROOT

RATE, BLOCK = 32000, 256  # XGM2 wants samples of whole 256-byte blocks.
OUT = ROOT / 'res/sound/original'
# Name: library (1 to 3) or 0 for the music, number asked, seconds to render, output rate, peak.
SOUNDS = {
    'skree_dive': (2, 0x5B, 1, 13300, 0.8),
    'skree_burrow': (2, 0x5C, 1, 13300, 0.8),
    'maw_bite': (2, 0x2F, 1, 13300, 0.6),
    'alcoon_rise': (2, 0x5E, 1, 13300, 0.8),
    'alcoon_spit': (2, 0x3F, 1, 13300, 0.8),
    'rio_swoop': (2, 0x65, 1, 13300, 0.8),
    'kihunter_spit': (2, 0x4C, 1, 13300, 0.8),
    'torizo_cry': (2, 0x27, 2, 13300, 0.9),
    'torizo_step': (2, 0x4B, 1, 13300, 0.8),
    'torizo_wave': (2, 0x48, 1, 13300, 0.8),
    'eye_ray': (2, 0x17, 3, 13300, 0.6),
    'water_enter': (2, 0x0D, 1, 13300, 0.7),
    'water_leave': (2, 0x0E, 1, 13300, 0.7),
    'bubble_1': (2, 0x0F, 1, 13300, 0.5),
    'bubble_2': (2, 0x11, 1, 13300, 0.5),
    'spin_water': (1, 0x2F, 1, 13300, 0.7),
    'low_energy': (3, 2, 4, 13300, 0.4),
    'elevator': (3, 0x0B, 4, 13300, 0.4),
    'hatch_open': (3, 0x14, 3, 6650, 0.7),
    'hatch_shut': (3, 0x15, 3, 6650, 0.7),
    'save': (1, 0x2E, 4, 13300, 0.8),
    'item_fanfare': (0, 2, 7, 6650, 0.9),
    'death_music': (0, 5, 5.3, 6650, 0.9),
}
# Name: turns of the repeated part to keep, shortest period to look for (samples at RATE).
LOOPS = {'low_energy': (4, 1600), 'elevator': (4, 1600), 'eye_ray': (4, 1600)}
# Tracks that are not among the common ones: their music set, for the table at $8F:E7E1.
MUSIC_SETS = {'death_music': 0x39}


def play(library, number, seconds, music_set=None, change=None):
    """change, if any, gets the 64 KB of the sound processor and may edit them before it starts."""
    spc = bytearray(gzip.decompress(REFERENCE.read_bytes()))
    if music_set is not None:
        from extract_original_art import DEFAULT_ROM, Rom, load_rom
        rom = Rom(load_rom(DEFAULT_ROM))
        at = rom.at(*rom.pointer(0x8F, 0xE7E1 + music_set))
        while size := rom.data[at] | rom.data[at + 1] << 8:  # Blocks: size, address and data.
            to = 0x100 + (rom.data[at + 2] | rom.data[at + 3] << 8)
            spc[to:to + size] = rom.data[at + 4:at + 4 + size]
            at += 4 + size
    if change:
        memory = spc[0x100:0x10100]
        change(memory)
        spc[0x100:0x10100] = memory
    ports = [0, 0, 0, 0]
    ports[library] = number
    spc[0x100 + 0xF4:0x100 + 0xF8] = bytes(ports)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'sound.spc'
        path.write_bytes(spc)
        raw = subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', str(path), '-t', str(seconds), '-ac', '1', '-ar', str(RATE), '-f', 's16le', '-'],
                             check=True, capture_output=True).stdout
    return np.frombuffer(raw, '<i2').astype(float) / 32768


def resample(x, rate, start, length, count):
    """count points of a stretch of x, after a low-pass for the new rate."""
    taps = np.arange(-200, 201)
    kernel = np.sinc(taps * 0.9 * rate / RATE) * np.hamming(401)
    x = np.convolve(x, kernel / kernel.sum(), 'same')
    return np.interp(start + np.arange(count) * (length / count), np.arange(len(x)), x)


def build(name):
    library, number, seconds, rate, peak = SOUNDS[name]
    x = play(library, number, seconds, MUSIC_SETS.get(name))
    loud = np.nonzero(np.abs(x) > 0.004)[0]
    start = max(0, loud[0] - 32)
    if name in LOOPS:  # Whole turns of the repeated part, in whole blocks.
        turns, shortest = LOOPS[name]
        start += RATE // 2
        probe = x[start:start + RATE // 2]
        lags = range(shortest, RATE)
        match = [np.dot(probe, x[start + k:start + k + len(probe)]) / np.linalg.norm(x[start + k:start + k + len(probe)]) for k in lags]
        length = turns * (shortest + int(np.argmax(match)))
        count = round(length / RATE * rate / BLOCK) * BLOCK
        print(f'  repeats every {length / turns / RATE:.4f} s, match {max(match) / np.linalg.norm(probe):.3f}, speed {length / RATE * rate / count:.4f}')
    else:
        length = loud[-1] - start
        count = -(-int(length / RATE * rate) // BLOCK) * BLOCK
        length = count * RATE / rate
    y = resample(x, rate, start, length, count)
    y *= peak / np.abs(y).max()
    if name not in LOOPS:
        y[-64:] *= np.linspace(1, 0, 64)
    OUT.mkdir(parents=True, exist_ok=True)
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as out:
        out.setnchannels(1)
        out.setsampwidth(1)
        out.setframerate(rate)
        out.writeframes(np.clip(np.round(y * 127 + 128), 0, 255).astype(np.uint8).tobytes())
    print(f'{name}: {count} bytes, {count / rate:.2f} s')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('names', nargs='*', help='only these; all by default')
    for sound in parser.parse_args().names or SOUNDS:
        build(sound)
