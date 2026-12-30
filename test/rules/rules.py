"""src/rules compiled for this computer, and the same state in the original."""
import ctypes as C, os, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
TOP = HERE.parent.parent
sys.path.insert(0, str(TOP / 'test' / 'spectrum'))
from original import Original, BUILD

ARRAYS = [('x', 0x6C8B), ('y', 0x6CA2), ('x_part', 0x6C5D), ('y_part', 0x6C46), ('vx', 0x6CB9), ('vy', 0x6CCF),
          ('vx_minus', 0x6CE5), ('vy_minus', 0x6C74), ('state', 0x6CFB)]        # ball_t, in its order
VALUES = {'ball_on': 0x76D8, 'any_colour': 0x7262, 'foul': 0x77C6, 'points': 0x7234, 'first_hit': 0x76D3,
          'next_colour': 0x76E3, 'power': 0x7571, 'aim_x': 0x6CA1, 'aim_y': 0x6CB8, 'spin_x': 0x7567, 'spin_y': 0x7566}
N = 22


def compile_rules():
    BUILD.mkdir(parents=True, exist_ok=True)
    lib, src = BUILD / 'rules.so', [HERE / 'host.c', *sorted((TOP / 'src' / 'rules').glob('*.c'))]
    if lib.exists() and lib.stat().st_mtime > max(p.stat().st_mtime for p in [*src, *(TOP / 'src' / 'rules').glob('*.h')]):
        return C.CDLL(str(lib))
    new = BUILD / f'rules.{os.getpid()}'                    # tests can run side by side
    subprocess.run(['cc', '-O2', '-Wall', '-Wextra', '-Wno-unused-parameter', '-shared', '-fPIC', '-I', TOP / 'src' / 'rules', '-o', new, *src], check=True)
    os.replace(new, lib)
    return C.CDLL(str(lib))


class Pair:
    """Both programs. put gives them the same state, and differ says where they are not the same."""
    def __init__(self, contended=False):
        self.o = Original(contended)
        self.r = compile_rules()
        for f in ('balls_pass', 'turn_ball_on', 'aim_free', 'aim_inside', 'aim_ball'):
            getattr(self.r, f).restype = C.c_size_t
        self.r.host_tape(bytes(self.o.block), len(self.o.block))
        self.r.rules_start()
        self.balls = (C.c_ubyte * (N * len(ARRAYS))).in_dll(self.r, 'balls')
        self.value = {k: C.c_ubyte.in_dll(self.r, k) for k in VALUES}
        m = self.o.m
        for a, b in ((0x6C03, 0x6C8B), (0x6C19, 0x6CA2)):
            m[b:b + N] = m[a:a + N]
        self.r.balls_new()

    def put(self, arrays, values):
        for k, (name, at) in enumerate(ARRAYS):
            if name in arrays:
                self.balls[k::9] = list(arrays[name])
                self.o.m[at:at + N] = list(arrays[name])
        for k, v in values.items():
            self.value[k].value = v & 255
            self.o.m[VALUES[k]] = v & 255

    def call(self, pc, limit=400_000_000):
        self.o.m[0x67EE], self.o.m[0x67EF] = 0x00, 0x5B         # a return to 0x5B00
        self.o.r.rig_go(pc, 0x67EE)
        return self.o.r.rig_run(0x5B00, limit)

    def begin(self, pc):
        self.o.m[0x67EE], self.o.m[0x67EF] = 0x00, 0x5B
        self.o.r.rig_go(pc, 0x67EE)

    def differ(self, values=()):
        out = []
        for k, (name, at) in enumerate(ARRAYS):
            mine, its = list(self.balls[k::9]), list(self.o.m[at:at + N])
            out += [(name, n, its[n], mine[n]) for n in range(N) if its[n] != mine[n]]
        return out + [(k, self.o.m[VALUES[k]], self.value[k].value) for k in values if self.o.m[VALUES[k]] != self.value[k].value]
