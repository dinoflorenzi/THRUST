#!/usr/bin/env python3
"""Genera thrust_obj.inc: oggetti (disegni originali), sagome d'urto
e velocita' dei proiettili."""
import math
from pathlib import Path

CANNONE = """
..........
..........
........44
.......444
......444.
.....444..
....444...
..22442...
.222222...
22222222..
222442222.
2224422222
2222222222
2222222222
22.2222.22
22.2222.22
"""
SERBATOIO = """
..3333..
.333333.
33333333
33333333
34444433
34433333
34433333
34444333
34444333
34433333
34433333
34433333
33333333
33333333
33333333
.333333.
..3333..
.33..33.
.33..33.
333..333
"""
GENERATORE = """
......22..
......22..
......44..
......22..
..4444444.
.444444444
4442222444
4422442244
4424444244
4424444244
4422442244
4442222444
4444444444
4444444444
2222222222
2222222222
44.4444.44
44.4444.44
44.4444.44
4444444444
"""
INTERR = """
..33
..33
.333
3344
3444
3444
3444
3444
3444
3444
3444
3344
.333
..33
..33
..33
"""


def immagine(testo):
    return [[0 if c == '.' else int(c) for c in r] for r in testo.split()]


def specchia_x(i):
    return [r[::-1] for r in i]


def dati(img):
    w = len(img[0]) // 2
    byte = lambda y, k: img[y][2 * k] * 16 + img[y][2 * k + 1]
    spr = [byte(y, k) for k in range(w) for y in range(len(img))]
    hit = []
    for r in range(len(img) // 2):
        pieni = [k for k in range(w) if byte(2 * r, k) or byte(2 * r + 1, k)]
        hit += [pieni[0], pieni[-1]] if pieni else [255, 0]
    return w, len(img) // 2, spr, hit


def fcb(v):
    return ''.join('        FCB     %s\n' % ','.join('$%02X' % (x & 255) for x in v[i:i + 16])
                   for i in range(0, len(v), 16))


def oggetti():
    c = immagine(CANNONE)
    interr = immagine(INTERR)
    # 0 su-destra, 1 giu-destra, 2 su-sinistra, 3 giu-sinistra, 4 serbatoio,
    # 5 piedistallo (disegnato dal motore), 6 generatore, 7-8 interruttori
    return {0: c, 1: c[::-1], 2: specchia_x(c), 3: specchia_x(c)[::-1], 4: immagine(SERBATOIO),
            6: immagine(GENERATORE), 7: interr, 8: specchia_x(interr)}


def velocita():
    return [(round(1.25 * math.sin(i * math.pi / 16) * 256),
             round(-2.5 * math.cos(i * math.pi / 16) * 256)) for i in range(32)]


def main():
    ogg = oggetti()
    misure = {0: (5, 8), 1: (5, 8), 2: (5, 8), 3: (5, 8), 4: (4, 10), 6: (5, 10), 7: (2, 8), 8: (2, 8)}
    out = ['* generato da gen_obj.py - non modificare\n', '* per tipo: disegno, sagoma, larghezza, righe\n', 'OBJTAB\n']
    for t in range(9):
        if t in ogg:
            out.append('        FDB     OS%d,OH%d\n        FCB     %d,%d\n' % ((t, t) + misure[t]))
        else:
            out.append('        FDB     0,0\n        FCB     0,0\n')
    for t, img in ogg.items():
        w, h, spr, hit = dati(img)
        assert (w, h) == misure[t], (t, w, h)
        out += ['OS%d\n' % t, fcb(spr), 'OH%d\n' % t, fcb(hit)]
    out.append('BVEL\n')
    out += ['        FDB     $%04X,$%04X\n' % (x & 0xffff, y & 0xffff) for x, y in velocita()]
    Path('thrust_obj.inc').write_text(''.join(out))


if __name__ == '__main__':
    main()
