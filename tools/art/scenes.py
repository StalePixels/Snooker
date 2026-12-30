#!/usr/bin/env python3
"""Paints the scenes and writes data/scenes.bin, src/scenes.h and the palette of the sprites. All of it is drawn from
nothing. The tape has no picture of these.

data/scenes.bin starts with offsets of 4 bytes, one for each part, in the order of PARTS.
A scene is 320 columns of 256 bytes, packed: n below 128 is n + 1 bytes as they are, n
from 128 is the next byte n - 125 times. No run goes on into the next column.
With --png it writes the pictures to build/art too."""
import math
import os
import struct
import sys

import font
import loading
import samples
import sprites
from paint import *

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# The first 64 indexes are the inks: 8 rows of a letter for each.
INKS = [
    [(7, 7, 7)] * 3 + [(6, 6, 6)] * 2 + [(5, 5, 6)] * 3,        # 0 white
    [(7, 7, 4)] * 2 + [(7, 6, 1)] * 3 + [(7, 5, 0)] * 3,        # 1 gold
    [(4, 4, 4)] * 4 + [(3, 3, 4)] * 4,                          # 2 grey
    [(0, 5, 1), (2, 6, 0), (4, 7, 0), (6, 7, 0), (7, 6, 0), (7, 4, 0), (7, 2, 0), (7, 0, 0)],   # 3 the power
    [(0, 0, 0), (0, 0, 1), (1, 1, 2), (2, 2, 3), (4, 0, 0), (3, 0, 0), (7, 6, 1), (4, 3, 0)],   # 4 the boards
]
INKS += [[(0, 0, 0)] * 8] * 3
FIXED = [c for ink in INKS for c in ink]

WOOD = [(1, 0, 0), (2, 0, 0), (2, 1, 0), (3, 1, 0), (4, 1, 0), (4, 2, 0), (5, 3, 1), (6, 4, 2)]
GOLD = [(3, 2, 0), (5, 3, 0), (7, 5, 0), (7, 7, 3)]
FELT = [(0, 1, 0), (0, 2, 0), (0, 3, 1), (0, 4, 1), (0, 4, 2), (0, 5, 2)]
SLATE, SLATE_EDGE, SLATE_LIGHT = (0, 0, 1), (0, 0, 0), (1, 1, 2)
CARPET = [(1, 0, 1), (2, 0, 1), (3, 0, 1)]

# Where the rules' places are in the picture: the middle of a ball at x, y
FELT_L, FELT_T, FELT_R, FELT_B = 14, 102, 306, 223


def ball_x(x): return 9.25 + 1.25 * x
def ball_y(y): return 221 - 1.25 * y


def wood(i, j, along_x=True):
    a, b = (i, j) if along_x else (j, i)
    g = (a // 9 + b * 5 + (a // 37) * 3) % 11
    return WOOD[4 if g > 1 else 3 if g else 5]


def frame(p, x, y, w, h, t):
    """A wooden frame of thickness t around the inside x, y, w, h, with light from above."""
    for k in range(t):
        l, r, u, d = x - 1 - k, x + w + k, y - 1 - k, y + h + k
        out, inner = k == t - 1, k == 0
        for i in range(l, r + 1):
            p.put(i, u, WOOD[7] if out else WOOD[1] if inner else wood(i, u))
            p.put(i, d, WOOD[0] if out else WOOD[6] if inner else wood(i, d))
        for j in range(u + 1, d):
            p.put(l, j, WOOD[7] if out else WOOD[1] if inner else wood(l, j, False))
            p.put(r, j, WOOD[0] if out else WOOD[6] if inner else wood(r, j, False))


def board(p, x, y, w, h):
    frame(p, x, y, w, h, 4)
    p.box(x, y, w, h, SLATE)
    p.box(x, y, w, 1, SLATE_EDGE)
    p.box(x, y, 1, h, SLATE_EDGE)


def carpet(p):
    def c(i, j):
        a, b = (i + j) % 16, (i - j) % 16
        return CARPET[2 if a == 0 or b == 0 else 1 if (a - 8) ** 2 + (b - 8) ** 2 < 9 else 0]
    p.box(0, 0, W, H, c)


def icon(p, cx, cy, kind, r=6.0):
    """A ball of the panel."""
    ramp = BALLS[kind]

    def c(i, j):
        u, v = (i + .5 - cx) / r, (j + .5 - cy) / r
        w = math.sqrt(max(0, 1 - u * u - v * v))
        lit = -.48 * u - .60 * v + .62 * w
        if abs(u + .34) < .20 and abs(v + .42) < .20:
            return WHITE
        if kind == 'black' and u * u + v * v > .68:
            return ramp[7] if u + v > .5 else ramp[6]
        return pick(ramp[:8], .10 + .84 * max(lit, 0))
    p.disc(cx, cy, r, c)


def sight(p, x, y):
    for j in range(-2, 3):
        for i in range(-2 + abs(j), 3 - abs(j)):
            p.put(x + i, y + j, GOLD[3] if i + j < -1 else GOLD[2] if i + j < 1 else GOLD[1])


def table_at(p):
    """The table: cloth, lines, cushions, wood and pockets."""
    x, y, w, h = FELT_L, FELT_T, FELT_R - FELT_L, FELT_B - FELT_T
    frame(p, x - 6, y - 6, w + 12, h + 12, 8)

    def cloth(i, j):
        u, v = (i + .5 - 160) / 158, (j + .5 - 162.5) / 82
        d = abs(u) ** 2.6 + abs(v) ** 2.6
        return FELT[3 if d < 1.12 else 2]
    p.box(x - 6, y - 6, w + 12, h + 12, cloth)
    line = (3, 6, 4)
    bx = int(ball_x(61))
    p.box(bx, y, 1, h, line)
    cy, r = ball_y(49), 23.5
    for k in range(0, 1801):
        a = math.pi / 2 + math.pi * k / 1800
        p.put(int(bx + .5 + r * math.cos(a)), int(cy + r * math.sin(a)), line)
    for n, (hx, hy) in enumerate([(61, 30), (61, 68), (61, 49), (124, 49), (160, 49), (220, 49)]):
        i, j = int(ball_x(hx)), int(ball_y(hy))
        p.box(i, j, 2, 2, (6, 7, 6))
    # the shadow of the upper and the left cushion
    p.box(x, y, w, 2, FELT[2])
    p.box(x, y + 2, 2, h - 2, FELT[2])
    # the cushions, cut at an angle beside each pocket. k is 0 at the wood
    mid = 161.5
    top = [(0, 4, 1), (0, 5, 2), (1, 6, 3), (0, 5, 2), (0, 4, 1), (0, 3, 1)]
    low = [(0, 2, 0), (0, 3, 1), (0, 4, 1), (0, 5, 2), (1, 6, 3), (2, 6, 3)]
    for k in range(6):
        cut = k * .9
        for y0, c in ((y - 6 + k, top[k]), (y + h + 5 - k, low[k])):
            for a, b in ((x + 5 + cut, mid - 9.5 - cut * .5), (mid + 9.5 + cut * .5, x + w - 5 - cut)):
                p.box(round(a), y0, round(b) - round(a), 1, c)
        for x0, c in ((x - 6 + k, top[k]), (x + w + 5 - k, low[k])):
            p.box(x0, round(y + 5 + cut), 1, round(h - 10 - 2 * cut), c)
    for cx, cy in ((x - 3, y - 3), (x + w + 3, y - 3), (x - 3, y + h + 3), (x + w + 3, y + h + 3)):
        hole(p, cx, cy, 8.0)
    hole(p, mid, y - 7, 7.0)
    hole(p, mid, y + h + 7, 7.0)
    for n in (40, 81, 121, 202, 242, 283):
        sight(p, n, y - 11)
        sight(p, n, y + h + 10)
    for n in (132, 162, 192):
        sight(p, 3, n)
        sight(p, 316, n)


def hole(p, cx, cy, r):
    p.disc(cx, cy, r + 1.6, lambda i, j: GOLD[3] if i + j < cx + cy - r else GOLD[2] if i + j < cx + cy + 3 else GOLD[0])
    p.disc(cx, cy, r, (0, 0, 0))

    def net(i, j):
        if j > cy + r * .35:
            return (2, 1, 0) if (i + j) % 3 == 0 or (i - j) % 3 == 0 else (1, 0, 0)
        return (0, 0, 0)
    p.disc(cx, cy, r - 1, net)


def table():
    p = Picture()
    carpet(p)
    board(p, 5, 3, 310, 11)                     # the messages
    board(p, 5, 23, 180, 57)                    # the balls
    board(p, 194, 23, 121, 57)                  # the scores
    board(p, 5, 242, 310, 10)
    for n, kind in enumerate(sprites.KINDS):
        icon(p, (18, 112)[n & 1], 31 + (n >> 1) * 14, kind)
    p.box(195, 41, 119, 1, SLATE_LIGHT)
    p.box(195, 61, 119, 1, SLATE_LIGHT)
    table_at(p)
    return p


def menu():
    p = Picture()
    carpet(p)
    p.box(0, 0, W, 66, lambda i, j: wood(i, j) if j % 13 else WOOD[1])
    p.box(0, 64, W, 1, GOLD[3])
    p.box(0, 65, W, 1, GOLD[1])
    p.box(0, 66, W, 1, GOLD[0])
    loading.name(p, 20, 9)
    x, y, w, h = 26, 84, 268, 138
    p.box(x - 6, y + 2, w + 20, h + 14, (0, 0, 0))
    frame(p, x, y, w, h, 10)
    p.box(x, y, w, h, lambda i, j: FELT[1] if j == y or i == x else FELT[2] if j == y + 1 or i == x + 1 else FELT[3])
    for cx in (x - 5, x + w + 4):
        for cy in (y - 5, y + h + 4):
            sight(p, cx, cy)
    board(p, 40, 242, 240, 10)
    for n, kind in enumerate(['red', 'yellow', 'green', 'brown', 'blue', 'pink', 'black']):
        cx = 88 + n * 24
        p.disc(cx + 1.5, 207.5, 7, FELT[1])
        icon(p, cx, 206, kind, 7.0)
    return p


def pack(data):
    out, i, plain = bytearray(), 0, bytearray()

    def flush():
        while plain:
            part = plain[:128]
            del plain[:128]
            out.append(len(part) - 1)
            out.extend(part)
    while i < len(data):
        n = 1
        while n < 130 and (i + n) % 256 and data[i + n] == data[i]:
            n += 1
        if n > 2:
            flush()
            out.extend((n + 125, data[i]))
        else:
            plain.extend(data[i:i + n])
        i += n
        if not i % 256:
            flush()
    return bytes(out)


def main():
    pictures = [('LOADING', loading.loading(), ()), ('MENU', menu(), FIXED), ('TABLE', table(), FIXED)]
    parts, lights, defines = [], b'', []
    for name, pic, fixed in pictures:
        data, colours = index(pic, fixed)
        parts.append(('SCENE_' + name, pack(data)))
        lights += nxp(colours)
        print(name, len(colours), 'colours')
        if '--png' in sys.argv:
            os.makedirs(os.path.join(TOP, 'build', 'art'), exist_ok=True)
            pic.png(os.path.join(TOP, 'build', 'art', name.lower() + '.png'), 3)
    patterns, colours = sprites.sprites()
    parts += [('PART_LIGHTS', lights), ('PART_SPRITES', b''.join(patterns)), ('PART_LETTERS', font.letters() + font.figures())]
    os.makedirs(os.path.join(TOP, 'gfx', 'palettes'), exist_ok=True)
    with open(os.path.join(TOP, 'gfx', 'palettes', 'sprites.nxp'), 'wb') as f:
        f.write(nxp(colours))
    blocks = samples.samples()
    for name, d in blocks:
        parts.append(('SAMPLE_' + name, d))
    at, offsets = 4 * len(parts), b''
    for n, (name, d) in enumerate(parts):
        defines.append(f'#define {name:<16} {n}')
        if name.startswith('SAMPLE_'):
            defines.append(f'#define {name + "_AT":<24} {at}UL')
            defines.append(f'#define {name + "_SIZE":<24} {len(d)}U')
        offsets += struct.pack('<I', at)
        at += len(d)
    data = offsets + b''.join(d for _, d in parts)
    assert len(data) <= 24 * 8192, len(data)
    with open(os.path.join(TOP, 'data', 'scenes.bin'), 'wb') as f:
        f.write(data)
    with open(os.path.join(TOP, 'src', 'scenes.h'), 'w') as f:
        f.write('/* Written by tools/art/scenes.py: the parts of data/scenes.bin. */\n' + '\n'.join(defines) + f'\n#define SCENES_SIZE      {len(data)}UL\n')
    print('data/scenes.bin', len(data), 'bytes:', {n: len(d) for n, d in parts})
    if '--png' in sys.argv:
        sprites.sheet(os.path.join(TOP, 'build', 'art', 'sprites.png'))


if __name__ == '__main__':
    main()
