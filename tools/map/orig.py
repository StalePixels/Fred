"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K, SRC has the offset in the file for each address, or -1. The
tape has one block of code, 0x4000 to 0xB82D, with the loading screen at its
start. The game starts at 0x764D. Nothing is packed or scrambled in the file.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'FRED.TAP')
BASE, SIZE, OFFSET = 0x4000, 30766, 475

with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
SRC = [-1] * 65536
for start, size, offset in ((BASE, SIZE, OFFSET),):
    MEM[start:start + size] = DATA[offset:offset + size]
    SRC[start:start + size] = range(offset, offset + size)
os.makedirs(OUT, exist_ok=True)
