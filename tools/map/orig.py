"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K. SRC has the offset in the file for each address, or -1. The
tape has the game in one block, 0x6800 to 0x7FFF. Nothing is packed or
scrambled in the file.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'Snooker (Currys).tzx')
FIRST, SIZE, OFFSET = 0x6800, 6144, 225

with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
SRC = [-1] * 65536
MEM[FIRST:FIRST + SIZE] = DATA[OFFSET:OFFSET + SIZE]
SRC[FIRST:FIRST + SIZE] = range(OFFSET, OFFSET + SIZE)
os.makedirs(OUT, exist_ok=True)
