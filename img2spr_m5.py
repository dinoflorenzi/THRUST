#!/usr/bin/env python3
"""Sprite da immagini PNG -> thrust_ship_fix.inc, thrust_pod_fix.inc, thrust_obj_fix.inc, thrust_ship_hit.inc
(stessi nomi e simboli di quelli forniti: il codice non cambia).

  python3 img2spr_m5.py --esporta CARTELLA [--zoom N] [--clone thrust-c64]   scrive i PNG di tutti gli sprite
  python3 img2spr_m5.py --importa CARTELLA [--zoom N] [--c64] [--clone ...]   legge i PNG e genera i file .inc

Un file PNG per sprite, 1 pixel PNG = 1 pixel BM16 (zoom 1), nero = vuoto:
  ship_00.png ... ship_31.png   nave, 32 angoli (00 = su, 08 = destra, 16 = giu', 24 = sinistra)   10 x 16
  pod.png sfera 6 x 12      base.png piedistallo 10 x 8
  gun0.png ... gun3.png cannoni 10 x 16    tank.png serbatoio 8 x 20    generator.png generatore 10 x 20
  sw7.png sw8.png interruttori 4 x 16
Colori: rosso = 2, verde = 3, bianco = 4 (si usa il colore piu' vicino; la nave e' sempre del colore di gen_ship).
Immagini piu' piccole della misura vengono messe in alto a sinistra; piu' grandi: errore.
--zoom N: ogni pixel dello sprite e' un blocco N x N nel PNG (comodo per disegnare/ingrandire).
--c64: il PNG e' a risoluzione C64 (320 di larghezza, es. ritagli dallo schermo dell'originale): si dimezza
        la larghezza mettendo in OR le coppie di colonne.
I PNG mancanti vengono presi dagli sprite propri, oppure da quelli convertiti da sprites.asm con --clone.
Il disegno dei PNG degli sprite originali resta sul tuo disco: non ridistribuirli."""
import argparse, math, os, sys
from pathlib import Path
from PIL import Image

PAL = {2: (255, 0, 0), 3: (0, 255, 0), 4: (255, 255, 255)}
SIZES = {'pod': (6, 12), 'base': (10, 8), 'tank': (8, 20), 'generator': (10, 20), 'sw7': (4, 16), 'sw8': (4, 16)}
for i in range(4): SIZES['gun%d' % i] = (10, 16)
for i in range(32): SIZES['ship_%02d' % i] = (10, 16)
GUNS = {'gun0': 0, 'gun1': 1, 'gun2': 2, 'gun3': 3, 'tank': 4, 'generator': 6, 'sw7': 7, 'sw8': 8}


def propri():
    import gen_ship, gen_pod, gen_obj
    d = {'ship_%02d' % a: [[4 if v else 0 for v in r] for r in gen_ship.disegna(a * math.pi / 16)] for a in range(32)}
    d['pod'], d['base'] = gen_pod.sfera(), gen_pod.piede()
    o = gen_obj.oggetti()
    for n, t in GUNS.items(): d[n] = [list(r) for r in o[t]]
    return d


def da_clone(clone):
    old = sys.argv
    os.environ['SPR_PATCH_ONLY'] = '1'
    sys.argv = ['x', clone]
    ns = {'__name__': 'x', 'sys': sys, 'os': os}
    try:
        exec(open(Path(__file__).with_name('conv_sprites_m5.py')).read(), ns)
    except SystemExit:
        pass
    finally:
        sys.argv = old
    d = {'ship_%02d' % a: [[4 if v else 0 for v in r] for r in ns['disegna'](a * math.pi / 16)] for a in range(32)}
    d['pod'], d['base'] = ns['sfera'](), ns['piede']()
    o = ns['oggetti']()
    for n, t in GUNS.items(): d[n] = [list(r) for r in o[t]]
    return d


def cidx(p):
    if max(p[:3]) < 64: return 0
    return min(PAL, key=lambda k: sum((a - b) ** 2 for a, b in zip(PAL[k], p[:3])))


def scrivi_png(cart, nome, g, zoom):
    h, w = len(g), len(g[0])
    im = Image.new('RGB', (w * zoom, h * zoom))
    for y in range(h):
        for x in range(w):
            if g[y][x]:
                for j in range(zoom):
                    for i in range(zoom): im.putpixel((x * zoom + i, y * zoom + j), PAL.get(g[y][x], (255, 255, 255)))
    im.save(cart / (nome + '.png'))


def leggi_png(p, nome, zoom, c64):
    im = Image.open(p).convert('RGB')
    W, H = im.size
    if W % zoom or H % zoom: sys.exit('%s: dimensioni %dx%d non multiple di zoom %d' % (p.name, W, H, zoom))
    w, h = W // zoom, H // zoom
    g = [[cidx(im.getpixel((x * zoom + zoom // 2, y * zoom + zoom // 2))) for x in range(w)] for y in range(h)]
    if c64:
        g = [[(r[2 * x] or (r[2 * x + 1] if 2 * x + 1 < w else 0)) for x in range((w + 1) // 2)] for r in g]
    tw, th = SIZES[nome]
    if len(g[0]) > tw or len(g) > th:
        sys.exit('%s: %dx%d pixel dopo la conversione, il massimo e\' %dx%d' % (p.name, len(g[0]), len(g), tw, th))
    return [r + [0] * (tw - len(r)) for r in g] + [[0] * tw for _ in range(th - len(g))]


def togli(testo, nomi):
    out, skip = [], False
    for r in testo.split('\n'):
        if r and not r.startswith((' ', '*')): skip = r.strip() in nomi
        if not skip: out.append(r)
    return '\n'.join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--esporta'); ap.add_argument('--importa'); ap.add_argument('--zoom', type=int, default=1)
    ap.add_argument('--c64', action='store_true'); ap.add_argument('--clone')
    a = ap.parse_args()
    if bool(a.esporta) == bool(a.importa): ap.error('serve --esporta oppure --importa')
    d = da_clone(a.clone) if a.clone else propri()
    if a.esporta:
        cart = Path(a.esporta); cart.mkdir(parents=True, exist_ok=True)
        for n, g in d.items(): scrivi_png(cart, n, g, a.zoom)
        print('%d PNG in %s (zoom %d)' % (len(d), cart, a.zoom)); return
    cart = Path(a.importa); usati = []
    for n in SIZES:
        p = cart / (n + '.png')
        if p.exists(): d[n] = leggi_png(p, n, a.zoom, a.c64); usati.append(n)
    import gen_ship, gen_pod, gen_obj
    gen_ship.disegna = lambda ang: [[bool(v) for v in r] for r in d['ship_%02d' % (round(ang * 16 / math.pi) % 32)]]
    gen_pod.sfera, gen_pod.piede = (lambda: d['pod']), (lambda: d['base'])
    gen_obj.oggetti = lambda: {t: d[n] for n, t in GUNS.items()}
    gen_ship.main(); gen_pod.main(); gen_obj.main()
    sh = Path('thrust_ship.inc').read_text()
    i, j = sh.index('SHIPHIT\n'), sh.index('THRTAB\n')
    Path('thrust_ship_hit.inc').write_text("* sagome d'urto della nave (da img2spr_m5.py)\n" + sh[i:j])
    for f, nomi in (('ship', {'SHIPHIT', 'THRTAB'}), ('pod', {'PODHIT', 'FULLTAB', 'SINTAB'}), ('obj', {'BVEL'})):
        Path('thrust_%s_fix.inc' % f).write_text(togli(Path('thrust_%s.inc' % f).read_text(), nomi))
    print('da PNG: %s' % (', '.join(usati) if usati else 'nessuno (tutto da %s)' % ('clone' if a.clone else 'sprite propri')))
    print('scritti thrust_ship_fix.inc thrust_pod_fix.inc thrust_obj_fix.inc thrust_ship_hit.inc')


if __name__ == '__main__':
    main()
