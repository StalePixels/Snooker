"""The sprites: balls, their shadow, the cross. The game draws the cue itself."""
import math

from paint import *

KINDS = ['white', 'red', 'yellow', 'green', 'brown', 'blue', 'pink', 'black']
# Indexes of the sprite palette. Nine for each ball come first.
SHADOW, CROSS, CROSS_EDGE, CUE = 72, 73, 74, 76
CUE_COLOURS = [(2, 5, 7), (1, 3, 6), (7, 7, 6), (7, 6, 3), (6, 5, 2), (4, 3, 0), (3, 1, 0), (1, 0, 0)]


def ball_levels(r):
    """The step of the ramp for each pixel of a ball of radius r, in the middle of 16 x 16."""
    out = {}
    for y in range(16):
        for x in range(16):
            u, v = (x + .5 - 8) / r, (y + .5 - 8) / r
            d = u * u + v * v
            if d > 1.02:
                continue
            w = math.sqrt(max(0, 1 - d))
            lit = -.50 * u - .62 * v + .60 * w
            out[x, y] = min(7, max(1, int(1 + 6.6 * max(lit, 0) + .4)))
    return out


def sprites():
    """Patterns of 256 bytes, and the palette."""
    out, colours = [], [None] * 256
    for n, k in enumerate(KINDS):
        colours[9 * n:9 * n + 9] = BALLS[k]
    colours[SHADOW], colours[CROSS], colours[CROSS_EDGE] = (0, 2, 0), (7, 7, 7), (0, 1, 0)
    colours[CUE:CUE + 8] = CUE_COLOURS
    for size, less in ((4.0, 0), (3.0, 2), (2.0, 3)):   # on the table, then two on its way down
        for n in range(8):
            p = [TRANSPARENT] * 256
            for (x, y), t in ball_levels(size).items():
                p[y * 16 + x] = 9 * n + max(t - less, 0)
            if size == 4.0:
                p[6 * 16 + 6] = p[5 * 16 + 6] = 9 * n + 8
                if n == 7:                              # the black one needs an edge on the dark side
                    p[5 * 16 + 6] = p[6 * 16 + 6] = 8
            out.append(bytes(p))
    p = [TRANSPARENT] * 256
    for x, y in ball_levels(4.0):
        p[y * 16 + x] = SHADOW
    out.append(bytes(p))
    p = [TRANSPARENT] * 256                             # the cross: its middle is between 7 and 8
    arms = {(7 + i, j) for i in (0, 1) for j in (1, 2, 3, 4, 5, 10, 11, 12, 13, 14)}
    arms |= {(j, i) for i, j in arms}
    for x, y in arms:
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                p[(y + j) * 16 + x + i] = CROSS_EDGE
    for x, y in arms:
        p[y * 16 + x] = CROSS
    out.append(bytes(p))
    return out, colours


def sheet(path):
    out, colours = sprites()
    im = Picture(16 * 8, 16 * ((len(out) + 7) // 8), (0, 4, 1))
    for n, p in enumerate(out):
        for k, c in enumerate(p):
            if c != TRANSPARENT:
                im.put(n % 8 * 16 + k % 16, n // 8 * 16 + k // 16, colours[c])
    im.png(path, 8)
