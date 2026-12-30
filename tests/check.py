#!/usr/bin/env python3
"""Replays the games of tests/games and compares each field with the Saturn
version, as recorded from an emulated 50 Hz console: random generator state
(any difference in the game's logic ends up there) and picture.

A few pictures are known to differ: the Saturn changes some text while the
screen is being drawn, and the help picture has two stray pixels."""
import gzip, os, struct, subprocess, sys, tempfile, zlib
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
KNOWN = {'menus': 121, 'twelve': 0, 'twoteams': 1, 'cipius': 2, 'outro': 5, 'sysiphe': 1}
PICTURE = 320 * 240 * 2

def run(name):
    lines = open(f'{HERE}/games/{name}.txt').read().splitlines()
    waits, fields = lines[0].split(None, 1)[1], int(lines[1].split()[1])
    ref = list(struct.iter_unpack('<2I', gzip.open(f'{HERE}/games/{name}.ref.gz').read()))
    with tempfile.TemporaryDirectory() as tmp:
        with open(tmp + '/pads', 'w') as f:
            f.write('\n'.join(lines[2:]) + '\n')
        os.mkfifo(tmp + '/out')
        p = subprocess.Popen([sys.argv[1], HERE + '/../data', tmp + '/pads', waits, str(fields),
                              '0', str(fields), tmp + '/out'], stderr=subprocess.DEVNULL)
        state = picture = count = seen = 0
        with open(tmp + '/out', 'rb') as f:
            while head := f.read(8):
                n, rnd = struct.unpack('<2I', head)
                pic = f.read(PICTURE)
                count += 1
                state += rnd != ref[n][0]
                if ref[n][1]:
                    seen += 1
                    picture += zlib.crc32(pic) != ref[n][1]
        p.wait()
    ok = p.returncode == 0 and count == fields + 1 and state == 0 and picture <= KNOWN[name]
    return ok, (f'{"ok  " if ok else "FAIL"} {name}: {count} fields, {state} logic differences, '
                f'{picture} of {seen} pictures differ ({KNOWN[name]} expected)')

with ThreadPoolExecutor() as ex:
    results = list(ex.map(run, KNOWN))
for _, text in results:
    print(text)
sys.exit(not all(ok for ok, _ in results))
