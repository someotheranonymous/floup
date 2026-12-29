"""Compare src/port/sgl_math.c with the original SH-2 code.

usage: sgl_math_check.py libsgl_math.so sl.elf
The original code is interpreted from a linked Saturn executable (not in this repository).
"""
import ctypes, random, struct, sys

M = 0xffffffff
s32 = lambda v: ((v & M) ^ 0x80000000) - 0x80000000
s8 = lambda v: ((v & 255) ^ 128) - 128
s16 = lambda v: ((v & 0xffff) ^ 0x8000) - 0x8000
elf = open(sys.argv[2], 'rb').read()
OFF = 0x1b5c0 - 0x0601f300
GBR = 0x060ffc00
FN = dict(sin=0x06025840, cos=0x06025864, sqrt=0x0602998c, mul=0x060299a0,
          div=0x060299b0, rnd=0x0602bfa0)
ram = {}
divu = {}

def rd(a, n):
    a &= M
    if a in ram: return ram[a]
    if a >= 0xffffff00: return divu[a & 0xff]
    return int.from_bytes(elf[a + OFF:a + OFF + n], 'big')

def wr(a, v):
    a &= M; v &= M
    if a < 0xffffff00: ram[a] = v; return
    divu[a & 0xff] = v
    if a & 0xff == 0x14:
        d = s32(divu[0]); n = (s32(divu[0x10]) << 32) | v
        sat = 0x80000000 if (n < 0) != (d < 0) else 0x7fffffff
        if d == 0: q = sat
        else:
            q = abs(n) // abs(d) * (-1 if (n < 0) != (d < 0) else 1)
            if q == 1 << 31 and d < 0 and n % d == 0: q = 0x80000000
            elif abs(q) > 0x7fffffff: q = sat
        divu[0x1c] = q & M

def run(name, r4=0, r5=0):
    r = [0] * 16; r[4] = r4 & M; r[5] = r5 & M; r[15] = 0x060ff000
    pc = FN[name]; T = pr = mach = macl = 0; END = 0xdead0000; pr = END
    target = None
    while pc != END:
        op = rd(pc, 2); n = op >> 8 & 15; m = op >> 4 & 15; d = op & 15
        here, pc, delayed = pc, pc + 2, target
        target = None
        h = op >> 12; lo = op & 0xff
        if op == 9: pass
        elif op == 0x000b: target = pr
        elif h == 0xe: r[n] = s8(lo) & M
        elif h == 7: r[n] = (r[n] + s8(lo)) & M
        elif h == 9: r[n] = s16(rd(here + 4 + lo * 2, 2)) & M
        elif h == 0xd: r[n] = rd((here & ~3) + 4 + lo * 4, 4)
        elif h == 0xb:
            pr = here + 4; target = here + 4 + 2 * (((op & 0xfff) ^ 0x800) - 0x800)
        elif op >> 8 == 0x89:
            if T: pc = here + 4 + 2 * s8(lo)
        elif op >> 8 == 0x8f:
            if not T: target = here + 4 + 2 * s8(lo)
        elif op >> 8 == 0x84: r[0] = s8(rd(r[m] + d, 1)) & M
        elif op >> 8 == 0xc6: r[0] = rd(GBR + lo * 4, 4)
        elif op >> 8 == 0xc2: wr(GBR + lo * 4, r[0])
        elif op >> 8 == 0xc7: r[0] = (here & ~3) + 4 + lo * 4
        elif op >> 8 == 0xc9: r[0] &= lo
        elif h == 1: wr(r[n] + d * 4, r[m])
        elif h == 5: r[n] = rd(r[m] + d * 4, 4)
        elif h == 0:
            if d == 0xd: r[n] = s16(rd(r[0] + r[m], 2)) & M
            elif d == 7: macl = r[n] * r[m] & M
            elif lo == 0x0a: r[n] = mach
            elif lo == 0x1a: r[n] = macl
            else: raise Exception(hex(op))
        elif h == 2:
            if d == 9: r[n] &= r[m]
            elif d == 0xa: r[n] ^= r[m]
            elif d == 0xd: r[n] = (r[m] << 16 | r[n] >> 16) & M
            else: raise Exception(hex(op))
        elif h == 3:
            if d == 0xc: r[n] = (r[n] + r[m]) & M
            elif d == 8: r[n] = (r[n] - r[m]) & M
            elif d == 6: T = int(r[n] > r[m])
            elif d == 0xd:
                p = s32(r[n]) * s32(r[m]); mach = p >> 32 & M; macl = p & M
            elif d == 0xe:
                v = r[n] + r[m] + T; r[n] = v & M; T = v >> 32
            else: raise Exception(hex(op))
        elif h == 4:
            if lo == 0x00: T = r[n] >> 31; r[n] = r[n] << 1 & M
            elif lo == 0x01: T = r[n] & 1; r[n] >>= 1
            elif lo == 0x24: t = r[n] >> 31; r[n] = (r[n] << 1 | T) & M; T = t
            elif lo == 0x10: r[n] = (r[n] - 1) & M; T = int(r[n] == 0)
            elif lo == 0x09: r[n] >>= 2
            elif lo == 0x18: r[n] = r[n] << 8 & M
            elif lo == 0x28: r[n] = r[n] << 16 & M
            elif lo == 0x29: r[n] >>= 16
            elif lo == 0x22: r[n] = (r[n] - 4) & M; wr(r[n], pr)
            elif lo == 0x26: pr = rd(r[n], 4); r[n] = (r[n] + 4) & M
            elif lo == 0x1a: macl = r[n]
            else: raise Exception(hex(op))
        elif h == 6:
            v = r[m]
            if d == 3: r[n] = v
            elif d == 4: r[m] = (v + 1) & M; r[n] = s8(rd(v, 1)) & M
            elif d == 0: r[n] = s8(rd(v, 1)) & M
            elif d == 6: r[m] = (v + 4) & M; r[n] = rd(v, 4)
            elif d == 8: r[n] = v & 0xffff0000 | (v & 255) << 8 | v >> 8 & 255
            elif d == 9: r[n] = (v << 16 | v >> 16) & M
            elif d == 0xd: r[n] = v & 0xffff
            elif d == 0xf: r[n] = s16(v) & M
            else: raise Exception(hex(op))
        else: raise Exception(hex(op))
        if delayed is not None: pc = delayed
    return s32(r[0])

lib = ctypes.CDLL(sys.argv[1])
i32 = ctypes.c_int32
for f in ('slMulFX', 'slDivFX', 'slSquartFX', 'slRandom', 'slSin', 'slCos'):
    getattr(lib, f).restype = i32
fails = 0
def check(name, got, want, *args):
    global fails
    if got != want:
        fails += 1
        if fails < 20: print('FAIL', name, args, 'port', got, 'saturn', want)

for a in range(65536):
    check('sin', lib.slSin(ctypes.c_int16(a)), run('sin', s16(a)), a)
    check('cos', lib.slCos(ctypes.c_int16(a)), run('cos', s16(a)), a)
edge = [0, 1, -1, 2, -2, 255, 65535, 65536, 65537, -65535, -65536, -65537,
        0x7fffffff, -0x7fffffff, -0x80000000, 0x40000000, -0x40000000, 0x8000, -0x8000]
rng = random.Random(1)
val = lambda: s32(rng.getrandbits(32)) >> rng.randrange(32)
pairs = [(a, b) for a in edge for b in edge] + [(val(), val()) for _ in range(40000)]
for a, b in pairs:
    check('mul', lib.slMulFX(i32(a), i32(b)), run('mul', a, b), a, b)
    check('div', lib.slDivFX(i32(a), i32(b)), run('div', a, b), a, b)
for a in edge + [val() for _ in range(20000)]:
    check('sqrt', lib.slSquartFX(i32(a)), run('sqrt', a), a)
for seed in (0, 1, 0xdeadbeef):
    lib.sgl_random_seed(ctypes.c_uint32(seed)); ram.clear(); ram[GBR + 828] = seed
    for i in range(20000):
        check('random', lib.slRandom(), run('rnd'), seed, i)
print('FAILED %d' % fails if fails else 'all identical')
sys.exit(bool(fails))
