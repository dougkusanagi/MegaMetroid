"""LZ4W packer: what lz4w_unpack of SGDK reads, smaller than what its lz4w.jar writes.

It looks for the cheapest way to cut each block, and a block can also copy from the packed ones that come before it in
the ROM: the unpacker reaches 32 KB back from where it is reading, and the words kept as they are in those serve it well.
"""
import numpy as np

FAR = 0x4001  # Words: how far back the long form reaches.
NEAR, SHORT, LONG = 256, 16, 257  # Of the short form, how far; and the longest copy of each form, in words.


def same(a, at, b, to, limit):
    """How many words are the same from there on."""
    limit = min(limit, len(b) - to)
    size = 0
    while size < limit and a[at + size] == b[to + size]:
        size += 1
    return size


def pack_block(words, rom, seen):
    """One block, given the packed ones before it, rom, and where each three words of them are, seen."""
    count, here = len(words), {}
    near, own, old = [], [], []  # Longest copies at each place: length and where from.
    for i in range(count):
        best = {'near': (0, 0), 'own': (0, 0), 'old': (0, 0)}
        for at in reversed(here.get(tuple(words[i:i + 2]), ())):
            size = same(words, at, words, i, LONG)
            if i - at <= NEAR and min(size, SHORT) > best['near'][0]:
                best['near'] = min(size, SHORT), at
            if size > best['own'][0]:
                best['own'] = size, at
        # From here on the block takes at most one word of header each 15, so this is always within reach.
        reach = len(rom) + i + i // 15 + 8 - FAR
        for at in reversed(seen.get(tuple(words[i:i + 3]), ())):
            if at < reach:
                break
            size = same(rom, at, words, i, min(LONG, len(rom) - at))
            if size > best['old'][0]:
                best['old'] = size, at
        here.setdefault(tuple(words[i:i + 2]), []).append(i)
        near.append(best['near']); own.append(best['own']); old.append(best['old'])
    # Backwards, the cost in words of the rest of the block if a piece starts there.
    cost = np.zeros(count + 1, int)
    copy_cost, copy, piece = np.full(count + 1, 1 << 30), [None] * (count + 1), [None] * count
    for i in range(count - 1, -1, -1):
        for name, (size, at), least, extra in (('near', near[i], 2, 0), ('own', own[i], 3, 1), ('old', old[i], 3, 1)):
            if size < least:
                continue
            rest = cost[i + least:i + size + 1][::-1]  # The longest of the equal ones: less pieces to unpack.
            k = int(rest.argmin())
            if rest[k] + extra < copy_cost[i]:
                copy_cost[i], copy[i] = rest[k] + extra, (name, size - k, at)
        runs = np.arange(min(15, count - i) + 1)
        with_copy = 1 + runs + copy_cost[i + runs]
        alone = 1 + runs + cost[i + runs]
        alone[0] = 1 << 30
        k, j = int(with_copy.argmin()), int(alone.argmin())
        cost[i], piece[i] = (with_copy[k], (k, True)) if with_copy[k] <= alone[j] else (alone[j], (j, False))
    out, i = [], 0
    while i < count:
        run, copies = piece[i]
        plain = words[i:i + run]
        i += run
        if not copies:
            out += [run << 12, *plain]
            continue
        name, size, at = copy[i]
        if name == 'near':
            out += [run << 12 | size - 1 << 8 | i - at - 1, *plain]
        else:
            out += [run << 12 | size - 2, *plain]
            back = i - at if name == 'own' else len(rom) + len(out) + 1 - at
            assert 1 <= back <= FAR
            out.append(-(back - 1) & 0x7FFF | (0x8000 if name == 'old' else 0))
        i += size
    return out + [0, 0]


def unpack(rom, at):
    """What lz4w_unpack does, in words."""
    out = []
    while True:
        head = rom[at]
        run, size, low = head >> 12, head >> 8 & 15, head & 255
        out += rom[at + 1:at + 1 + run]
        at += 1 + run
        if size:
            source, start, size = out, len(out) - low - 1, size + 1
        elif low:
            back = (-rom[at] & 0x7FFF) + 1
            at += 1
            source, start = (rom, at - back) if rom[at - 1] & 0x8000 else (out, len(out) - back)
            size = low + 2
        elif run:
            continue
        else:
            return out
        assert start >= 0
        for k in range(size):
            out.append(source[start + k])


def pack(blocks):
    """The packed blocks, to be kept together and in this order."""
    rom, seen, packed = [], {}, []
    for block in blocks:
        assert len(block) % 2 == 0, 'whole words only'
        words = np.frombuffer(block, '>u2').tolist()
        out = pack_block(words, rom, seen)
        start = len(rom)
        rom += out
        for i in range(max(0, start - 2), len(rom) - 2):
            seen.setdefault(tuple(rom[i:i + 3]), []).append(i)
        assert unpack(rom, start) == words, 'the block does not unpack'
        packed.append(np.array(out, '>u2').tobytes())
    return packed
