"""What the painters share. A picture has a Next colour, (red, green, blue) with 0 to 7
each, for each pixel. Nothing is mixed between two colours: every edge is hard."""
from PIL import Image, ImageDraw

W, H = 320, 256
TRANSPARENT = 227
V = [0, 36, 73, 109, 146, 182, 219, 255]


class Picture:
    def __init__(self, w=W, h=H, c=(0, 0, 0)):
        self.w, self.h = w, h
        self.px = [[c] * w for _ in range(h)]

    def put(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y][x] = c

    def box(self, x, y, w, h, c):
        for j in range(max(y, 0), min(y + h, self.h)):
            for i in range(max(x, 0), min(x + w, self.w)):
                self.px[j][i] = c(i, j) if callable(c) else c

    def mask(self, m, c, x=0, y=0):
        """m is a set of (x, y)."""
        for i, j in m:
            self.put(i + x, j + y, c(i, j) if callable(c) else c)

    def disc(self, cx, cy, r, c):
        for j in range(int(cy - r) - 1, int(cy + r) + 2):
            for i in range(int(cx - r) - 1, int(cx + r) + 2):
                if (i + .5 - cx) ** 2 + (j + .5 - cy) ** 2 <= r * r:
                    self.put(i, j, c(i, j) if callable(c) else c)

    def png(self, path, scale=1):
        im = Image.new('RGB', (self.w, self.h))
        im.putdata([tuple(V[k] for k in c) for row in self.px for c in row])
        im.resize((self.w * scale, self.h * scale), 0).save(path)


def shape(draw, w, h, k=8):
    """The pixels of a shape that `draw` paints k times larger: those with half or more in it."""
    im = Image.new('L', (w * k, h * k))
    draw(ImageDraw.Draw(im), k)
    small = im.resize((w, h), Image.BOX)
    px = small.load()
    return {(x, y) for y in range(h) for x in range(w) if px[x, y] >= 128}


def pick(ramp, t):
    """The step of a ramp for t from 0 to 1."""
    n = len(ramp)
    return ramp[min(max(int(t * n), 0), n - 1)]


def nxp(colours):
    """256 colours in 9 bits, for the hardware."""
    out = b''
    for i in range(256):
        r, g, b = colours[i] if i < len(colours) and colours[i] else (0, 0, 0)
        out += bytes([r << 5 | g << 2 | b >> 1, b & 1])
    return out


def index(picture, fixed=()):
    """Indexes for the colours of a picture, after those of `fixed`."""
    colours, at = list(fixed), {}
    for row in picture.px:
        for c in row:
            if c not in at:
                if len(colours) == TRANSPARENT:
                    colours.append(None)
                at[c] = len(colours)
                colours.append(c)
                assert not (c[0] == 7 and c[1] == 0 and c[2] >= 6), 'this colour is transparent'
    assert len(colours) <= 256, len(colours)
    return bytes(at[picture.px[y][x]] for x in range(picture.w) for y in range(picture.h)), colours


# The colours of the balls, from dark to light. The last ones are the shine.
BALLS = {
    'white': [(2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 4), (6, 6, 5), (6, 6, 6), (7, 7, 5), (7, 7, 6), (7, 7, 7)],
    'red': [(1, 0, 0), (2, 0, 0), (3, 0, 0), (4, 0, 0), (5, 0, 0), (6, 0, 0), (7, 0, 0), (7, 1, 1), (7, 3, 2)],
    'yellow': [(2, 1, 0), (3, 2, 0), (4, 3, 0), (5, 4, 0), (6, 5, 0), (7, 5, 0), (7, 6, 0), (7, 7, 1), (7, 7, 4)],
    'green': [(0, 1, 1), (0, 1, 1), (0, 2, 1), (0, 2, 2), (0, 3, 2), (0, 4, 2), (0, 5, 3), (1, 6, 3), (3, 7, 5)],
    'brown': [(1, 0, 0), (1, 0, 0), (2, 1, 0), (3, 1, 0), (3, 1, 0), (4, 2, 0), (5, 2, 1), (6, 3, 1), (7, 5, 3)],
    'blue': [(0, 0, 1), (0, 0, 2), (0, 0, 3), (0, 0, 4), (0, 1, 5), (0, 1, 6), (0, 2, 7), (1, 3, 7), (3, 5, 7)],
    'pink': [(2, 0, 1), (3, 1, 2), (4, 1, 2), (5, 2, 3), (6, 2, 4), (7, 3, 4), (7, 4, 5), (7, 5, 6), (7, 6, 6)],
    'black': [(0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 1), (1, 1, 1), (1, 1, 1), (1, 1, 2), (2, 2, 3), (4, 4, 5)],
}
WHITE = (7, 7, 7)
