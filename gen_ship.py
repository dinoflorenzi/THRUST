#!/usr/bin/env python3
"""Genera thrust_ship.inc: nave originale in 32 angoli, sagome per le
collisioni e tabelle della spinta."""
import math
from pathlib import Path

# sagoma in unita' schermo (20 x 16), prua in alto
SAGOMA = [(0, -8), (2.5, -2), (7.5, 6), (3, 4.5), (0, 2), (-3, 4.5), (-7.5, 6), (-2.5, -2)]
COLORE = 4


def dentro(x, y):
    r = False
    for (x1, y1), (x2, y2) in zip(SAGOMA, SAGOMA[1:] + SAGOMA[:1]):
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            r = not r
    return r


def disegna(ang):
    """matrice 16 linee x 10 pixel (un pixel BM16 = 2 unita' di larghezza)"""
    c, s = math.cos(ang), math.sin(ang)
    img = []
    for ly in range(16):
        riga = []
        for px in range(10):
            n = 0
            for i in range(4):
                for j in range(4):
                    x = (px + (i + .5) / 4) * 2 - 10
                    y = ly + (j + .5) / 4 - 8
                    n += dentro(x * c + y * s, -x * s + y * c)
            riga.append(n >= 7)
        img.append(riga)
    return img


def fcb(v):
    return ''.join('        FCB     %s\n' % ','.join('$%02X' % x for x in v[i:i + 16]) for i in range(0, len(v), 16))


def main():
    sprite, sagoma, spinta = [], [], []
    for a in range(32):
        ang = a * math.pi / 16
        img = disegna(ang)
        byte = [[(COLORE * 16 if r[2 * k] else 0) | (COLORE if r[2 * k + 1] else 0) for k in range(5)] for r in img]
        sprite.append([byte[y][k] for k in range(5) for y in range(16)])     # per colonne
        for r in range(8):                                                   # per riga mondo
            cols = [k for k in range(5) if byte[2 * r][k] or byte[2 * r + 1][k]]
            sagoma += [cols[0], cols[-1]] if cols else [255, 0]
        spinta.append((round(5120 * math.sin(ang)), round(-10240 * math.cos(ang))))
    out = ['* generato da gen_ship.py - non modificare\n', 'SHIPSPR\n']
    out += [fcb(s) for s in sprite]
    out += ['SHIPHIT\n', fcb(sagoma), 'THRTAB\n']
    out += ['        FDB     $%04X,$%04X\n' % (x & 0xffff, y & 0xffff) for x, y in spinta]
    Path('thrust_ship.inc').write_text(''.join(out))
    return sprite


if __name__ == '__main__':
    main()
