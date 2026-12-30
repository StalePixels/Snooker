#!/usr/bin/env python3
"""Decodes every item of map.json from the original. Pictures, texts and tunes go to
build/map/. It stops when an item is wrong, and lists the bytes that are in no item."""
import json
import math
import os
import struct
import sys
import wave

from PIL import Image

from orig import DATA, FIRST, MEM, OFFSET, OUT

HERE = os.path.dirname(os.path.abspath(__file__))


def bitmap(d, up):
    rows = d[::-1] if up else d
    im = Image.new('P', (8, len(rows)))
    im.putpalette([255] * 3 + [0] * 3)
    im.putdata([b >> (7 - x) & 1 for b in rows for x in range(8)])
    return im.resize((64, len(rows) * 8), 0)


def tune(d, path):
    """Each note is tenths of a semitone below middle C. 0 is the long one."""
    out = b''
    for v in d[:-1]:
        f, n = 261.63 * 2 ** (-v / 120), int(22050 * (.05 if v else .3))
        out += b''.join(struct.pack('<h', 6000 if math.sin(2 * math.pi * f * t / 22050) > 0 else -6000) for t in range(n))
    with wave.open(path, 'wb') as w:
        w.setparams((1, 2, 22050, 0, 'NONE', ''))
        w.writeframes(out)


def main():
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    used = [None] * len(DATA)
    texts = []
    for it in items:
        d = b''
        for p in it['pieces']:
            a, n = p['offset'], p['length']
            if a + n > len(DATA):
                sys.exit(f"{it['id']} is outside the file")
            for k in range(a, a + n):
                if used[k]:
                    sys.exit(f"{it['id']} and {used[k]} share byte {k}")
                used[k] = it['id']
            d += DATA[a:a + n]
        if 'address' in it:
            at = int(it['address'], 16)
            if at - FIRST + OFFSET != it['pieces'][0]['offset'] or bytes(MEM[at:at + len(d)]) != d:
                sys.exit(f"{it['id']} is not at {it['address']}")
        name = os.path.join(OUT, it['id'].replace('/', '_'))
        if it['kind'] in ('bitmap', 'tiles'):
            if len(d) != it['height'] * it['width_bytes']:
                sys.exit(f"{it['id']} has another size")
            bitmap(d, it.get('rows') == 'bottom-up').save(name + '.png')
        elif it['kind'] == 'text':
            if d[-1] or 0 in d[1:-1]:
                sys.exit(f"{it['id']} does not end at its 0")
            texts.append(f"{it['id']}: {d[:-1]!r}")
        elif it['kind'] == 'tune':
            if d[-1] != 0xFE or 0xFE in d[:-1]:
                sys.exit(f"{it['id']} does not end at its 0xFE")
            tune(d, name + '.wav')
        elif it['kind'] == 'work' and len(set(d)) > 2:
            sys.exit(f"{it['id']} has data")
    with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
        f.write('\n'.join(texts) + '\n')
    gaps = [k for k, u in enumerate(used) if not u]
    print(len(items), 'items.', 'Bytes in no item:', gaps or 'none')
    return bool(gaps)


if __name__ == '__main__':
    sys.exit(main())
