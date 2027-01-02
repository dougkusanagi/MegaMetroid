"""Build music for the sound chip of the Mega Drive from the sound program of the original (needs the ROM and ffmpeg).

The notes come from the sequence of the track. Each voice is played on its own, and the level of each of its partials,
measured 60 times a second, becomes the level of one operator, a plain sine: four to a channel. That fits the quiet
tracks, of few voices that swell and fade. The result is a VGM file, which rescomp turns into what XGM2 plays.

  python scripts/build_fm_music.py [--preview FOLDER]
"""
import argparse
import struct
from pathlib import Path

import numpy as np

from build_original_sounds import RATE, play
from build_title_music import ROOT

OUT = ROOT / 'res/sound/music/music_brinstar.vgm'
MUSIC_SET, TRACK = 0x06, 7
VOICES = 2
PEAK = 1.83  # Three times the recording it replaces: each channel goes out in 9 bits, and what is quiet turns into noise.
FPS, FRAME = 60, 735  # Samples of a frame in a VGM file, which counts 44100 a second.
CLOCK = 7670453
SILENT = 127  # Level of an operator that is off; each step is 0.75 dB.
QUIET = 78  # Steps: below this nothing is heard, and the operator goes off.
SMOOTH = 15  # Frames: what the measure adds to the levels is heard as roughness.
QUIETER = 0.8  # Quiet passages come closer to the loud ones: the sound chip has few steps for them.
# Steps of the 9 bits: a channel that reaches less is more noise than music. It goes off under the first, and comes back
# over the second.
OFF, ON = 1.5, 2
# Bytes that follow each command of the sequence, from $E0 on.
ARGUMENTS = [1, 1, 2, 3, 0, 1, 2, 1, 2, 1, 1, 3, 0, 1, 2, 3, 1, 3, 3, 0, 1, 3, 0, 3, 3, 3, 1, 2, 0, 0, 0, 0]
TEMPO = 0x1C
TUNING = [(26, 147.25), (10, 58.5)]  # Of each voice: a note and its frequency.
# Channel, voice and the partials of its four operators, over the frequency of the note. The third channel can give each
# operator any frequency: the partials around the fourth are what makes this voice flutter.
CHANNELS = [(0, 0, (1, 2, 5, 6)), (2, 0, (3, 3.842, 4, 4.158)), (1, 1, (2, 5, 9, 14)), (3, 1, (3, 1, 7, 12)), (4, 1, (4, 6, 8, 10))]
OPERATORS = (0, 8, 4, 12)  # Registers of the operators, in order.
THIRD = (0xA9, 0xAA, 0xA8, 0xA2)  # Their frequencies, in the third channel.


def word(memory, at):
    return memory[at] | memory[at + 1] << 8


def patterns(memory):
    """The patterns that play once and the ones that repeat."""
    at, order = word(memory, 0x5820 + 2 * (TRACK - 1)), []
    starts = {}
    while value := word(memory, at):
        starts[at] = len(order)
        if value == 0xFF:
            turn = starts[word(memory, at + 2)]
            return order[:turn], order[turn:]
        order.append(value)
        at += 2
    raise SystemExit('The track does not repeat')


def events(memory, at):
    """Commands of a voice: where each is and how long, in ticks; the lengths are of notes, ties and rests."""
    length = 0
    while code := memory[at]:
        start = at
        at += 1
        if code < 0x80:
            length = code
            at += memory[at] < 0x80
        elif code < 0xE0:
            yield start, code, length
        else:
            yield start, code, 0
            at += ARGUMENTS[code - 0xE0]


def pattern_ticks(memory, pattern):
    """A pattern is over when the first of its voices ends."""
    return min(sum(length for _, _, length in events(memory, word(memory, pattern + 2 * v))) for v in range(VOICES))


def notes(memory, order, voice):
    """The note of each tick; through a tie or a rest the last one goes on, as its echo does."""
    out, note = [], None
    for pattern in order:
        end = len(out) + pattern_ticks(memory, pattern)
        for _, code, length in events(memory, word(memory, pattern + 2 * voice)):
            if 0x80 <= code < 0xC8:
                note = code - 0x80
            out += [note] * length
        del out[end:]
    first = next(n for n in out if n is not None)
    return [first if n is None else n for n in out]


def hush(memory, voice):
    """All but silent, and not silent: the player stops at a long silence, and this voice may set the tempo."""
    for pattern in {p for part in patterns(memory) for p in part}:
        for at, code, _ in events(memory, word(memory, pattern + 2 * voice)):
            if code in (0xED, 0xEE):
                memory[at + 1 + (code == 0xEE)] = 8


def level(x, frequency, start, window):
    """How strong a partial of changing frequency is, each frame."""
    phase = np.cumsum(frequency) * (2 * np.pi / RATE)
    y = x * np.exp(-1j * phase)
    half = int(window * RATE)
    kernel = np.hanning(2 * half + 1)
    size = 1 << (len(y) + len(kernel)).bit_length()
    smooth = np.fft.ifft(np.fft.fft(y, size) * np.fft.fft(kernel / kernel.sum(), size))[half:half + len(y)]
    return 2 * np.abs(smooth[start])


def registers(frequency):
    block = 0
    number = frequency * 144 * (1 << 21) / CLOCK
    while number >= 2047.5:
        number /= 2
        block += 1
    return block << 3 | round(number) >> 8, round(number) & 255


def measure():
    """For each operator, frequency and level of each frame; and the frame the repeated part starts at."""
    held = []
    turns = []
    def keep(memory):
        once, again = patterns(memory)
        turns.append([pattern_ticks(memory, p) for p in once + again])
        held.append((len(once), [notes(memory, once + again, v) for v in range(VOICES)]))
    tick = 256 / TEMPO * 0.002
    seconds = 95
    mix = play(0, TRACK, seconds, MUSIC_SET, keep)
    second = play(0, TRACK, seconds, MUSIC_SET, lambda memory: hush(memory, 0))
    size = min(len(mix), len(second))
    voices = [mix[:size] - second[:size], second[:size]]
    (once, tracks), ticks = held[0], turns[0]
    intro, whole = sum(ticks[:once]), sum(ticks)
    # The sequence starts a moment after the program does: the moment that puts most of the sound on its notes.
    time = np.arange(size) / RATE
    def frequency(voice, start):
        at = ((time - start) / tick).astype(int).clip(0, whole - 1)
        note, hertz = TUNING[voice]
        return hertz * 2.0 ** ((np.array(tracks[voice])[at] - note) / 12)
    frames = lambda start, count: ((start + np.arange(count) / FPS) * RATE).astype(int).clip(0, size - 1)
    def heard(start):
        return sum((level(voices[v], frequency(v, start) * 2, frames(0, size * FPS // RATE), 0.05) ** 2).sum() for v in range(VOICES))
    starts = np.arange(0, 0.2, 0.02)
    start = float(max(starts, key=heard))
    count, turn = round(whole * tick * FPS), round(intro * tick * FPS)
    print(f'starts at {start:.2f} s, {intro * tick:.2f} s and then {(whole - intro) * tick:.2f} s again and again')
    gain = PEAK / np.abs(mix).max()
    out = []
    for channel, voice, partials in CHANNELS:
        base = frequency(voice, start)
        window = 0.045 if voice else 0.06
        out.append([(base[frames(start, count)] * p, gain * level(voices[voice], base * p, frames(start, count), window)) for p in partials])
    return soften(out), turn, count, mix * gain, start


def smooth(x, frames):
    kernel = np.hanning(frames + 2)[1:-1]
    return np.convolve(np.pad(x, frames, 'edge'), kernel / kernel.sum(), 'same')[frames:-frames]


def soften(operators):
    """Levels without the jitter of the measure, and with less distance between quiet and loud."""
    loud = smooth(np.sqrt(sum(a ** 2 for group in operators for _, a in group)), 61)
    lift = (np.maximum(loud / loud.max(), 0.01)) ** (QUIETER - 1)
    return [[(f, smooth(a, SMOOTH) * lift) for f, a in group] for group in operators]


def audible(group):
    """The frames a channel is worth hearing in."""
    out, on = [], False
    for reach in sum(a for _, a in group) * 256:
        on = reach > (OFF if on else ON)
        out.append(on)
    return out


def write(operators, turn, count):
    data, loop_at = bytearray(), 0
    def put(channel, register, value):
        data.extend((0x52 + (channel >= 3), register + (channel % 3 if register >= 0x30 and not 0xA8 <= register < 0xB0 else 0), value))
    data.extend(b'\x50\x9f\x50\xbf\x50\xdf\x50\xff')
    for register, value in ((0x22, 0), (0x27, 0x40), (0x2B, 0)):
        put(0, register, value)
    shown, tuned = {}, {}
    for c, (channel, _, partials) in enumerate(CHANNELS):
        for operator, partial in zip(OPERATORS, partials):
            put(channel, 0x30 + operator, 1 if channel == 2 else partial)
            for register, value in ((0x40, SILENT), (0x50, 31), (0x60, 0), (0x70, 0), (0x80, 15), (0x90, 0)):
                put(channel, register + operator, value)
        put(channel, 0xB0, 7)
        put(channel, 0xB4, 0xC0)
    levels = [[np.round(-20 * np.log10(np.maximum(a, 1e-6)) / 0.75) for _, a in group] for group in operators]
    heard = [audible(group) for group in operators]
    for frame in range(count):
        if frame == turn:
            loop_at = len(data)
            shown, tuned = {}, {}  # All of it again: what comes before is not the same the second time.
        for c, (channel, _, _) in enumerate(CHANNELS):
            for o in range(4):
                frequency = operators[c][o][0][frame]
                if channel != 2 and o:
                    frequency = None  # One for the whole channel.
                elif channel != 2:
                    frequency /= CHANNELS[c][2][0]
                if frequency and tuned.get((c, o)) != (pair := registers(frequency)):
                    register = THIRD[o] if channel == 2 else 0xA0
                    if channel == 2 and register == 0xA2:
                        register = 0xA0  # put adds the channel.
                    put(channel, register + 4, pair[0])
                    put(channel, register, pair[1])
                    tuned[c, o] = pair
                value = int(levels[c][o][frame])
                value = SILENT if value > QUIET or not heard[c][frame] else max(0, value)
                before = shown.get((c, o))
                if value != before:
                    put(channel, 0x40 + OPERATORS[o], value)
                    shown[c, o] = value
        if frame == 0:
            for channel, _, _ in CHANNELS:
                data.extend((0x52, 0x28, 0xF0 | channel + (channel >= 3)))
        data.append(0x62)
    data.append(0x66)
    header = bytearray(0x40)
    header[:4] = b'Vgm '
    for at, value in ((0x04, 0x40 + len(data) - 4), (0x08, 0x150), (0x0C, 3579545), (0x18, count * FRAME), (0x1C, 0x40 + loop_at - 0x1C),
                      (0x20, (count - turn) * FRAME), (0x24, FPS), (0x28, 0x100009), (0x2C, CLOCK), (0x34, 0x0C)):
        struct.pack_into('<I', header, at, value)
    return bytes(header + data)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--preview', type=Path, metavar='FOLDER', help='also write the original, at the same level, as a WAV')
    args = parser.parse_args()
    operators, turn, count, mix, start = measure()
    OUT.write_bytes(write(operators, turn, count))
    print(f'{OUT.name}: {OUT.stat().st_size} bytes, {count / FPS:.1f} s')
    if args.preview:
        import wave
        args.preview.mkdir(parents=True, exist_ok=True)
        with wave.open(str(args.preview / 'original.wav'), 'wb') as out:
            out.setparams((1, 2, RATE, 0, 'NONE', ''))
            out.writeframes((mix[int(start * RATE):] * 0.61 / PEAK * 32000).astype('<i2').tobytes())
