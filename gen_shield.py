# anello dello scudo: 9 colonne x 13 righe (18 pixel x 26 linee), pen 3
import math
W, H = 9, 13
img = [[0] * 18 for _ in range(26)]
for y in range(26):
    for x in range(18):
        d = math.hypot((x + .5 - 9) / 9, (y + .5 - 13) / 13)
        if 0.80 <= d <= 1.0: img[y][x] = 1
cols = []
for c in range(W):
    cols += [(3 * 16 if img[l][2 * c] else 0) | (3 if img[l][2 * c + 1] else 0) for l in range(26)]
out = ['* generato da gen_shield.py - non modificare\n', 'SHIELDSPR\n']
out += ['        FCB     %s\n' % ','.join('$%02X' % v for v in cols[i:i + 13]) for i in range(0, len(cols), 13)]
open('thrust_shield.inc', 'w').write(''.join(out))
for r in img: print(''.join('#' if v else '.' for v in r))
