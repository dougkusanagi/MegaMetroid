"""Builds the ROM with the SGDK tools directly: same steps and flags as makefile.gen's release target.

The make 3.81 and the sh of the SGDK no longer run on this Windows (see MEMORY.md), so nothing here goes
through a shell. Objects are compiled in parallel and only when a source, header or flag changed.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import hashlib
import os
import shlex
import shutil
import subprocess
import sys
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--sgdk', default=os.environ.get('GDK', 'D:/apps/sgdk'))
parser.add_argument('--java', default='java')
parser.add_argument('--out', default='out')
parser.add_argument('--smoke', action='store_true', help='tests/rom_smoke.c instead of src/main.c')
parser.add_argument('--define', default='', help='extra compiler flags')
args = parser.parse_args()

os.chdir(Path(__file__).resolve().parent.parent)
sdk = Path(args.sgdk).as_posix().rstrip('/')
tools = f'{sdk}/bin'
out = Path(args.out)
INCLUDES = ['-I.', '-Iinc', '-Isrc', '-Ires', f'-I{sdk}/inc', f'-I{sdk}/res', f'-B{tools}']
BASE = shlex.split(args.define) + [
    '-DSGDK_GCC', '-m68000', '-Wall', '-Wextra', '-Wno-shift-negative-value', '-Wno-main',
    '-Wno-unused-parameter', '-fno-builtin', '-ffunction-sections', '-fdata-sections', '-fms-extensions', *INCLUDES]
OPTIMIZE = ['-O3', '-fuse-linker-plugin', '-fno-web', '-fno-gcse', '-fomit-frame-pointer', '-flto',
            '-ffat-lto-objects']
ASM = ['-x', 'assembler-with-cpp', '-Wa,--register-prefix-optional,--bitwise-or']


def run(*command):
    result = subprocess.run([str(c) for c in command], capture_output=True, text=True, errors='replace')
    text = (result.stdout + result.stderr).strip()
    if result.returncode:
        raise SystemExit(f'{" ".join(map(str, command[:1]))} failed ({result.returncode}):\n{text}')
    return text


def dependencies(path):
    """Prerequisites of a make-style .d file, or None if it was never written."""
    if not path.exists():
        return None
    text = path.read_text(errors='replace').replace('\\\n', ' ').replace('\\\r\n', ' ')
    names = []
    for line in text.splitlines():
        # The target may hold a drive letter, so split at the colon followed by a space.
        names += line.partition(': ')[2].replace('\\ ', '\0').split()
    return [Path(n.replace('\0', ' ')) for n in names]


def stale(target, inputs):
    if inputs is None or not target.exists():
        return True
    built = target.stat().st_mtime_ns
    return any(not p.exists() or p.stat().st_mtime_ns > built for p in inputs)


def object_of(source):
    return (out / source).with_suffix('.o')


def compile_resource(source):
    target = object_of(source)
    depend = target.with_suffix('.d')
    if not stale(target, dependencies(depend)):
        return ''
    # Intermediates stay in the output directory, so two output directories can be built at once.
    listing = target.with_suffix('.rs')
    header = source.with_suffix('.h')
    before = header.read_bytes() if header.exists() else None
    stamp = header.stat() if header.exists() else None
    text = run(args.java, '-jar', f'{tools}/rescomp.jar', source.as_posix(), listing.as_posix(),
               '-dep', target.as_posix())
    # rescomp writes the header beside the listing; an unchanged one keeps its date in res/.
    made = listing.with_suffix('.h')
    if made.exists():
        data = made.read_bytes()
        if data != before:
            header.write_bytes(data)
        made.unlink()
    elif stamp and header.read_bytes() == before:
        os.utime(header, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
    run(f'{tools}/gcc.exe', *ASM, *BASE, *OPTIMIZE, '-c', listing, '-o', target)
    listing.unlink()
    return text


def compile_source(source):
    target = object_of(source)
    if not stale(target, dependencies(target.with_suffix('.d'))):
        return ''
    return run(f'{tools}/gcc.exe', *BASE, *OPTIMIZE, '-MMD', '-c', source.as_posix(), '-o', target.as_posix())


started = time.time()
resources = sorted(Path('res').glob('*.res'))
sources = sorted(p for p in Path('src').rglob('*.c') if p.name != 'rom_head.c')
if args.smoke:
    sources = [p for p in sources if p.name != 'main.c'] + [Path('tests/rom_smoke.c')]
for path in resources + sources:
    object_of(path).parent.mkdir(parents=True, exist_ok=True)

# A change of flags rebuilds everything, as each object depends on them.
flags = out / 'flags.txt'
current = ' '.join(BASE + OPTIMIZE)
if not flags.exists() or flags.read_text() != current:
    for path in resources + sources:
        object_of(path).unlink(missing_ok=True)
    flags.write_text(current)

boot = Path('src/boot')
boot.mkdir(parents=True, exist_ok=True)
if not (boot / 'sega.s').exists():
    shutil.copyfile(f'{sdk}/src/boot/sega.s', boot / 'sega.s')
# sega.s includes "out/rom_head.bin" by that name, whatever the output directory is.
head = Path('out/rom_head.bin')
if stale(out / 'sega.o', [boot / 'rom_head.c', boot / 'sega.s', head]):
    head.parent.mkdir(exist_ok=True)
    run(f'{tools}/gcc.exe', *BASE, '-c', boot / 'rom_head.c', '-o', out / 'rom_head.o')
    # The two builds share this include. Keep its timestamp when the bytes match.
    pending = out / 'rom_head.pending.bin'
    run(f'{tools}/objcopy.exe', '-O', 'binary', out / 'rom_head.o', pending)
    if head.exists() and pending.read_bytes() == head.read_bytes():
        pending.unlink()
    else:
        pending.replace(head)
    run(f'{tools}/gcc.exe', *ASM, *BASE, *OPTIMIZE, '-c', boot / 'sega.s', '-o', out / 'sega.o')

with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as pool:
    for text in pool.map(compile_resource, resources):  # First: they write the headers the C files include.
        if 'rror' in text:
            print(text)
    for source, text in zip(sources, pool.map(compile_source, sources)):
        if text:
            print(text, file=sys.stderr)
compiled = time.time()

objects = [object_of(p).as_posix() for p in resources + sources]
rom, image = out / 'rom.bin', out / 'rom.out'
# LTO dominates a repeat build. Include the ordered inputs and verify every output before reuse.
def fingerprint(paths):
    digest = hashlib.sha256()
    for path in map(Path, paths):
        digest.update(str(path).encode() + b'\0')
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


stamp = out / 'link.sha256'
inputs = fingerprint([__file__, 'scripts/finalize_rom.py', 'src/boot/md.ld', flags, out / 'sega.o',
                      *objects, f'{sdk}/lib/libmd.a', f'{sdk}/lib/libgcc.a',
                      *(f'{tools}/{name}' for name in ('gcc.exe', 'ld.exe', 'lto1.exe', 'lto-wrapper.exe',
                          'liblto_plugin.dll', 'nm.exe', 'objcopy.exe', 'sizebnd.jar'))])
outputs = [image, out / 'symbol.txt', rom]
if stamp.is_file() and all(p.is_file() for p in outputs) and stamp.read_text() == inputs + fingerprint(outputs):
    print(f'Unchanged link inputs and outputs, reused {rom} in {time.time() - started:.1f}s')
    sys.exit(0)
# -flto=1: a parallel link makes the compiler call make and sh, the ones that no longer work.
run(f'{tools}/gcc.exe', '-m68000', f'-B{tools}', '-n', '-T', 'src/boot/md.ld', '-nostdlib', out / 'sega.o', *objects,
    f'{sdk}/lib/libmd.a', f'{sdk}/lib/libgcc.a', '-o', image, '-Wl,--gc-sections', '-flto=1', '-ffat-lto-objects')
(out / 'symbol.txt').write_text(
    run(f'{tools}/nm.exe', f'--plugin={tools}/liblto_plugin.dll', '-n', '-l', image) + '\n')
low_end = next(int(line.split()[0], 16) for line in (out / 'symbol.txt').read_text().splitlines() if line.split()[2:3] == ['_low_end'])
print(f'Code and sounds: {low_end & 0xFFFFFFFF} bytes, {0x200000 - low_end} bytes free below the SRAM')
candidate = out / 'rom.pending.bin'
try:
    run(f'{tools}/objcopy.exe', '-O', 'binary', image, candidate)
    used = candidate.stat().st_size
    run(args.java, '-jar', f'{tools}/sizebnd.jar', candidate, '-sizealign', '131072', '-checksum')
    print(run(sys.executable, 'scripts/finalize_rom.py', candidate, str(used)))
    candidate.replace(rom)
    stamp.write_text(inputs + fingerprint(outputs))
finally:
    candidate.unlink(missing_ok=True)
print(f'objects {compiled - started:.1f}s, link {time.time() - compiled:.1f}s')
