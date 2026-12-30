"""Build the music of the rooms from the sound program of the original (needs the ROM and ffmpeg).

Each track is an opening, played once, and a body that repeats. find_loop measures the length of the turn on the sound
itself; TRACKS says where the body starts, the first second that sounds the same one turn later (--measure prints them).
"""
import argparse
import wave

import numpy as np

from build_original_sounds import BLOCK, RATE, play
from build_title_music import ROOT

OUT = ROOT / 'res/sound/music'
OUT_RATE = 6650  # Half the rate of XGM2 (ADR 0008).
FADE = 256  # The end of a body turns into what comes before its start, so that the seam does not click.
# Name: music set (table at $8F:E7E1; None: a common track), track, start of the body and rough length of a turn, in
# seconds, and peak. The peaks keep the balance of the original; the quiet cave is louder, above the noise of 8 bits.
TRACKS = {
    'music_brinstar': (0x06, 7, 20, 66.5, 0.61),
    'music_boss': (0x24, 6, 18, 23.5, 0.5),
    'music_cave': (None, 3, 0, 20.7, 0.35),
}


def find_loop(x, seconds):
    """Samples of a turn, near the given length, and how well one matches the next."""
    at, size = 40 * RATE, 8 * RATE
    lags = np.arange(int((seconds - 0.4) * RATE), int((seconds + 0.4) * RATE))
    probe, piece = x[at:at + size], x[at + lags[0]:at + lags[-1] + size]
    points = 1 << (len(piece) + size).bit_length()
    match = np.fft.irfft(np.fft.rfft(piece, points) * np.conj(np.fft.rfft(probe, points)), points)[:len(lags)]
    return int(lags[match.argmax()]), match.max() / (probe @ probe)


def write(name, y):
    with wave.open(str(OUT / f'{name}.wav'), 'wb') as out:
        out.setnchannels(1)
        out.setsampwidth(1)
        out.setframerate(OUT_RATE)
        out.writeframes(np.clip(np.round(y * 127 + 128), 0, 255).astype(np.uint8).tobytes())
    print(f'  {name}: {len(y)} bytes, {len(y) / OUT_RATE:.2f} s')


def build(name, measure):
    music_set, track, start, seconds, peak = TRACKS[name]
    x = play(0, track, int(50 + seconds), music_set)
    x = x[max(0, np.argmax(np.abs(x) > 0.004) - 32):]
    length, match = find_loop(x, seconds)
    count = round(length / RATE * OUT_RATE / BLOCK) * BLOCK
    step = length / count
    print(f'{name}: turn of {length / RATE:.3f} s, match {match:.3f}, speed {step * OUT_RATE / RATE:.4f}')
    if measure:
        for at in range(0, 30):
            a, b = x[at * RATE:at * RATE + RATE // 2], x[at * RATE + length:at * RATE + length + RATE // 2]
            print(f'  {at:2d} s  {a @ b / np.sqrt((a @ a) * (b @ b) + 1e-9):+.2f}')
        return
    opening = round(start * RATE / step / BLOCK) * BLOCK
    skip = 0 if opening else length  # Without an opening the body is the second turn, with the tail of the first.
    taps = np.arange(-200, 201)
    kernel = np.sinc(taps * 2 * 3000 / RATE) * np.hamming(401)
    x = np.convolve(x, kernel / kernel.sum(), 'same')
    y = np.interp(skip + np.arange(opening + count) * step, np.arange(len(x)), x)
    before = np.interp(skip + np.arange(opening - FADE, opening) * step, np.arange(len(x)), x)
    y[-FADE:] += (before - y[-FADE:]) * np.linspace(0, 1, FADE)
    y *= peak / np.abs(y).max()
    if opening:
        write(f'{name}_intro', y[:opening])
    write(f'{name}_loop', y[opening:])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('names', nargs='*', help='only these; all by default')
    parser.add_argument('--measure', action='store_true', help='print how each second matches one turn later')
    args = parser.parse_args()
    for name in args.names or TRACKS:
        build(name, args.measure)
