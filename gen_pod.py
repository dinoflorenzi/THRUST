#!/usr/bin/env python3
"""Genera thrust_pod.inc: sfera, piedistallo (disegni originali),
sagoma della sfera e tabelle del cavo."""
import math
from pathlib import Path

TETHER_X, TETHER_Y = 12, 24          # lunghezza del cavo: colonne, righe


def colonne(img, w):
    """img[linea][pixel] -> byte per colonne"""
    return [(img[y][2 * k] * 16 + img[y][2 * k + 1]) for k in range(w) for y in range(len(img))]


def sfera():
    img = []
    for y in range(12):
        riga = []
        for x in range(6):
            dx, dy = ((x + .5) * 2 - 6) / 6, (y + .5 - 6) / 6
            c = 0
            if dx * dx + dy * dy <= 1.0:
                c = 4 if (dx + .35) ** 2 + (dy + .4) ** 2 < .12 else 2
            riga.append(c)
        img.append(riga)
    return img


def piede():
    larghezze = [4, 2, 2, 2, 2, 4, 8, 10]          # pixel pieni per linea, centrati
    return [[3 if abs(x + .5 - 5) < w / 2 else 0 for x in range(10)] for w in larghezze]


def fcb(v):
    return ''.join('        FCB     %s\n' % ','.join('$%02X' % (x & 255) for x in v[i:i + 16])
                   for i in range(0, len(v), 16))


def main():
    ball, base = colonne(sfera(), 3), colonne(piede(), 5)
    hit = []
    for r in range(5):
        cols = [k for k in range(3) if ball[k * 10 + 2 * r] or ball[k * 10 + 2 * r + 1]]
        hit += [cols[0], cols[-1]] if cols else [255, 0]
    mezzo, intero, seni = [], [], []
    for i in range(64):
        a = i * math.pi / 32
        mezzo.append((round(TETHER_X / 2 * math.sin(a) * 256), round(-TETHER_Y / 2 * math.cos(a) * 256)))
        intero += [round(TETHER_X * math.sin(a)), round(-TETHER_Y * math.cos(a))]
    seni = [round(127 * math.sin(i * math.pi / 16)) for i in range(32)]
    out = ['* generato da gen_pod.py - non modificare\n', 'PODSPR\n', fcb(ball), 'BASESPR\n', fcb(base),
           'PODHIT\n', fcb(hit), 'HALFTAB\n']
    out += ['        FDB     $%04X,$%04X\n' % (x & 0xffff, y & 0xffff) for x, y in mezzo]
    out += ['FULLTAB\n', fcb(intero), 'SINTAB\n', fcb(seni)]
    Path('thrust_pod.inc').write_text(''.join(out))
    return ball, base, hit, mezzo, intero, seni


if __name__ == '__main__':
    main()
