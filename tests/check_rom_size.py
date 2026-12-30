"""Exercise the cartridge limit even with Python assertions disabled."""
from pathlib import Path
import subprocess
import sys
import tempfile

limit = 0x400000
with tempfile.TemporaryDirectory() as folder:
    rom = Path(folder) / 'test.bin'
    data = bytearray(limit)
    data[0x100:0x110] = b'SEGA MEGA DRIVE '
    rom.write_bytes(data)
    command = [sys.executable, '-O', 'scripts/finalize_rom.py', rom, str(limit - 32)]
    result = subprocess.run(command, check=True, capture_output=True, text=True)
    if '32 bytes free' not in result.stdout or rom.read_bytes()[0x1a4:0x1a8] != bytes.fromhex('003fffff'):
        raise SystemExit('Incorrect size at the cartridge limit')
    data.extend(b'XX')
    rom.write_bytes(data)
    result = subprocess.run(command, capture_output=True, text=True)
    if not result.returncode or 'exceeds the cartridge' not in result.stderr or rom.read_bytes() != data:
        raise SystemExit('Oversized ROM must be rejected before writing')
