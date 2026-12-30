"""Finalize a conventional Genesis cartridge header, then verify the artifact."""
from pathlib import Path
import hashlib
import sys

rom = Path(sys.argv[1])
data = bytearray(rom.read_bytes())
# The cartridge ends at $400000 (ADR 0016). Keep these checks active under python -O.
limit = 0x400000
used = int(sys.argv[2]) if len(sys.argv) > 2 else len(data)
if len(data) > limit:
    raise SystemExit(f'ROM exceeds the cartridge by {len(data) - limit} bytes after alignment')
if not 512 <= used <= len(data) or len(data) % 2 or data[0x100:0x110] != b'SEGA MEGA DRIVE ':
    raise SystemExit('Invalid Genesis ROM size or header')
data[0x1a4:0x1a8] = (len(data) - 1).to_bytes(4, 'big')
checksum = sum(int.from_bytes(data[i:i+2], 'big') for i in range(512, len(data), 2)) & 0xffff
data[0x18e:0x190] = checksum.to_bytes(2, 'big')
rom.write_bytes(data)
if rom.read_bytes() != data:
    raise SystemExit('ROM verification failed after writing')
if len(sys.argv) > 2:
    print(f'Before alignment: {used} bytes, {limit - used} bytes free in the cartridge')
print(f'ROM: {len(data)} bytes, Genesis checksum {checksum:04X}, SHA256 {hashlib.sha256(data).hexdigest()}')
