#!/usr/bin/env python3
"""Runs the arithmetic of the rules, and some shots, as z88dk compiles it for the Z80, in z88dk's simulator,
and compares it with this computer. It needs Docker."""
import os
import subprocess
from pathlib import Path

TOP = Path(__file__).resolve().parent.parent.parent
OUT = TOP / 'build' / 'test' / 'z80'
SOURCE = ['test/rules/vectors.c', *(f'src/rules/{n}.c' for n in ('real', 'balls', 'state'))]


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['cc', '-O2', '-w', '-Isrc/rules', '-o', OUT / 'host', *SOURCE], cwd=TOP, check=True)
    want = subprocess.run([OUT / 'host'], capture_output=True, text=True, check=True).stdout.split('\n')
    build = ('zcc +test -compiler=sdcc -SO3 --opt-code-size --max-allocs-per-node{} -Isrc/rules -o build/test/z80/{} {} >/dev/null'
             ' && z88dk-ticks -counter 400000000 build/test/z80/{} > build/test/z80/{}.txt')
    both = ' & '.join(build.format(n, name, ' '.join(SOURCE), name, name) for n, name in ((3000, 'debug'), (200000, 'release'))) + ' & wait'
    subprocess.run(['docker', 'run', '--rm', '--user', f'{os.getuid()}:{os.getgid()}', '-e', 'HOME=/tmp', '-v', f'{TOP}:{TOP}', '-w', TOP,
                    'z88dk/z88dk:latest', 'sh', '-c', both], check=True)
    bad = 0
    for name in ('debug', 'release'):
        got = (OUT / f'{name}.txt').read_text().split('\n')
        wrong = [(a, b) for a, b in zip(want, got) if a and a != b]
        for a, b in wrong[:3]:
            print(name, '\n  here', a, '\n  Z80 ', b)
        print(name, len(want) - 1, 'lines,', len(wrong), 'differ')
        bad += len(wrong)
    return bool(bad)


if __name__ == '__main__':
    raise SystemExit(main())
