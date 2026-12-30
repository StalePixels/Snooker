#!/usr/bin/env python3
"""Compares whole games. A player in Lua plays the NEX, and the original then gets the same
choices. At each choice both have the same balls, points, player and ball that is on.
usage: test/next/games.py SEED [SHOTS [REDS]] [--debug]
With 0 for REDS only the black ball is left, near a pocket, so that the game ends."""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'rules'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import run
from rules import ARRAYS, N
from original import Original

AIM, PLACE, SELECT, OVER = 0x727F, 0x72DB, 0x79CB, 0x7504       # where the original waits for a choice
PASSED, SETTLED = 0x7B4A, 0x75A1


class Game:
    def __init__(self):
        self.o = Original(False)
        self.o.start()
        self.m = self.o.m
        self.o.run(60)
        self.o.tap('S')
        self.where = None

    def go(self, stops, frames=4000):
        """Runs to the first of some addresses. The rig stops at one, so it goes in small parts."""
        o = self.o
        old = {a: self.m[a] for a in stops}
        for a in stops:
            self.m[a], self.m[a + 1], old[a + 1] = 0x18, 0xFE, self.m[a + 1]    # JR to itself
        for _ in range(frames * 4):
            o.r.rig_run(-1, 17000)
            if o.r.rig_pc() in stops:
                break
        else:
            sys.exit(f'the original does not come to a choice: {o.r.rig_pc():04x}')
        for a, v in old.items():
            self.m[a] = v
        self.where = o.r.rig_pc()

    def choice(self):
        self.go((AIM, PLACE, SELECT, OVER))
        return {AIM: 'aim', PLACE: 'place', SELECT: 'select', OVER: 'over'}[self.where]

    def state(self):
        b = b''.join(bytes(self.m[at:at + N]) for _, at in ARRAYS)
        m = self.m
        return [b, m[0x7241], m[0x7243], m[0x7233], m[0x76D8], m[0x7262], m[0x77C6], m[0x7234], (m[0x7191] - 48) % 256 * 10 + m[0x7192] - 48, m[0x75CB]]


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    seed, shots, reds = (args + ['1', '12', '15'][len(args):])[:3]
    os.environ['SN_BOT'] = f'{seed} {shots} {reds}'
    here = Path(__file__).resolve().parent / 'steps'
    name = here.parent.parent.parent / 'build' / 'test' / f'games{seed}.steps'
    name.parent.mkdir(parents=True, exist_ok=True)
    name.write_text((here / 'games.steps').read_text().replace('player.lua', str(here / 'player.lua')))
    text = run.run(str(name), str(60 + int(shots) * 25), 'debug' if '--debug' in sys.argv else 'release')
    if 'PASS' not in text:
        print(text[-600:])
        sys.exit('the player did not get to its end')
    g, count, first = Game(), 0, True
    names = 'balls score1 score2 who ball_on any_colour foul points break goes'.split()
    for line in text.splitlines():
        w = line.split()
        if w[0] == 'D':
            its = g.choice()
            if first and w[1] == 'aim':
                first = False
                for n in range(7 + int(reds), 22):
                    g.m[0x6CFB + n] = 255
                if int(reds) == 0:
                    g.m[0x6CFC:0x6D01] = [255] * 5
                    g.m[0x6C91], g.m[0x6CA8] = 225, 87
            b = bytes.fromhex(w[2])
            b = b''.join(b[k::9] for k in range(9))         # as the original has them
            s = bytes.fromhex(w[3])
            mine = [b, s[0], s[1], *map(int, w[4:])]
            state = g.state()
            what = [n for n, a, c in zip(names, state, mine) if a != c]
            if 'balls' in what:
                d = [(ARRAYS[k // N][0], k % N, state[0][k], b[k]) for k in range(198) if state[0][k] != b[k]]
                gone = [n for n in range(N) if b[8 * N + n] == 255]
                d = [q for q in d if q[1] not in gone]          # what a ball in a pocket has does not matter
                if not d:
                    what.remove('balls')
                else:
                    print(d[:6])
            if any(n in what for n in ('foul', 'points')) and w[1] in ('select',):
                pass
            if its != w[1] or what:
                print('choice', count, 'the original:', its, state[1:], 'the NEX:', w[1], mine[1:], 'DIFFERS in', what)
                sys.exit(1)
            count += 1
        elif w[0] == 'C':
            o, m = g.o, g.m
            if w[1] == 'place':
                m[0x731A], m[0x731B] = int(w[3]), int(w[2])
                o.press('0')
                g.go((0x7303,))
                o.press('')
            elif w[1] == 'select':
                m[0x76D8] = int(w[2])
                o.press('0')
                g.go((0x7331,))
                o.press('')
            elif w[1] == 'pass':
                o.press('3')
                g.go((0x7B44,))
                o.press('')
            elif w[1] == 'ask':
                g.go((PASSED,))
                o.press('Y' if w[2] == 'yes' else 'N')
                g.go((0x7B5C,))
                o.press('')
            elif w[1] == 'shot':
                m[0x731A], m[0x731B] = int(w[3]), int(w[2])
                z = o.r.rig_state().contents
                o.press('0')
                g.go((0x75A1,))
                o.press('')
                m[0x6CA1], m[0x6CB8] = int(w[2]), int(w[3])
                m[0x7571], m[0x7567], m[0x7566] = int(w[4]) - 5, int(w[5]), int(w[6])
    print(f'seed {seed}: {count} choices, all the same')


if __name__ == '__main__':
    main()
