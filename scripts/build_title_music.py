"""Build the music of the title screen from the sound state of the original.

scripts/sm_title_reference.lua saves the memory and the registers of the sound processor during the opening;
--measure packs them as an SPC file, which ffmpeg (with libgme) plays. After a quiet opening the track repeats every
32.7 s: one whole turn of it is kept, at the half rate of XGM2, enough for a track with little above 3 kHz.
"""
import argparse
import gzip
import subprocess
import tempfile
import wave
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / 'tests/reference/super_metroid/title/title.spc.gz'
OUT = ROOT / 'res/sound/music/music_title_loop.wav'
STATE = 600  # Frame of the state: the track has just started.
RATE, OUT_RATE, BLOCK = 32000, 6650, 256  # XGM2 wants samples of whole 256-byte blocks.
PEAK = 0.95


def pack(folder):
    """An SPC file: the registers of the processor, its memory and the ones of the DSP."""
    state = dict(line.split('=') for line in (folder / f'title-spc-{STATE}.txt').read_text().split())
    value = lambda key: int({'true': 1, 'false': 0}.get(state['spc.' + key], state['spc.' + key]))
    memory = bytearray((folder / f'title-spcram-{STATE}.bin').read_bytes())
    memory[0xF1] = value('romEnabled') << 7 | value('timer2.enabled') << 2 | value('timer1.enabled') << 1 | value('timer0.enabled')
    memory[0xF2] = value('dspReg')
    for i in range(4):
        memory[0xF4 + i] = value(f'cpuRegs[{i}]')
    for i in range(3):
        memory[0xFA + i] = value(f'timer{i}.target') & 0xFF
    pc = value('pc')
    head = b'SNES-SPC700 Sound File Data v0.30\x1a\x1a\x1b\x1e' + bytes((pc & 0xFF, pc >> 8, *(value(k) for k in ('a', 'x', 'y', 'ps', 'sp'))))
    spc = head.ljust(0x100, b'\0') + memory + (folder / f'title-dsp-{STATE}.bin').read_bytes() + bytes(128)
    REFERENCE.parent.mkdir(parents=True, exist_ok=True)
    REFERENCE.write_bytes(gzip.compress(spc, 9, mtime=0))


def play(seconds):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'title.spc'
        path.write_bytes(gzip.decompress(REFERENCE.read_bytes()))
        raw = subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', str(path), '-t', str(seconds), '-ac', '1', '-ar', str(RATE), '-f', 's16le', '-'],
                             check=True, capture_output=True).stdout
    return np.frombuffer(raw, '<i2').astype(float) / 32768


def find_loop(x):
    """First sample of the repeated part, and its length."""
    loud = np.sqrt((x[:len(x) // 320 * 320].reshape(-1, 320) ** 2).mean(1))
    start = int(np.argmax(loud > 0.08)) * 320
    a = start + RATE
    probe = x[a:a + 8 * RATE]
    lags = np.arange(30 * RATE, 36 * RATE)
    size = 1 << (len(probe) + len(lags)).bit_length()
    piece = x[a + lags[0]:a + lags[0] + len(probe) + len(lags)]
    match = np.fft.irfft(np.fft.rfft(piece, size) * np.conj(np.fft.rfft(probe, size)), size)[:len(lags)]
    return start, int(lags[match.argmax()]), match.max() / (probe ** 2).sum()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--measure', type=Path, metavar='FOLDER', help='read the state saved by scripts/sm_title_reference.lua')
    args = parser.parse_args()
    if args.measure:
        pack(args.measure)
    x = play(100)
    start, length, match = find_loop(x)
    print(f'starts at {start / RATE:.2f} s, repeats every {length / RATE:.3f} s (match {match:.3f})')
    # The second turn: it starts with the tail of the first one, as every repetition does.
    blocks = round(length / RATE * OUT_RATE / BLOCK)
    count = blocks * BLOCK
    # Low-pass before going down, then pick the points so that the turn takes a whole number of blocks (under 0.4% off).
    taps = np.arange(-200, 201)
    kernel = np.sinc(taps * 2 * 3000 / RATE) * np.hamming(401)
    x = np.convolve(x, kernel / kernel.sum(), 'same')
    at = start + length + np.arange(count) * (length / count)
    y = np.interp(at, np.arange(len(x)), x)
    y *= PEAK / np.abs(y).max()
    with wave.open(str(OUT), 'wb') as out:
        out.setnchannels(1)
        out.setsampwidth(1)
        out.setframerate(OUT_RATE)
        out.writeframes(np.clip(np.round(y * 127 + 128), 0, 255).astype(np.uint8).tobytes())
    print(f'{OUT.relative_to(ROOT)}: {count} bytes, {count / OUT_RATE:.2f} s, speed {length / RATE / (count / OUT_RATE):.4f}')


if __name__ == '__main__':
    main()
