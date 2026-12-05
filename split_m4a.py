#!/usr/bin/env python3
"""Divide il binario DECB di thrust_m4a_bank.asm in due file:
thrust_main.bin (RAM fissa, con l'indirizzo di EXEC) e
thrust_b6.bin (segmenti in $6000-$9FFF, da caricare nel banco 6)."""
import sys
from pathlib import Path


def segmenti(d):
    i = 0
    while d[i] == 0:
        n, a = d[i + 1] * 256 + d[i + 2], d[i + 3] * 256 + d[i + 4]
        yield a, d[i + 5:i + 5 + n]
        i += 5 + n
    yield None, d[i + 3] * 256 + d[i + 4]


def decb(parti, exe):
    out = bytearray()
    for a, dati in parti:
        out += bytes((0, len(dati) >> 8, len(dati) & 255, a >> 8, a & 255)) + dati
    return bytes(out) + bytes((255, 0, 0, exe >> 8, exe & 255))


def main():
    if len(sys.argv) != 2:
        sys.exit('uso: python split_m4a.py thrust_m4a_all.bin')
    *parti, (_, exe) = segmenti(Path(sys.argv[1]).read_bytes())
    fisso, banco = [], []
    for a, dati in parti:
        if not dati:
            continue
        (banco if 0x6000 <= a < 0xA000 else fisso).append((a, dati))
    if not banco:
        sys.exit('nessun segmento in $6000-$9FFF')
    for nome, p, e in (('thrmain.bin', fisso, exe), ('thrb6.bin', banco, 0)):
        Path(nome).write_bytes(decb(p, e))
        fine = max(a + len(d) for a, d in p)
        print('%s: $%04X-$%04X, %d byte' % (nome, min(a for a, _ in p), fine - 1, sum(len(d) for _, d in p)))


if __name__ == '__main__':
    main()
