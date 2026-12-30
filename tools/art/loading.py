#!/usr/bin/env python3
"""Paints the loading screen, from nothing: a table under its lamp, seen from the cloth.
Alone it writes build/art/loading.png."""
import math
import os

from paint import *

# The eye is at 0, 0, EYE. x goes right, z goes away and y goes up. A ball has radius 1.
F, EYE, SKY = 300.0, 4.6, 76.0
CX = 160.0
BACK, SIDE = 45.0, 17.0             # the cushions
LAMP_Y = 26.0
LAMPS = [(-7.5, 4.5, 9, 13), (-7.5, 4.5, 17, 21), (-7.5, 4.5, 25, 29)]     # x, x, z, z

CLOTH = [(0, 1, 0), (0, 1, 1), (0, 2, 1), (0, 3, 1), (0, 4, 1), (0, 5, 1), (1, 6, 2)]
WOOD = [(1, 0, 0), (2, 0, 0), (2, 1, 0), (3, 1, 0), (4, 2, 0), (5, 3, 1), (6, 4, 2)]
GOLD = [(3, 1, 0), (4, 2, 0), (5, 3, 0), (6, 4, 0), (7, 5, 0), (7, 6, 1), (7, 7, 3), (7, 7, 5)]

SCENE = [('white', -2.9, 9.0), ('yellow', 5.3, 13.0), ('blue', -6.4, 18.0), ('pink', 1.9, 20.2), ('black', 5.6, 38.0),
         ('green', -8.6, 32.0), ('brown', 10.0, 26.0)]
SCENE += [('red', 1.9 + (2 * k - n) * 1.02, 22.6 + n * 1.78) for n in range(5) for k in range(n + 1)]


def ground(z):
    return SKY + F * EYE / z


def at(x, y, z):
    return CX + F * x / z, SKY + F * (EYE - y) / z


def light(x, z):
    """How bright the cloth is, 0 to 1: the pool below the lamps."""
    d = math.hypot((x - .5) / 17.0, (z - 21) / 23.0)
    return max(0.0, 1.04 - d * .95)


def cloth_at(x, z):
    t = light(x, z)
    for _, bx, bz in SCENE:         # a shadow falls to the side that is away from the lamps
        ox, oz = bx + (bx + 1.5) * .05, bz + (bz - 19) * .035
        d = math.hypot(x - ox, (z - oz) * .8)
        if d < .72:
            return CLOTH[0]
        if d < 1.18:
            t -= .30
        elif d < 1.5:
            t -= .14
    return pick(CLOTH, min(t, .999))


def room(p):
    """The dark hall: panels of wood, and people who watch."""
    for y in range(0, 100):
        for x in range(W):
            u = (x + 8) % 56
            c = (1, 0, 0)
            if y < 66:
                if u in (0, 1):
                    c = (0, 0, 0)
                elif u == 2:
                    c = (2, 1, 0)
                elif 9 <= u <= 48 and 24 <= y <= 60:
                    c = (2, 1, 0) if u == 48 or y == 60 else (0, 0, 0) if u == 9 or y == 24 else (1, 0, 0)
            p.put(x, y, c)
    p.box(0, 66, W, 1, (3, 1, 0))
    p.box(0, 67, W, 1, (2, 0, 0))
    p.box(0, 68, W, 40, (0, 0, 0))
    heads = [(12, 80, 6), (31, 83, 6), (52, 79, 7), (74, 82, 6), (95, 80, 6), (118, 83, 6), (140, 80, 6), (163, 82, 7), (186, 79, 6),
             (207, 83, 6), (228, 80, 7), (251, 82, 6), (272, 79, 6), (293, 83, 7), (313, 80, 6)]
    for x, y, r in heads:           # the lamp catches the top of each head
        p.box(x - r - 5, y + r + 1, 2 * r + 11, 30, (1, 0, 1))
        p.disc(x, y + r + 6, r + 5, (1, 0, 1))
        p.disc(x, y, r, (2, 1, 1))
        p.disc(x, y + 1, r, (1, 0, 0))


def lamp(p):
    """The long shade over the table, from below its edge."""
    top, bottom = 0, 17
    for y in range(top, bottom):
        half = 92 + y * 3
        for x in range(160 - half, 160 + half):
            t = (x - (160 - half)) / (2 * half)
            shade = [(0, 1, 0), (0, 2, 1), (0, 3, 1), (0, 4, 1), (0, 3, 1), (0, 2, 1), (0, 1, 0)]
            c = pick(shade, t)
            if (x - 160) % 47 == 0 and y < 14:
                c = (0, 1, 0)
            p.put(x, y, c)
    p.box(16, 14, 288, 1, GOLD[6])
    p.box(15, 15, 290, 1, GOLD[4])
    p.box(14, 16, 292, 1, GOLD[2])
    p.box(17, 17, 286, 2, (7, 7, 5))            # the light inside
    for x in range(15, 305):                    # the fringe
        p.put(x, 19, (7, 6, 2))
        if x % 3 != 2:
            p.put(x, 20, GOLD[4])
            p.put(x, 21, GOLD[3])
        if x % 3 == 0:
            p.put(x, 22, GOLD[1])


def table(p):
    for y in range(int(ground(BACK)), H):
        z = F * EYE / (y + .5 - SKY)
        for x in range(W):
            wx = (x + .5 - CX) * z / F
            if abs(wx) <= SIDE + .2 and z <= BACK:
                p.put(x, y, cloth_at(wx, z))
    # the far cushion and rail
    x0, y0 = at(-SIDE - 3, 0, BACK)
    x1, _ = at(SIDE + 3, 0, BACK)
    y1 = at(0, 1.35, BACK)[1]
    y2 = at(0, 1.35, BACK + 5.5)[1]
    for y in range(int(y1), int(y0) + 1):
        for x in range(int(x0), int(x1) + 1):
            t = light((x - CX) * BACK / F, BACK)
            p.put(x, y, pick(CLOTH, t + (.20 if y == int(y1) else .05 if y < int(y0) - 3 else -.12)))
    for y in range(int(y2) - 1, int(y1)):
        for x in range(int(x0) - 3, int(x1) + 4):
            k = y - int(y2) + 1
            p.put(x, y, [WOOD[6], WOOD[5], WOOD[3], WOOD[2], WOOD[1]][min(k, 4)])
    for x in range(int(x0) + 14, int(x1) - 10, 26):    # inlays
        for k in range(3):
            p.put(x + k, int(y2) + 1, GOLD[7 - k])
    # the side cushions, then the wood outside them: what each pixel looks at
    for y in range(int(y2), H):
        for x in range(W):
            dx, dy = (x + .5 - CX) / F, (y + .5 - SKY) / F
            s = 1 if dx > 0 else -1
            if not dx:
                continue
            z = (SIDE + 0) / abs(dx)                    # the face of the cushion
            h = EYE - dy * z
            if 0 <= h <= 1.35 and z < BACK:
                t = light(s * SIDE, z)
                p.put(x, y, pick(CLOTH, t + (.16 if h > 1.05 else 0 if h > .5 else -.14)))
                continue
            z = (EYE - 1.35) / dy if dy > 0 else 1e9    # the top
            wx = abs(dx * z)
            if SIDE < wx and z < BACK + 4 and wx < SIDE + 30:
                if wx < SIDE + 1.6:
                    p.put(x, y, pick(CLOTH, light(s * SIDE, z) + .1))
                else:
                    k = wx - SIDE - 1.6
                    grain = int(z * .8 + math.sin(wx * 3) * .7) % 5
                    t = light(s * SIDE, z) * .9 + .22
                    c = pick(WOOD, t + (.14 if k < .35 else .0) - (.12 if grain == 0 else 0) - k * .03)
                    p.put(x, y, c)
    for s in (-1, 1):                                   # the pockets at the far corners
        x, y = at(s * (SIDE - .2), 1.0, BACK)
        for j in range(-5, 8):
            for i in range(-13, 14):
                d = (i / 13) ** 2 + (j / (5 if j < 0 else 7.5)) ** 2
                if d <= 1:
                    p.put(int(x) + i, int(y) + j, (0, 0, 0) if d < .70 or j > 1 else GOLD[4] if j < -3 else GOLD[1])


def ball(p, name, bx, bz):
    ramp = BALLS[name]
    ex, ey, ez = bx, 1 - EYE, bz                        # the ball from the eye
    sx, sy = at(bx, 1, bz)
    r = F / bz * 1.02
    sx, sy = round(sx * 2) / 2, round(sy * 2) / 2
    others = [(n, x, z) for n, x, z in SCENE if (x, z) != (bx, bz) and math.hypot(x - bx, z - bz) < 7]
    for y in range(int(sy - r) - 1, int(sy + r) + 2):
        for x in range(int(sx - r) - 1, int(sx + r) + 2):
            u, v = (x + .5 - sx) / r, (y + .5 - sy) / r
            d = u * u + v * v
            if d > 1:
                continue
            w = math.sqrt(1 - d)
            # the normal, from the direction of the look
            k = ex / ez
            nx, ny, nz = u - w * k * .9, -v + w * (-ey / ez) * .9, -w
            n = math.sqrt(nx * nx + ny * ny + nz * nz)
            nx, ny, nz = nx / n, ny / n, nz / n
            lx, ly, lz = -1.5 - bx, 22.0, 17.0 - bz
            n = math.sqrt(lx * lx + ly * ly + lz * lz)
            lit = (nx * lx + ny * ly + nz * lz) / n
            t = .20 + .74 * max((lit + .30) / 1.30, 0)
            # what the ball mirrors
            dx, dy, dz = ex + u, ey - v, ez - w
            n = math.sqrt(dx * dx + dy * dy + dz * dz)
            dx, dy, dz = dx / n, dy / n, dz / n
            q = 2 * (dx * nx + dy * ny + dz * nz)
            rx, ry, rz = dx - q * nx, dy - q * ny, dz - q * nz
            px, py, pz = bx + nx, 1 + ny, bz + nz
            c = None
            if ry > .05:
                m = (LAMP_Y - py) / ry
                hx, hz = px + rx * m, pz + rz * m
                for x0, x1, z0, z1 in LAMPS:
                    if x0 <= hx <= x1 and z0 - 2 <= hz <= z1 + 2:
                        c = WHITE if x0 + .8 <= hx <= x1 - .8 and z0 - 1.2 <= hz <= z1 + 1.2 or name == 'white' else ramp[8]
            for on, ox, oz in others if r > 16 else ():     # a neighbour, as a darker spot of its colour
                a, b, e = px - ox, py - 1, pz - oz
                h = a * rx + b * ry + e * rz
                g = h * h - (a * a + b * b + e * e - 1)
                if h < 0 and g > 0 and c is None and name in ('white', 'black', 'yellow'):
                    c = BALLS[on][4 if g < .6 else 5]
            if c is None and ry < -.12:                     # the cloth below
                m = -py / ry
                g = light(px + rx * m, pz + rz * m)
                if -ry > .55 and g > .45:
                    mixed = {'white': [(2, 4, 2), (3, 5, 3), (4, 6, 4)], 'red': [(2, 0, 0), (3, 1, 0), (4, 1, 0)], 'yellow': [(2, 3, 0), (4, 4, 0), (5, 5, 0)],
                             'black': [(0, 0, 0), (0, 1, 0), (0, 2, 1)], 'blue': [(0, 1, 2), (0, 1, 3), (0, 2, 4)], 'pink': [(3, 1, 1), (4, 2, 2), (5, 3, 3)],
                             'green': [(0, 1, 1), (0, 2, 1), (0, 3, 1)], 'brown': [(1, 1, 0), (2, 1, 0), (3, 2, 0)]}[name]
                    c = pick(mixed, (1 - d) * 1.1)
            if c is None:
                if d > .90 and lit < .6:
                    t -= .10
                c = pick(ramp[:8], t)
            p.put(x, y, c)


def cue(p):
    """From the lower right edge to the white ball."""
    tx, ty = 111.0, 203.0
    hx, hy = 330.0, 247.0
    n = math.hypot(hx - tx, hy - ty)
    ux, uy = (hx - tx) / n, (hy - ty) / n
    down = dict(zip(CLOTH[1:], CLOTH))
    for y in range(190, H):                             # its shadow on the cloth
        for x in range(100, W):
            a = (x + .5 - tx) * ux + (y - 25 - ty) * uy
            b = -(x + .5 - tx) * uy + (y - 25 - ty) * ux
            if a > 4 and abs(b) < 3 + a * .028:
                c = p.px[y][x]
                p.put(x, y, down.get(down.get(c, c), c))
    for y in range(190, H):
        for x in range(100, W):
            a = (x + .5 - tx) * ux + (y + .5 - ty) * uy
            b = -(x + .5 - tx) * uy + (y + .5 - ty) * ux
            half = 5.4 + a * .030
            if a < 0 or abs(b) > half or (a < 2 and abs(b) > half - 2 + a):
                continue
            t = (b + half) / (2 * half)                 # 0 is its upper edge
            if a < 6:
                c = pick([(1, 3, 5), (2, 4, 6), (1, 3, 5), (0, 2, 4), (0, 1, 3)], t)
            elif a < 9:
                c = pick([(5, 3, 1), (6, 4, 2), (4, 2, 1), (3, 1, 0)], t)
            elif a < 24:
                c = pick([(5, 4, 1), (7, 7, 4), (7, 6, 2), (6, 5, 1), (5, 3, 0), (3, 2, 0)], t)
                if 11 <= a < 12 or 21 <= a < 22:
                    c = (3, 2, 0)
            else:
                ash = [(6, 4, 2), (7, 7, 5), (7, 6, 3), (6, 5, 2), (5, 4, 1), (4, 2, 0), (2, 1, 0)]
                c = pick(ash, t)
                g = (a - 24) % 38 - 14 * abs(t - .55)       # the arrows of the ash
                if .22 < t < .85 and 22 < g < 24:
                    c = pick([(6, 5, 2), (5, 4, 1), (4, 2, 0)], t)
            p.put(x, y, c)


# ---- the name ----

LETTER_W, LETTER_H = 38, 46


def bar(d, k, pts):
    d.polygon([(x * k, y * k) for x, y in pts], fill=255)


def letter(name):
    """Letters with heavy stems and flat feet."""
    w, h, s, t = LETTER_W, LETTER_H, 11, 5                  # s is a stem, t a thin line

    def draw(d, k):
        if name == 'N':
            bar(d, k, [(0, 0), (13, 0), (28, 29), (28, t), (24, t), (24, 0), (38, 0), (38, t), (34, t), (34, h), (26, h), (10, 15), (10, h - t), (14, h - t), (14, h), (0, h), (0, h - t), (4, h - t), (4, t), (0, t)])
        if name == 'K':
            bar(d, k, [(0, 0), (19, 0), (19, t), (15.5, t), (15.5, 20), (26, t), (22, t), (22, 0), (37, 0), (37, t), (32.5, t), (22.5, 19), (34, h - t), (38, h - t), (38, h), (21, h), (21, h - t), (24, h - t), (16.5, 27), (15.5, 28.5), (15.5, h - t), (19, h - t), (19, h), (0, h), (0, h - t), (4, h - t), (4, t), (0, t)])
        if name == 'E':
            bar(d, k, [(0, 0), (34, 0), (34, 13), (30, 13), (28, t), (15.5, t), (15.5, 20), (21, 20), (22, 15), (26, 15), (26, 31), (22, 31), (21, 25.5), (15.5, 25.5), (15.5, h - t), (28, h - t), (31, 32), (35, 32), (35, h), (0, h), (0, h - t), (4, h - t), (4, t), (0, t)])
        if name == 'R':
            bar(d, k, [(0, 0), (22, 0), (22, 27), (15.5, 27), (15.5, h - t), (19, h - t), (19, h), (0, h), (0, h - t), (4, h - t), (4, t), (0, t)])
            d.ellipse([9 * k, 0, 35.5 * k, 26.5 * k], fill=255)
            d.ellipse([13.5 * k, t * k, 24 * k, 21.5 * k], fill=0)
            d.rectangle([15.5 * k, t * k, 19 * k, 21.5 * k], fill=0)
            bar(d, k, [(15.5, 23), (25, 23), (35, h - t), (38, h - t), (38, h), (26, h)])
            d.rectangle([4 * k, t * k, 15.4 * k, (h - t) * k], fill=255)
        if name == 'S':
            path = []
            for n in range(0, 101):                         # the spine: two arcs that meet
                a = n / 100
                if a <= .5:
                    g = math.radians(-20 - 230 * a * 2)
                    path.append((18 + 11.2 * math.cos(g), 13 + 10.4 * math.sin(g)))
                else:
                    g = math.radians(-70 + 230 * (a - .5) * 2)
                    path.append((18.4 + 11.8 * math.cos(g), 33 + 10.2 * math.sin(g)))
            for n, (x, y) in enumerate(path):
                a = n / 100
                fat = 2.8 + 3.0 * math.exp(-((a - .5) / .20) ** 2)
                d.ellipse([(x - fat) * k, (y - fat) * k, (x + fat) * k, (y + fat) * k], fill=255)
            bar(d, k, [(33, 1), (33, 15), (29.5, 15), (25, 7), (30, 3), (30, 1)])
            bar(d, k, [(2, 45), (2, 30), (5.5, 30), (11, 39), (5, 43), (5, 45)])
    return shape(draw, w, h)


def name(p, x, y):
    faces = []
    for c in 'SNOOKER':
        faces.append((x, c))
        x += {'S': 38, 'N': 42, 'O': 42, 'K': 41, 'E': 38, 'R': 40}[c]
    for x, c in faces:                                      # depth first, for all of them
        if c != 'O':
            m = letter(c)
            for k in range(4, 0, -1):
                p.mask(m, (2, 0, 0) if k > 1 else (3, 1, 0), x + k, y + k)
            for i, j in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, -1), (-1, 1), (1, 1)):
                p.mask(m, (2, 0, 0), x + i, y + j)
    for x, c in faces:
        if c != 'O':
            m = letter(c)

            def face(i, j):
                if (i - 1, j) not in m or (i, j - 1) not in m:
                    return (7, 7, 6)
                if (i + 1, j) not in m or (i, j + 1) not in m:
                    return (5, 2, 0)
                rows = [(7, 7, 4), (7, 7, 2), (7, 6, 1), (7, 6, 0), (7, 5, 0), (6, 4, 0), (7, 5, 0), (7, 6, 1)]
                return rows[min(j * 8 // LETTER_H, 7)]
            p.mask(m, face, x, y)
    n = 0
    for x, c in faces:                                      # the two Os are a red and the black
        if c == 'O':
            logo_ball(p, x + 20, y + 24, 20.5, 'black' if n else 'red')
            n += 1


def logo_ball(p, cx, cy, r, name):
    ramp = BALLS[name]
    p.disc(cx + 3, cy + 3, r, (0, 0, 0))
    p.disc(cx, cy, r + 1, (2, 0, 0) if name == 'red' else (3, 2, 0))

    def c(i, j):
        u, v = (i + .5 - cx) / r, (j + .5 - cy) / r
        w = math.sqrt(max(0, 1 - u * u - v * v))
        lit = -.42 * u - .62 * v + .66 * w
        a, b = u + .36, v + .46
        if abs(a * .95 + b * .2) < .20 and abs(b - a * .3) < .115:
            return WHITE
        if u * u + v * v > .80 and u + v > .75:             # light from the cloth, along the edge
            return ramp[5] if name == 'red' else (2, 2, 3)
        return pick(ramp[:8], .06 + .86 * max(lit, 0))
    p.disc(cx, cy, r, c)


def loading():
    p = Picture()
    room(p)
    table(p)
    for b in sorted(SCENE, key=lambda b: -b[2]):
        ball(p, *b)
    cue(p)
    lamp(p)
    name(p, 20, 25)
    return p


if __name__ == '__main__':
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'build', 'art')
    os.makedirs(out, exist_ok=True)
    pic = loading()
    pic.png(os.path.join(out, 'loading.png'), 3)
    print(len(index(pic)[1]), 'colours')
