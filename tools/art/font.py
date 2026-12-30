"""The letters of the game: 8 x 8, with stems of two pixels. And the figures of the scores,
8 x 13. Drawn for this game."""

ROWS = {
    'A': '..XXX... .XXXXX.. XX...XX. XX...XX. XXXXXXX. XX...XX. XX...XX.',
    'B': 'XXXXXX.. XX...XX. XX...XX. XXXXXX.. XX...XX. XX...XX. XXXXXX..',
    'C': '..XXXX.. .XX..XX. XX...... XX...... XX...... .XX..XX. ..XXXX..',
    'D': 'XXXXX... XX..XX.. XX...XX. XX...XX. XX...XX. XX..XX.. XXXXX...',
    'E': 'XXXXXXX. XX...... XX...... XXXXX... XX...... XX...... XXXXXXX.',
    'F': 'XXXXXXX. XX...... XX...... XXXXX... XX...... XX...... XX......',
    'G': '..XXXX.. .XX..XX. XX...... XX..XXX. XX...XX. .XX..XX. ..XXXXX.',
    'H': 'XX...XX. XX...XX. XX...XX. XXXXXXX. XX...XX. XX...XX. XX...XX.',
    'I': '.XXXXXX. ...XX... ...XX... ...XX... ...XX... ...XX... .XXXXXX.',
    'J': '...XXXX. ....XX.. ....XX.. ....XX.. XX..XX.. XX..XX.. .XXXX...',
    'K': 'XX...XX. XX..XX.. XX.XX... XXXX.... XXXXX... XX..XX.. XX...XX.',
    'L': 'XX...... XX...... XX...... XX...... XX...... XX...... XXXXXXX.',
    'M': 'XX...XX. XXX.XXX. XXXXXXX. XX.X.XX. XX...XX. XX...XX. XX...XX.',
    'N': 'XX...XX. XXX..XX. XXXX.XX. XX.XXXX. XX..XXX. XX...XX. XX...XX.',
    'O': '..XXX... .XX.XX.. XX...XX. XX...XX. XX...XX. .XX.XX.. ..XXX...',
    'P': 'XXXXXX.. XX...XX. XX...XX. XXXXXX.. XX...... XX...... XX......',
    'Q': '..XXX... .XX.XX.. XX...XX. XX...XX. XX.X.XX. .XX.XX.. ..XXX.X.',
    'R': 'XXXXXX.. XX...XX. XX...XX. XXXXXX.. XX.XX... XX..XX.. XX...XX.',
    'S': '.XXXXX.. XX...XX. XX...... .XXXXX.. .....XX. XX...XX. .XXXXX..',
    'T': '.XXXXXX. ...XX... ...XX... ...XX... ...XX... ...XX... ...XX...',
    'U': 'XX...XX. XX...XX. XX...XX. XX...XX. XX...XX. XX...XX. .XXXXX..',
    'V': 'XX...XX. XX...XX. XX...XX. .XX.XX.. .XX.XX.. ..XXX... ...X....',
    'W': 'XX...XX. XX...XX. XX...XX. XX.X.XX. XXXXXXX. XXX.XXX. XX...XX.',
    'X': 'XX...XX. .XX.XX.. ..XXX... ...X.... ..XXX... .XX.XX.. XX...XX.',
    'Y': '.XX..XX. .XX..XX. ..XXXX.. ...XX... ...XX... ...XX... ...XX...',
    'Z': 'XXXXXXX. ....XX.. ...XX... ..XX.... .XX..... XX...... XXXXXXX.',
    '0': '.XXXXX.. XX...XX. XX..XXX. XX.X.XX. XXX..XX. XX...XX. .XXXXX..',
    '1': '...XX... ..XXX... .XXXX... ...XX... ...XX... ...XX... .XXXXXX.',
    '2': '.XXXXX.. XX...XX. .....XX. ...XXX.. .XXX.... XX...... XXXXXXX.',
    '3': '.XXXXX.. XX...XX. .....XX. ..XXXX.. .....XX. XX...XX. .XXXXX..',
    '4': '...XXX.. ..XXXX.. .XX.XX.. XX..XX.. XXXXXXX. ....XX.. ....XX..',
    '5': 'XXXXXXX. XX...... XXXXXX.. .....XX. .....XX. XX...XX. .XXXXX..',
    '6': '..XXXX.. .XX..... XX...... XXXXXX.. XX...XX. XX...XX. .XXXXX..',
    '7': 'XXXXXXX. .....XX. ....XX.. ...XX... ..XX.... ..XX.... ..XX....',
    '8': '.XXXXX.. XX...XX. XX...XX. .XXXXX.. XX...XX. XX...XX. .XXXXX..',
    '9': '.XXXXX.. XX...XX. XX...XX. .XXXXXX. .....XX. ....XX.. .XXXX...',
    '.': '........ ........ ........ ........ ........ ...XX... ...XX...',
    ',': '........ ........ ........ ........ ...XX... ...XX... ..XX....',
    "'": '...XX... ...XX... ..XX.... ........ ........ ........ ........',
    '(': '....XX.. ...XX... ..XX.... ..XX.... ..XX.... ...XX... ....XX..',
    ')': '..XX.... ...XX... ....XX.. ....XX.. ....XX.. ...XX... ..XX....',
    '/': '.....XX. ....XX.. ....XX.. ...XX... ..XX.... ..XX.... .XX.....',
    '?': '.XXXXX.. XX...XX. ....XX.. ...XX... ...XX... ........ ...XX...',
    '&': '..XXX... .XX.XX.. ..XXX... .XXX.XX. XX.XXX.. XX..XX.. .XXX.XX.',
    ':': '........ ...XX... ...XX... ........ ...XX... ...XX... ........',
    '-': '........ ........ ........ .XXXXXX. ........ ........ ........',
    '\x7f': '.XXXXXX. XX....XX X..XXX.X X.XX...X X..XXX.X XX....XX .XXXXXX.',
}

FIGURES = [
    '..XXXX.. .XXXXXX. XXX..XXX XX....XX XX....XX XX....XX XX....XX XX....XX XX....XX XX....XX XXX..XXX .XXXXXX. ..XXXX..',
    '...XX... ..XXX... .XXXX... XXXXX... ...XX... ...XX... ...XX... ...XX... ...XX... ...XX... ...XX... .XXXXXX. .XXXXXX.',
    '..XXXX.. .XXXXXX. XXX..XXX XX....XX ......XX .....XXX ....XXX. ...XXX.. ..XXX... .XXX.... XXX..... XXXXXXXX XXXXXXXX',
    '..XXXX.. .XXXXXX. XXX..XXX XX....XX ......XX ....XXX. ....XXX. ......XX ......XX XX....XX XXX..XXX .XXXXXX. ..XXXX..',
    '.....XX. ....XXX. ...XXXX. ..XXXXX. .XXX.XX. XXX..XX. XX...XX. XXXXXXXX XXXXXXXX .....XX. .....XX. .....XX. .....XX.',
    'XXXXXXXX XXXXXXXX XX...... XX...... XXXXXX.. XXXXXXX. .....XXX ......XX ......XX XX....XX XXX..XXX .XXXXXX. ..XXXX..',
    '...XXXX. ..XXXXX. .XXX.... XXX..... XX...... XXXXXX.. XXXXXXX. XXX..XXX XX....XX XX....XX XXX..XXX .XXXXXX. ..XXXX..',
    'XXXXXXXX XXXXXXXX ......XX .....XXX .....XX. ....XXX. ....XX.. ...XXX.. ...XX... ..XXX... ..XX.... ..XX.... ..XX....',
    '..XXXX.. .XXXXXX. XXX..XXX XX....XX XXX..XXX .XXXXXX. .XXXXXX. XXX..XXX XX....XX XX....XX XXX..XXX .XXXXXX. ..XXXX..',
    '..XXXX.. .XXXXXX. XXX..XXX XX....XX XX....XX XXX..XXX .XXXXXXX ..XXXXXX ......XX .....XXX ....XXX. .XXXXX.. .XXXX...',
]


def columns(rows, height):
    """Eight columns of a letter, each a number with bit y for row y."""
    rows = rows.split()
    assert len(rows) in (height, height - 1) and all(len(r) == 8 for r in rows), rows
    return [sum((r[x] == 'X') << y for y, r in enumerate(rows)) for x in range(8)]


def letters():
    """From the space to 0x7F, 8 bytes each: one for each column."""
    out = b''
    for c in range(32, 128):
        out += bytes(columns(ROWS[chr(c)], 8) if chr(c) in ROWS else [0] * 8)
    return out


def figures():
    """Ten figures, 16 bytes each: a word for each column."""
    return b''.join(v.to_bytes(2, 'little') for f in FIGURES for v in columns(f, 13))
