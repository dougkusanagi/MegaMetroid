"""Run the smoke ROM through BlastEm's GDB API, without desktop input.

Build with scripts/build.ps1 -SmokeTest first. Only the process started here is stopped.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import threading
import time


def secondary_monitor():
    """Read Windows monitor work areas; never change the user's display settings."""
    import ctypes as ct
    from ctypes import wintypes as wt

    class MonitorInfo(ct.Structure):
        _fields_ = [('size', wt.DWORD), ('monitor', wt.RECT), ('work', wt.RECT),
                    ('flags', wt.DWORD), ('device', wt.WCHAR * 32)]

    user32 = ct.windll.user32
    if hasattr(user32, 'SetProcessDpiAwarenessContext'):
        user32.SetProcessDpiAwarenessContext(ct.c_void_p(-4))
    user32.GetMonitorInfoW.argtypes = [wt.HANDLE, ct.POINTER(MonitorInfo)]
    monitors = []
    callback_type = ct.WINFUNCTYPE(wt.BOOL, wt.HANDLE, wt.HDC, ct.POINTER(wt.RECT), wt.LPARAM)

    @callback_type
    def collect(handle, dc, rect, data):
        info = MonitorInfo()
        info.size = ct.sizeof(info)
        if user32.GetMonitorInfoW(handle, ct.byref(info)) and not info.flags & 1:
            r = info.work
            monitors.append((info.device, (r.left, r.top, r.right, r.bottom)))
        return True

    user32.EnumDisplayMonitors(None, None, collect, 0)
    return monitors[0] if monitors else None


def show_test_window(process, monitor):
    """Place only our SDL window, then show it without activating or raising it."""
    import ctypes as ct
    from ctypes import wintypes as wt
    user32 = ct.windll.user32
    callback_type = ct.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    user32.GetWindow.restype = wt.HWND
    user32.GetWindow.argtypes = [wt.HWND, wt.UINT]
    user32.GetWindowThreadProcessId.argtypes = [wt.HWND, ct.POINTER(wt.DWORD)]
    user32.GetWindowRect.argtypes = [wt.HWND, ct.POINTER(wt.RECT)]
    user32.GetClassNameW.argtypes = [wt.HWND, wt.LPWSTR, ct.c_int]
    user32.SetWindowPos.argtypes = [wt.HWND, wt.HWND, ct.c_int, ct.c_int, ct.c_int, ct.c_int, wt.UINT]
    user32.ShowWindow.argtypes = [wt.HWND, ct.c_int]
    # SDL creates its window after GDB resumes the CPU, so discovery runs beside GDB.
    deadline = time.monotonic() + 20
    found = []

    @callback_type
    def collect(hwnd, data):
        pid = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ct.byref(pid))
        if pid.value != process.pid or user32.GetWindow(hwnd, 4): return True
        name = ct.create_unicode_buffer(128)
        user32.GetClassNameW(hwnd, name, len(name))
        if name.value.startswith('SDL'):
            found.append(hwnd)
            return False
        return True

    while process.poll() is None and time.monotonic() < deadline:
        user32.EnumWindows(collect, 0)
        if found:
            hwnd = found[0]
            rect = wt.RECT()
            user32.GetWindowRect(hwnd, ct.byref(rect))
            left, top, right, bottom = monitor[1]
            width, height = rect.right - rect.left, rect.bottom - rect.top
            scale = min(1, (right-left)/max(1,width), (bottom-top)/max(1,height))
            width, height = int(width*scale), int(height*scale)
            # SWP_NOZORDER | SWP_NOACTIVATE, followed by SW_SHOWNOACTIVATE.
            if user32.SetWindowPos(hwnd, None, left+(right-left-width)//2,
                    top+(bottom-top-height)//2, width, height, 0x14):
                user32.ShowWindow(hwnd, 4)
                print(f'BlastEm visible on {monitor[0]} (secondary), without activation.', flush=True)
            else:
                print('Could not position the test window; keeping it hidden.', flush=True)
            return
        time.sleep(0.1)
    print('No test window found; GDB validation continues without a visible window.', flush=True)


# Groups of checks (MM_SMOKE_* in tests/rom_smoke.c) and the metrics each one measures.
PARTS = {1: (), 2: tuple(f'PROFILE_{i}_' for i in range(5)), 4: ('VRAM_', 'HEAP_'), 8: (), 16: ('NORMAL_', 'SPIN_'),
         32: tuple(f'PROFILE_{i}_' for i in range(5, 11)), 64: (), 128: (),
         256: tuple(f'PROFILE_{i}_' for i in range(11, 13)),
         512: tuple(f'PROFILE_{i}_' for i in range(13, 16)), 1024: tuple(f'PROFILE_{i}_' for i in range(16, 24)),
         2048: ('RANDOM_0_',), 4096: ('RANDOM_1_',),
         8192: ('RANDOM_2_',), 16384: tuple(f'PROFILE_{i}_' for i in range(24, 32)), 32768: ('BRINSTAR_', 'WATCHERS_', 'DOORS_', 'SHIP_'),
         65536: ('TORIZO_',), 131072: ('MENUS_', 'OPENING_'), 262144: ('SPRITES_',), 524288: ('RANDOM_3_',)}
SCENE_PARTS = [64, 32768, 65536, 131072]  # The ones that read the video memory back, in the order of their scenes.
LONGEST = [65536, 4096, 8192, 64, 262144, 1024, 4, 2048, 524288, 32768]
PORT = 1234


def affected(paths):
    groups = set()
    for path in paths:
        if path in {f'src/{name}.c' for name in ('title', 'title_art', 'opening', 'opening_art',
                                                  'filescreen', 'menu', 'menu_art', 'soundtest')}:
            groups.add(131072)
        elif path in ('src/core/torizo.c', 'src/core/torizo_data.c'):
            groups.update((65536, 8192, 262144))
        elif path in ('src/savefile.c', 'src/core/save.c'):
            groups.update((128, 131072, 32768))
        elif path in ('src/pause.c', 'src/pause_art.c', 'src/world_map.c', 'src/core/worldmap.c'):
            groups.update((128, 131072, 64, 32768))
        elif path == 'src/water.c':
            groups.update((64, 4096, 256, 262144))
        else:
            return set(PARTS)
    return groups or set(PARTS)


def changed_paths(root):
    paths = set()
    for command in (['diff', '--no-renames', '--name-only', '-z', 'HEAD', '--'],
                    ['ls-files', '--others', '--exclude-standard', '-z']):
        data = subprocess.check_output(['git', *command], cwd=root)
        paths.update(os.fsdecode(p) for p in data.split(b'\0') if p)
    return paths


def worker_count(limit):
    cores = os.cpu_count() or 2
    cap = min(limit, 6, max(1, cores // 2))
    if cap == 1 or os.name != 'nt':
        return min(cap, 2)
    import ctypes as ct
    kernel = ct.windll.kernel32
    # MEMORYSTATUSEX starts with two DWORDs followed by seven DWORDLONGs.
    memory = (ct.c_ulonglong * 8)()
    memory[0] = ct.sizeof(memory)
    if not kernel.GlobalMemoryStatusEx(ct.byref(memory)):
        return 1
    cap = min(cap, max(1, memory[2] // (700 * 1024 * 1024)))
    if cap <= 2:
        return cap
    def sample():
        idle, system, user = (ct.c_ulonglong() for _ in range(3))
        if not kernel.GetSystemTimes(ct.byref(idle), ct.byref(system), ct.byref(user)):
            return 0, 0
        return idle.value, system.value + user.value
    idle, total = sample()
    time.sleep(.2)
    end_idle, end_total = sample()
    free = cores * (end_idle - idle) // max(1, end_total - total)
    return min(cap, max(2, free))


def emulator_for(installed, port, root):
    """BlastEm's GDB port is fixed. Sessions after the first use a private copy, in tests/out, whose only
    difference is the port number; the installed emulator is never changed."""
    if port == PORT:
        return installed
    target = root / f'tests/out/blastem-{port}'
    exe = target / installed.name
    if not exe.is_file() or exe.stat().st_mtime < installed.stat().st_mtime:
        # "0" is the audio dump SDL's disk driver leaves beside the emulator.
        shutil.copytree(installed.parent, target, dirs_exist_ok=True, ignore=shutil.ignore_patterns('0', '*.bak*'))
        data = installed.read_bytes()
        old, new = b'\0' + str(PORT).encode() + b'\0localhost\0', b'\0' + str(port).encode() + b'\0localhost\0'
        if data.count(old) != 1:
            raise SystemExit('Unknown BlastEm build: GDB port not found; run with --sequential.')
        exe.write_bytes(data.replace(old, new))
    return exe


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--blastem', default='D:/emuladores/blastem/blastem-win64-1.0.0/blastem.exe')
    parser.add_argument('--timeout', type=float, default=120)
    parser.add_argument('--gdb', help='Use this GDB executable instead of the built-in BlastEm protocol client')
    parser.add_argument('--rom', default='tests/out/smoke.bin', help='ROM path relative to the project root')
    parser.add_argument('--symbols', default=None, help='SGDK symbol table relative to the project root (SmokeTest copy by default)')
    parser.add_argument('--capture-scenes', action='store_true', help='Read back VDP video memory through GDB')
    parser.add_argument('--menus', action='store_true', help='Test only the title and menus, optionally capturing all their screens')
    visibility = parser.add_mutually_exclusive_group()
    visibility.add_argument('--hidden', dest='hidden', action='store_true', default=True, help='Headless execution (default; VDP rendering remains enabled for readback)')
    visibility.add_argument('--visible', dest='hidden', action='store_false', help='Show the test only on a secondary monitor, without activation')
    parser.add_argument('--part', type=int, nargs='+', choices=list(PARTS), help='Run only these groups of checks')
    parser.add_argument('--jobs', type=int, default=6, help='Upper limit for automatic concurrency')
    parser.add_argument('--mode', choices=('quick', 'affected', 'full'), help='Development subset or all checks with VDP capture')
    parser.add_argument('--sequential', action='store_true', help='One emulator runs every group of checks in order')
    parser.add_argument('--realtime', action='store_true', help='Run at 60 fps with audio instead of unthrottled')
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    if args.mode and (args.part or args.menus):
        parser.error('--mode cannot be combined with --part or --menus')
    root = Path(__file__).resolve().parents[1]
    if args.symbols is None:
        smoke_symbols = root / 'tests/out/symbol.txt'
        args.symbols = str(smoke_symbols) if smoke_symbols.is_file() else 'out/symbol.txt'
    symbols = {}
    for line in (root / args.symbols).read_text().splitlines():
        parts = line.split()
        if len(parts) >= 3:
            symbols[parts[2]] = parts[0]
    # Older smoke ROMs, the room variants, a visible window and realtime runs keep a single session.
    parallel = 'mm_smoke_part' in symbols and args.hidden and not args.realtime and not args.sequential
    if args.mode == 'full':
        args.capture_scenes = True
    elif args.mode:
        if not parallel:
            parser.error('Development modes require a grouped headless ROM')
        selected = {1, 8, 16}
        if args.mode == 'affected':
            try:
                selected = affected(changed_paths(root))
            except (OSError, subprocess.CalledProcessError):
                selected = set(PARTS)
            if selected == set(PARTS):
                args.capture_scenes = True
        if args.capture_scenes:
            selected.update(SCENE_PARTS)
        args.part = [p for p in dict.fromkeys([*LONGEST, *PARTS]) if p in selected]
        print('Selected groups:', *args.part, flush=True)
    if args.menus:
        if not parallel or args.part:
            parser.error('--menus requires a grouped headless ROM without --part, --sequential or --realtime')
        args.part = [131072]
    if args.capture_scenes and parallel and args.part and not args.menus and not set(SCENE_PARTS) <= set(args.part):
        parser.error('Use --menus or include all capture groups: ' + ' '.join(map(str, SCENE_PARTS)))
    parts = args.part if parallel and args.part else LONGEST + [p for p in PARTS if p not in LONGEST] if parallel else [0]
    installed = Path(args.blastem).resolve()
    jobs = [(part, PORT + i, emulator_for(installed, PORT + i, root)) for i, part in enumerate(parts)]
    # On Windows -D serves GDB on localhost. Never attach to an unrelated emulator.
    for _, port, _ in jobs:
        with socket.socket() as probe:
            # Binding answers at once; connecting to a closed port takes two seconds on Windows.
            if hasattr(socket, 'SO_EXCLUSIVEADDRUSE'):
                probe.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
            try:
                probe.bind(('127.0.0.1', port))
            except OSError:
                raise SystemExit(f'Port {port} already in use; close that debug session before running this test.')
    started = time.monotonic()
    # Leave half of the machine, and the first turn, to whoever is using it.
    workers = worker_count(min(len(jobs), args.jobs))
    print(f'BlastEm workers: {workers}', flush=True)
    with ThreadPoolExecutor(workers) as pool:
        results = sorted(pool.map(lambda job: run_part(args, root, symbols, *job), jobs), key=lambda result: result[0])
    (root / 'tests/out/smoke-gdb.log').write_text(''.join(output for _, output, _ in results))
    errors = [error for _, _, error in results if error]
    if errors:
        raise SystemExit('Smoke test failed; see tests/out/smoke-gdb.log\n' + '\n'.join(errors))
    print(f'SMOKE PASS (BlastEm GDB API, {time.monotonic()-started:.1f}s, {len(jobs)} session(s), ' +
          ('realtime audio' if args.realtime else 'unthrottled, no audio') +
          (', headless)' if args.hidden else ', secondary monitor)'))
    for part, output, _ in results:
        prefixes = PARTS.get(part, sum(PARTS.values(), ()))
        for line in output.splitlines():
            if line.startswith(prefixes) or line.startswith('GROUP_'): print(line)
    if args.capture_scenes:
        if args.menus:
            subprocess.run([sys.executable, str(root/'scripts/check_room_video.py'), '--menus'], cwd=root, check=True)
            return
        for name in ('vram', 'headers'):
            pieces = [root / f'tests/out/scene-{name}-{part}.bin' for part in ([0] if parts == [0] else SCENE_PARTS)]
            if not all(piece.is_file() for piece in pieces): raise SystemExit('The scenes need the groups ' + ' and '.join(map(str, SCENE_PARTS)))
            (root / f'tests/out/scene-{name}.bin').write_bytes(b''.join(p.read_bytes() for p in pieces))
            for piece in pieces: piece.unlink()
        subprocess.run([sys.executable, str(root/'scripts/check_room_video.py')], cwd=root, check=True)


def run_part(args, root, symbols, part, port, blastem):
    """Runs one group of checks in its own emulator. Returns (part, GDB output, error or None)."""
    finish = int(symbols['mm_smoke_finish'], 16) & 0xFFFFFF
    result = int(symbols['mm_smoke_result'], 16) & 0xFFFFFF
    began = time.monotonic()
    log_path = root / f'tests/out/blastem{"" if port == PORT else "-" + str(port)}.log'
    flags = subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS if hasattr(subprocess, 'CREATE_NO_WINDOW') else 0
    monitor = secondary_monitor() if not args.hidden and hasattr(subprocess, 'STARTUPINFO') else None
    if not args.hidden and not monitor:
        raise SystemExit('Visible test requires a secondary monitor; no emulator started.')
    startup = None
    if hasattr(subprocess, 'STARTUPINFO'):
        startup = subprocess.STARTUPINFO()
        startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = subprocess.SW_HIDE
    env = os.environ.copy()
    if not args.realtime:
        # BlastEm syncs emulation to audio output; SDL's disk driver with no delay removes the 60 fps
        # cap for this process only. Emulated timing (VInts, CPU/DMA budgets) is unchanged.
        # This SDL2 build on Windows reuses the getenv buffer for file and delay.
        # "nul" both names the null device and parses as zero milliseconds.
        env.update(SDL_AUDIODRIVER='disk', SDL_DISKAUDIOFILE=os.devnull,
                   SDL_DISKAUDIODELAY=os.devnull if os.name == 'nt' else '0')
    emulator_log = log_path.open('w')
    # Only shrink the host surface. The emulated VDP still runs at full resolution.
    size = ['320', '240'] if args.hidden and not args.realtime else []
    renderer = ['-g'] if size else []
    process = subprocess.Popen([str(blastem), *renderer, '-D', str(root / args.rom), *size],
        cwd=blastem.parent, stdout=emulator_log, stderr=subprocess.STDOUT,
        creationflags=flags, startupinfo=startup, env=env)
    if monitor:
        threading.Thread(target=show_test_window, args=(process, monitor), daemon=True).start()
    try:
        fields = [('MM_SMOKE_RESULT', result, 2, False)]
        if 'mm_smoke_failure' in symbols:
            failure = int(symbols['mm_smoke_failure'], 16) & 0xFFFFFF
            fields.append(('MM_SMOKE_FAILURE', failure, 4, True))
        if 'mm_smoke_hud_failure' in symbols:
            hud = int(symbols['mm_smoke_hud_failure'], 16) & 0xFFFFFF
            fields.append(('MM_SMOKE_HUD_FAILURE', hud, 2, True))
        if 'mm_smoke_enemy_failure' in symbols:
            enemy = int(symbols['mm_smoke_enemy_failure'], 16) & 0xFFFFFF
            fields.append(('MM_SMOKE_ENEMY_FAILURE', enemy, 2, True))
        if 'mm_smoke_world_failure' in symbols:
            address = int(symbols['mm_smoke_world_failure'], 16) & 0xFFFFFF
            fields.append(('MM_SMOKE_WORLD_FAILURE', address, 2, True))
        if 'mm_smoke_perf' in symbols:
            perf = int(symbols['mm_smoke_perf'], 16) & 0xFFFFFF
            for index, label in enumerate(('NORMAL_CPU', 'NORMAL_DMA', 'NORMAL_MISSED', 'SPIN_CPU', 'SPIN_DMA', 'SPIN_MISSED',
                                           'NORMAL_Y0', 'NORMAL_YMIN', 'SPIN_Y0', 'SPIN_YMIN')):
                fields.append((label, perf+index*2, 2, False))
        if 'mm_smoke_profile' in symbols:
            profile = int(symbols['mm_smoke_profile'], 16) & 0xFFFFFF
            for scenario in range(32):
                if part and f'PROFILE_{scenario}_' not in PARTS[part]:
                    continue
                for index, label in enumerate(('LEFT_MIN', 'TIGHT', 'MISSED', 'DMA')):
                    fields.append((f'PROFILE_{scenario}_{label}', profile+(scenario*4+index)*2, 2, False))
        if 'mm_smoke_climb' in symbols:
            fields.append(('CLIMB_FAILURE', int(symbols["mm_smoke_climb"], 16) & 0xFFFFFF, 2, True))
        if 'mm_smoke_routes' in symbols:
            fields.append(('ROUTES_FAILURE', int(symbols["mm_smoke_routes"], 16) & 0xFFFFFF, 4, True))
        if 'mm_smoke_brinstar' in symbols:
            fields.append(('BRINSTAR_FAILURE', int(symbols["mm_smoke_brinstar"], 16) & 0xFFFFFF, 4, True))
        if 'mm_smoke_ship' in symbols:
            fields.append(('DOORS_FAILURE', int(symbols['mm_smoke_doors'], 16) & 0xFFFFFF, 2, False))
            for index, label in enumerate(('FRAMES', 'START_FRAMES', 'MISSED', 'WORST', 'SAVES')):
                fields.append((f'SHIP_{label}', (int(symbols['mm_smoke_ship'], 16) & 0xFFFFFF)+index*2, 2, False))
        if 'mm_smoke_watchers' in symbols:
            watchers = int(symbols['mm_smoke_watchers'], 16) & 0xFFFFFF
            for index, label in enumerate(('FAILURE', 'FRAMES', 'LEFT_MIN', 'MISSED', 'DMA', 'WORST', 'DRAWINGS')):
                fields.append((f'WATCHERS_{label}', watchers+index*2, 2, False))
        if 'mm_smoke_menus' in symbols:
            fields.append(('MENUS_FAILURE', int(symbols["mm_smoke_menus"], 16) & 0xFFFFFF, 2, False))
        if 'mm_smoke_opening' in symbols:
            fields.append(('OPENING_FRAMES', int(symbols["mm_smoke_opening"], 16) & 0xFFFFFF, 2, False))
            fields.append(('OPENING_MISSED', (int(symbols["mm_smoke_opening"], 16) & 0xFFFFFF) + 2, 2, False))
        if 'mm_smoke_torizo' in symbols:
            torizo = int(symbols['mm_smoke_torizo'], 16) & 0xFFFFFF
            for index, label in enumerate(('FAILURE', 'FRAMES', 'LEFT_MIN', 'TIGHT', 'MISSED', 'SPRITES', 'SPRITES_LINE', 'SEEN', 'DMA', 'CROWDED')):
                fields.append((f'TORIZO_{label}', torizo+index*2, 2, False))
        if 'mm_smoke_random' in symbols:
            played = int(symbols['mm_smoke_random'], 16) & 0xFFFFFF
            for group in range(4):
                if part and f'RANDOM_{group}_' not in PARTS[part]:
                    continue
                for index, label in enumerate(('FRAMES', 'TIGHT', 'MISSED', 'WORST')):
                    fields.append((f'RANDOM_{group}_{label}', played+(group*4+index)*2, 2, False))
        if 'mm_smoke_memory' in symbols:
            memory = int(symbols['mm_smoke_memory'], 16) & 0xFFFFFF
            for index, label in enumerate(('VRAM_TILES_AVAILABLE', 'VRAM_TILES_ROOM_0', 'VRAM_TILES_ROOM_1', 'HEAP_FREE_START',
                                           'HEAP_FREE_TRIP_1', 'HEAP_FREE_TRIP_2', 'HEAP_FREE_TRIP_3', 'HEAP_LARGEST_BLOCK')):
                fields.append((label, memory+index*2, 2, False))
        if 'mm_smoke_sprites' in symbols:
            sprites = int(symbols['mm_smoke_sprites'], 16) & 0xFFFFFF
            for index, label in enumerate(('SPRITES_FRAME_MAX', 'SPRITES_LINE_MAX', 'SPRITES_VRAM_FREE_MIN')):
                fields.append((label, sprites+index*2, 2, False))
        capture = args.capture_scenes and (not part or part in SCENE_PARTS)
        if args.gdb:
            # Wait for the listener without consuming its single accepted GDB connection.
            time.sleep(1)
            select = []
            if part:
                begin = int(symbols['mm_smoke_begin'], 16) & 0xFFFFFF
                select = ['-ex', f'tbreak *0x{begin:x}', '-ex', 'continue', '-ex',
                          f"set *(unsigned long*)0x{int(symbols['mm_smoke_part'], 16) & 0xFFFFFF:x} = {part}"]
            # An exception stops here, with its frame on the stack, instead of waiting for the time limit.
            crash = ['-ex', f"break *0x{int(symbols['__ErrorHandler'], 16) & 0xFFFFFF:x}"] if '__ErrorHandler' in symbols else []
            commands = [args.gdb, '-nx', '-batch', '-ex', 'set confirm off',
                '-ex', 'set remote supported-packets-packet off',
                # BlastEm has no trace points, and its answer to this query at times fails the connection.
                '-ex', 'set remote trace-status-packet off', '-ex', 'set remotetimeout 10', '-ex', f'target remote 127.0.0.1:{port}', '-ex', f'break *0x{finish:x}',
                *crash, *select, '-ex', 'continue', '-ex', 'printf "STOPPED_AT=0x%x\\n", $pc', '-ex', 'x/40xw $sp',
                ]
            for name, address, size, hex_value in fields:
                fmt = '0x%x' if hex_value else '%d'
                kind = 'short' if size == 2 else 'long'
                commands += ['-ex', f'printf "{name}={fmt}\\n", *(unsigned {kind}*)0x{address:x}']
            if capture:
                # Install capture commands before continuing to the final breakpoint.
                video = int(symbols['mm_smoke_video'], 16) & 0xFFFFFF
                header = int(symbols['mm_smoke_video_header'], 16) & 0xFFFFFF
                chunk = int(symbols['mm_smoke_video_chunk'], 16) & 0xFFFFFF
                ready = int(symbols['mm_smoke_video_ready'], 16) & 0xFFFFFF
                for name in ('vram', 'headers'):
                    (root / f'tests/out/scene-{name}-{part}.bin').unlink(missing_ok=True)
                script = root / f'tests/out/scene-capture-{part}.gdb'
                script.write_text(f'''break *0x{ready:x}
commands
silent
if *(unsigned short*)0x{chunk:x} == 0
append binary memory scene-headers-{part}.bin 0x{header:x} 0x{header+152:x}
end
append binary memory scene-vram-{part}.bin 0x{video:x} 0x{video+8192:x}
continue
end
''')
                index = len(commands) - 1 - commands[::-1].index('continue') - 1
                commands[index:index] = ['-ex', f'source scene-capture-{part}.gdb']
            commands += ['-ex', 'disconnect']
            try:
                completed = subprocess.run(commands, capture_output=True, text=True, timeout=args.timeout,
                                           creationflags=flags, cwd=root/'tests/out')
            except subprocess.TimeoutExpired as expired:
                (root / f'tests/out/timeout-{part}.log').write_text(f'{expired.stdout}\n{expired.stderr}')
                return part, '', f'Group {part}: no result in {args.timeout:.0f}s'
            output = completed.stdout + completed.stderr
            failed = completed.returncode
        else:
            from blastem_gdb import run
            try:
                output = run(port, process, symbols, part, fields, args.timeout,
                             root / 'tests/out' if capture else None)
            except (OSError, ValueError) as error:
                return part, '', f'Group {part}: {error}; BlastEm exit={process.poll()}'
            failed = f'STOPPED_AT=0x{finish:x}' not in output.splitlines()
        emulator_log.flush()
        log = log_path.read_text(errors='replace')
        if failed or 'MM_SMOKE_RESULT=1' not in output.splitlines():
            return part, output, f'Group {part}:\n{output}\nBlastEm exit={process.poll()}: {log[-2000:]}'
        # The XGM2 driver only reads ROM through the Z80 bank. Writes there mean its memory was
        # corrupted (e.g. a PCM channel XGM2 does not have), which later froze BlastEm.
        if 'Unhandled write by Z80' in log:
            return part, output, f'Group {part}: the Z80 sound driver wrote through its ROM bank; see {log_path}'
        return part, output + f'GROUP_{part}_SECONDS={time.monotonic()-began:.0f}\n', None
    finally:
        if process.poll() is None:
            process.terminate()
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:  # A busy computer.
            process.kill()
            process.wait(timeout=60)
        emulator_log.close()


if __name__ == '__main__':
    main()
