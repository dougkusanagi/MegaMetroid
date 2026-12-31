"""Small GDB remote client for the local BlastEm 68000 stub."""
import socket
import time


def run(port, process, symbols, part, fields, timeout, capture_dir=None):
    deadline = time.monotonic() + timeout

    def remaining():
        left = deadline - time.monotonic()
        if left <= 0:
            raise TimeoutError('GDB session timed out')
        return left

    while True:
        if process.poll() is not None:
            raise OSError('BlastEm exited before connecting')
        try:
            # BlastEm accepts one connection. Never abandon a pending handshake
            # just because the client did not get scheduled within 100 ms.
            sock = socket.create_connection(('127.0.0.1', port), timeout=remaining())
            break
        except ConnectionRefusedError:
            remaining()
            time.sleep(.02)

    ack = b''

    def packet(command, expected=None):
        nonlocal ack
        body = command.encode()
        sock.settimeout(remaining())
        sock.sendall(ack + b'$' + body + b'#%02x' % (sum(body) & 255))
        data = bytearray()
        while len(data) < 5 or data[-3] != ord('#'):
            sock.settimeout(remaining())
            chunk = sock.recv(4096)
            if not chunk or len(data) > 8192 or chunk.startswith(b'-'):
                raise OSError(f'GDB did not accept {command}')
            data.extend(chunk)
        payload = data[2:-3]
        if data[:2] != b'+$' or sum(payload) & 255 != int(data[-2:], 16):
            raise ValueError(f'Bad GDB packet for {command}')
        # Acknowledge the previous response together with the next request.
        ack = b'+'
        if expected is not None and payload != expected:
            raise ValueError(f'GDB {command}: {payload!r}')
        return payload.decode('ascii')

    def read(address, size):
        data = bytes.fromhex(packet(f'm{address:x},{size:x}'))
        if len(data) != size:
            raise ValueError(f'Invalid read at {address:x}')
        return data

    def resume():
        packet('c', b'S05')
        regs = bytes.fromhex(packet('g'))
        if len(regs) != 72:
            raise ValueError('Expected 68000 registers')
        return int.from_bytes(regs[68:], 'big') & 0xffffff, int.from_bytes(regs[60:64], 'big') & 0xffffff

    def address(name):
        return int(symbols[name], 16) & 0xffffff

    with sock:
        sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        packet('?', b'S05')
        for name in ('mm_smoke_finish', '__ErrorHandler'):
            if name in symbols:
                packet(f'Z0,{address(name):x},2', b'OK')
        if part:
            begin = address('mm_smoke_begin')
            packet(f'Z0,{begin:x},2', b'OK')
            pc, sp = resume()
            if pc != begin:
                raise ValueError(f'Unexpected stop before group selection: PC={pc:x} SP={sp:x}')
            packet(f'z0,{begin:x},2', b'OK')
            packet(f'M{address("mm_smoke_part"):x},4:{part:08x}', b'OK')
        if capture_dir is not None:
            ready = address('mm_smoke_video_ready')
            packet(f'Z0,{ready:x},2', b'OK')
            with (capture_dir / f'scene-headers-{part}.bin').open('wb') as headers, \
                 (capture_dir / f'scene-vram-{part}.bin').open('wb') as video:
                expected = 0
                while True:
                    pc, sp = resume()
                    if pc != ready:
                        break
                    chunk = int.from_bytes(read(address('mm_smoke_video_chunk'), 2), 'big')
                    if chunk != expected:
                        raise ValueError(f'Expected VRAM chunk {expected}, got {chunk}')
                    if chunk == 0:
                        headers.write(read(address('mm_smoke_video_header'), 152))
                    # Leave room for framing in the stub's hex response.
                    for offset in range(0, 8192, 240):
                        video.write(read(address('mm_smoke_video') + offset, min(240, 8192 - offset)))
                    expected = (chunk + 1) % 8
                if expected and pc == address('mm_smoke_finish'):
                    raise ValueError('Incomplete VRAM capture')
        else:
            pc, sp = resume()
        lines = [f'STOPPED_AT=0x{pc:x}']
        stack = read(sp, 160)
        for i in range(0, len(stack), 16):
            lines.append(f'0x{sp+i:x}: ' + stack[i:i+16].hex(' ', 4))
        values = {}
        start, block = 0, b''
        for name, addr, size, _ in sorted(fields, key=lambda field: field[1]):
            if addr + size > start + len(block):
                start = addr
                end = max(a + n for _, a, n, _ in fields if a + n <= start + 160)
                block = read(start, end - start)
            values[name] = int.from_bytes(block[addr-start:addr-start+size], 'big')
        for name, _, _, hex_value in fields:
            value = values[name]
            lines.append(f'{name}={hex(value) if hex_value else value}')
        sock.sendall(ack)
        return '\n'.join(lines) + '\n'
