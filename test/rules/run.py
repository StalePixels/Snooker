#!/usr/bin/env python3
"""Compares the rules with the original. usage: test/rules/run.py [speeds | places | turns | SEED [SHOTS]]"""
import random, sys
from rules import *


def homes(p):
    return {'x': list(p.o.block[0x403:0x403 + N]), 'y': list(p.o.block[0x419:0x419 + N])}


def table(p, rnd):
    """The balls at their homes, or anywhere with room between them."""
    a = {name: [0] * N for name, _ in ARRAYS}
    a.update(homes(p))
    if rnd.random() < .6:
        done = []
        for n in range(N):
            while True:
                x, y = rnd.randrange(7, 234), rnd.randrange(2, 92)
                if all(abs(x - i) >= 7 or abs(y - j) >= 7 for i, j in done):
                    break
            done.append((x, y))
        a['x'], a['y'] = map(list, zip(*done))
        few = rnd.random()
        a['state'] = [255 if n and rnd.random() < few else 0 for n in range(N)]
    else:
        a['x'][0], a['y'][0] = rnd.randrange(40, 55), rnd.randrange(40, 60)
        if rnd.random() < .5:
            a['state'][17:22] = [255] * 5
    return a


def shots(p, seed, count):
    rnd, passes, bad = random.Random(seed), 0, 0
    for shot in range(count):
        a = table(p, rnd)
        aim = rnd.randrange(8, 234), rnd.randrange(3, 94)
        if rnd.random() < .3:                       # straight lines, where halves come up
            aim = (a['x'][0], aim[1]) if rnd.random() < .5 else (aim[0], a['y'][0])
        if aim == (a['x'][0], a['y'][0]):
            continue
        any_colour = rnd.random() < .5
        spin = rnd.random() < .3
        p.put(a, {'aim_x': aim[0], 'aim_y': aim[1], 'power': rnd.randrange(5, 186), 'ball_on': rnd.randrange(2, 8) if any_colour else 1,
                  'any_colour': any_colour, 'spin_x': rnd.randrange(-90, 91) if spin else 0, 'spin_y': rnd.randrange(-90, 91) if spin else 0})
        what = f'seed {seed} shot {shot}'
        p.r.shot_start()
        assert p.call(0x77F7)
        p.r.shot_speed()
        p.put({'state': [10] + a['state'][1:]}, {})
        d = p.differ()
        p.begin(0x75BD)
        n = 0
        while not d:
            if not p.o.r.rig_run(0x75FE, 60_000_000):       # the end of a pass
                d = [('the original stopped',)]
                break
            moves = p.r.balls_pass() & 255
            n += 1
            d = p.differ(('foul', 'points', 'first_hit', 'next_colour', 'spin_x', 'spin_y'))
            if bool(moves) != bool(p.o.m[0x75FF]):
                d.append(('moves', p.o.m[0x75FF], moves))
            if not moves:
                break
            p.o.r.rig_run(-1, 1)
            if p.o.r.rig_pc() < 0x4000:                     # an interrupt, which comes back here
                p.o.r.rig_run(0x75FE, 1_000_000)
                p.o.r.rig_run(-1, 1)
        if not d:
            p.o.r.rig_run(0x5B00, 400_000_000)
            p.r.shot_end()
            d = p.differ(('foul', 'points', 'any_colour'))
        passes += n
        if d:
            bad += 1
            print(what, 'pass', n, 'DIFFERS', d[:6])
    print(f'seed {seed}: {count} shots, {passes} passes, {bad} differ')
    return bad


def speeds(p):
    """The speed of a shot: the closest calls of the rounding, and a sample of the rest."""
    cases, rnd = [], random.Random(1)
    for dx in range(227):
        for dy in range(91):
            s = dx * dx + dy * dy
            if not s:
                continue
            for power in range(5, 186):
                for d in (dx, dy):
                    r = d * power / s ** .5
                    if abs(r - int(r) - .5) < 3e-6 and r > .4:
                        cases.append((dx, dy, power))
    print(len(cases), 'close calls')
    if len(cases) > 1500:
        cases = rnd.sample(cases, 1500)
    cases += [(rnd.randrange(227), rnd.randrange(1, 91), rnd.randrange(5, 186)) for _ in range(1500)]
    bad = 0
    for dx, dy, power in cases:
        x, y = (7, 227 + 6)[rnd.random() < .5], (3, 93)[rnd.random() < .5]
        ax, ay = x + dx if x == 7 else x - dx, y + dy if y == 3 else y - dy
        a = {name: [0] * N for name, _ in ARRAYS}
        a.update(homes(p))
        a['x'][0], a['y'][0] = x, y
        p.put(a, {'aim_x': ax, 'aim_y': ay, 'power': power, 'spin_x': 0, 'spin_y': 0})
        assert p.call(0x77F7)
        p.r.shot_speed()
        p.balls[8] = 0
        d = p.differ()
        if d:
            bad += 1
            print(dx, dy, power, d)
    print(f'speeds: {len(cases)} shots, {bad} differ')
    return bad


def flags(p):
    return p.o.r.rig_state().contents.f


def places(p):
    """Each place of the aim: is it in the D, and is it free."""
    rnd, bad, count = random.Random(2), 0, 0
    a = {name: [0] * N for name, _ in ARRAYS}
    a.update(homes(p))
    z = p.o.r.rig_state().contents
    for x in range(8, 234):
        for y in range(3, 94):
            if x > 70 and rnd.random() < .9:
                continue
            p.put(a, {'aim_x': x, 'aim_y': y})
            p.begin(0x737F)
            z.h, z.l = x, y
            p.o.r.rig_run(0x5B00, 1_000_000)
            inside = bool(z.f & 1) and x < 62
            p.begin(0x7354)
            z.h, z.l = x, y
            p.o.r.rig_run(0x5B00, 1_000_000)
            free = bool(z.f & 64)
            count += 1
            if (inside, free) != (bool(p.r.aim_inside() & 255), bool(p.r.aim_free() & 255)):
                bad += 1
                print('place', x, y, inside, free)
    print(f'places: {count}, {bad} differ')
    return bad


def turns(p):
    """What is on, and the homes of the colours that come back."""
    rnd, bad, stuck = random.Random(3), 0, 0
    for t in range(400):
        a = table(p, rnd)
        if rnd.random() < .6:
            a['state'][7:17] = [255] * 10
        for n in range(1, 7):
            if rnd.random() < .5:
                a['state'][n] = 255
        if rnd.random() < .4:                       # balls on the homes
            for n in range(7, 15):
                if rnd.random() < .5:
                    h = homes(p)
                    k = rnd.randrange(8)
                    a['x'][n], a['y'][n], a['state'][n + rnd.randrange(8)] = h['x'][k], h['y'][k], 0
        p.put(a, {'any_colour': rnd.randrange(2), 'ball_on': 1})
        p.begin(0x7471)
        over = a['state'][1:17] == [255] * 16 and not p.value['any_colour'].value
        if not p.o.r.rig_run(0x74F2 if over else 0x6DF4, 9_000_000):
            stuck += 1                              # all homes are taken: the original searches for ever
            p.r.turn_ball_on()
            continue
        r = p.r.turn_ball_on() & 255
        d = [] if over else p.differ(('ball_on', 'any_colour'))
        if over != (not r) or d:
            bad += 1
            print('turn', t, over, r, d[:5])
    print(f'turns: 400, {bad} differ, {stuck} where the original never ends')
    bad += stuck > 40
    return bad


if __name__ == '__main__':
    what = sys.argv[1] if len(sys.argv) > 1 else '1'
    p = Pair()
    if what in ('speeds', 'places', 'turns'):
        sys.exit(bool({'speeds': speeds, 'places': places, 'turns': turns}[what](p)))
    sys.exit(bool(shots(p, int(what), int(sys.argv[2]) if len(sys.argv) > 2 else 60)))
