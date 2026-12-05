#!/usr/bin/env python3
"""Converte gli sprite ORIGINALI di Thrust (sprites.asm del tuo clone) nei file
thrust_ship_fix.inc, thrust_pod_fix.inc, thrust_obj_fix.inc (stesse misure e
stessi nomi di quelli forniti: collisioni e codice non cambiano).
Uso:  python3 conv_sprites_m5.py [cartella del clone o di src]   (default ./thrust-c64)
Come per i livelli, i dati convertiti restano sul tuo disco: non vanno ridistribuiti.
Ogni pixel C64 (320 di larghezza) diventa mezzo pixel BM16: coppie di colonne in OR,
le righe restano 1:1, quindi le linee da 1 pixel restano da 1 pixel."""
import re, sys, os
from pathlib import Path

PATCH_ONLY = bool(os.environ.get('SPR_PATCH_ONLY'))
root = Path(sys.argv[1] if len(sys.argv) > 1 else 'thrust-c64')
src = root / 'src' / 'sprites.asm' if (root / 'src' / 'sprites.asm').exists() else root / 'sprites.asm'
t = src.read_text()
sp = re.split(r'// sprite \$([0-9a-fA-F]{2})\n', t)
D = {}
for i in range(1, len(sp), 2):
    rows = re.findall(r'\.byte ((?:%[01]{8},?){3})', sp[i + 1])
    D[int(sp[i], 16)] = [[int(c) for c in ''.join(r.replace('%', '').split(','))] for r in rows]
assert len(D) == 52, len(D)


def ink(k, c0, c1, r0, r1):
    """True se lo sprite k ha pixel fuori dalla finestra [c0,c1) x [r0,r1)"""
    for y, r in enumerate(D[k]):
        for x, v in enumerate(r):
            if v and not (c0 <= x < c1 and r0 <= y < r1):
                return True
    return False


def prendi(ks, c0, ncols, r0, nrows, col, W, H, alto='top'):
    """OR degli sprite ks, finestra ncols x nrows, mezza larghezza, colore col -> H x W"""
    w = ncols // 2
    if r0 is None:    # primo rigo con pixel
        r0 = min(y for k in ks for y, r in enumerate(D[k]) if any(r))
    out = [[0] * W for _ in range(H)]
    off = 0 if alto == 'top' else H - nrows
    for y in range(nrows):
        for x in range(w):
            v = 0
            for k in ks:
                for dx in (0, 1):
                    xx = c0 + 2 * x + dx
                    v |= D[k][r0 + y][xx] if r0 + y < len(D[k]) else 0
            if v and x < W and off + y < H:
                out[off + y][x] = col
    return out


import gen_ship, gen_pod, gen_obj

# --- nave: 10 pixel x 16 linee. Lo sprite originale e' 21x21 con perno in (10,10):
# colonne a coppie (finestra di 20, spostata di 1 se serve), righe 21 -> 16 con OR
def disegna(ang):
    a = round(ang * 16 / 3.141592653589793) % 32
    xs = [x for r in D[a] for x, v in enumerate(r) if v]
    c0 = 0 if min(xs) < 1 else 1
    assert max(xs) < c0 + 20, (a, c0)
    img = []
    for i in range(16):
        y0, y1 = i * 21 // 16, max((i + 1) * 21 // 16, i * 21 // 16 + 1)
        img.append([any(D[a][y][c0 + 2 * x + dx] for y in range(y0, y1) for dx in (0, 1)) for x in range(10)])
    return img
gen_ship.disegna = disegna
if not PATCH_ONLY: gen_ship.main()

# --- pod: sfera 6x10 (tolta la riga centrale), piedistallo 10x6 scalato
def sfera():
    # contenuto: colonne 5-15, righe 5-15 (11 x 11): in 12 linee, appoggiata in basso sul piedistallo
    return prendi([0x21], 4, 12, 5, 11, 3, 6, 12, 'bottom')
def piede():
    # $29: colonne 5-13, righe 12-19 (9 x 8) -> 10 pixel x 8 linee, centrata
    g = prendi([0x29], 4, 12, 12, 8, 3, 6, 8)
    return [[0] * 2 + r + [0] * 2 for r in g]
gen_pod.sfera, gen_pod.piede = sfera, piede
if not PATCH_ONLY: gen_pod.main()

# --- oggetti (stesse misure di prima)
def oggetti():
    G = 3
    gun = lambda k: prendi([k], 0, 20, None, 14, G, 10, 16)
    return {0: gun(0x22), 1: gun(0x23), 2: gun(0x24), 3: gun(0x25),   # fotogramma originale = $22 + tipo
            4: prendi([0x2E], 0, 16, None, 14, G, 8, 20),
            6: prendi([0x2A, 0x2B], 0, 20, None, 17, G, 10, 20),
            7: prendi([0x2C], 0, 8, None, 14, G, 4, 16),     # $25 + tipo
            8: prendi([0x2D], 0, 8, None, 14, G, 4, 16)}
gen_obj.oggetti = oggetti
if not PATCH_ONLY: gen_obj.main()


if PATCH_ONLY: raise SystemExit  # usato dai test

def togli(testo, nomi):
    out, skip = [], False
    for r in testo.split('\n'):
        if r and not r.startswith((' ', '*')):
            skip = r.strip() in nomi
        if not skip: out.append(r)
    return '\n'.join(out)

sh = Path('thrust_ship.inc').read_text()
a = sh.index('SHIPHIT\n'); b = sh.index('THRTAB\n')
Path('thrust_ship_hit.inc').write_text("* sagome d'urto della nave (da conv_sprites_m5.py)\n" + sh[a:b])
for f, nomi in (('ship', {'SHIPHIT', 'THRTAB'}), ('pod', {'PODHIT', 'FULLTAB', 'SINTAB'}), ('obj', {'BVEL'})):
    s = Path('thrust_%s.inc' % f).read_text()
    Path('thrust_%s_fix.inc' % f).write_text(togli(s, nomi))
print('sprite originali convertiti: thrust_ship_fix.inc thrust_pod_fix.inc thrust_obj_fix.inc')
