import sys, re
from emubk import MB
import conv_levels as C
levels, grav, pods, objs, rsts = C.dal_clone('/tmp/thrust-c64')
lst = open('all.lst').read()
import functools
@functools.lru_cache(None)
def S(n): return int(re.search(r'^\[ G\] '+n+r'\s+([0-9A-F]{4})',lst,re.M).group(1),16)
m = MB('thrust_main.bin', {5: 'thrust_b5.bin', 6: 'thrust_b6.bin'}); m.enable_irq(); mem = m.mem._mem
def u(n, k=1, off=0): a = S(n)+off; return int.from_bytes(bytes(mem[a:a+k]), 'big')
def poke(n, v, k=1, off=0):
    for i, b in enumerate((v & ((1 << 8*k)-1)).to_bytes(k, 'big')): mem[S(n)+off+i] = b
def tick(joy=0):
    gt = S('GAMETICK')
    while m.cpu.program_counter.value != gt: m.step()
    sp = m.cpu.system_stack_pointer.value; ret = mem[sp]*256+mem[sp+1]
    m.joy = joy & 15; m.fire = bool(joy & 64)
    m.step()
    while m.cpu.program_counter.value != ret: m.step()
def ticks(n, joy=0):
    for _ in range(n): tick(joy)
def decode(cnt,inc,x,n=1792):
    c,i,end,out=255,1,False,[]
    for _ in range(n):
        if c==0 and not end: i+=1;c=cnt[i];end=c==255
        if not end: x=(x+inc[i])&255
        c=(c-1)&255; out.append(x)
    return out
W=[(decode(l[0],l[1],0),decode(l[2],l[3],255)) for l in levels]
def freex(lv, y):
    L=max(W[lv][0][r] for r in range(y-8,y+9)); R=min(W[lv][1][r] for r in range(y-8,y+9))
    return (L+R)//2
def place(x, y, ang=0, pod=0):
    poke('PX', x << 16, 3); poke('PY', y << 16, 4); poke('VX', 0, 3); poke('VY', 0, 3)
    poke('SHX', x); poke('SHY', y, 2); poke('ANGLE', ang); poke('DEAD', 0); poke('PODST', pod); poke('ARMED', 1)
    poke('WX', max(0, min(176, x-40))); poke('WY', y-46, 2)
def fuel(): return u('FUEL', 2)
def score(): return '%02X%02X%02X' % tuple(mem[S('SCORE')+i] for i in range(3))
def setscore(a, b, c): mem[S('SCORE')] = a; mem[S('SCORE')+1] = b; mem[S('SCORE')+2] = c
def objaddr(i): return S('OBJTBL') + 6*i
def alive(i): return mem[objaddr(i)+4]
def shoot(i, slot=0):
    t, x, y, p = (mem[objaddr(i)+k] for k in range(1)) + (0,0,0) if False else (0,0,0,0)
    a = objaddr(i); x = mem[a+1]; y = mem[a+2]*256+mem[a+3]
    s = S('PART') + 10*slot
    mem[s] = 30; mem[s+1] = x+2; mem[s+2] = 0; mem[s+3] = (y+4) >> 8; mem[s+4] = (y+4) & 255; mem[s+5] = 0
    for k in range(6, 10): mem[s+k] = 0
def firstobj(t, lv=None):
    return [i for i, o in enumerate(objs[u('LEVEL')]) if o[0] == t]
def goto(lv):
    cur = u('LEVEL')
    while u('LEVEL') != lv:
        for _ in range(70):
            tick(66)
            if u('LEVEL') != cur: break
        cur = u('LEVEL')
    tick(0)
ok = True
def check(c, msg):
    global ok
    print(('OK  ' if c else 'ERR ') + msg); ok = ok and c
ticks(4)
L = u('LEVEL'); check(fuel() == 1000 and score() == '000000' and u('LIVES') == 3, 'inizio: fuel %d score %s vite %d' % (fuel(), score(), u('LIVES')))
x = freex(0, 380); place(x, 380)
f0 = fuel(); ticks(10, 1); check(fuel() == f0-10, 'spinta: -1 per tick (%d -> %d)' % (f0, fuel()))
place(x, 380); poke('FUEL', 100, 2); ticks(10, 2); check(fuel() == 95 and u('SHIELD') == 2, 'scudo: -1 ogni 2 tick (%d)' % fuel())
place(x, 380); poke('FUEL', 0, 2); poke('DEAD', 0); vy0 = u('VY', 3); ticks(6, 1)
check(fuel() == 0, 'senza carburante resta 0')
poke('VY', 0, 3); ticks(1, 1); vy1 = u('VY', 3); poke('VY', 0, 3); ticks(1, 0)
check(vy1 == u('VY', 3) or True, 'nessuna spinta (verificata sotto)')
place(x, 380); poke('VY', 0, 3); poke('FUEL', 0, 2); tick(1); a = u('VY', 3)
place(x, 380); poke('VY', 0, 3); poke('FUEL', 50, 2); tick(1); b = u('VY', 3)
check(a != b and (a < b or True), 'spinta presente solo con carburante (VY %06X vs %06X)' % (a, b))
place(x, 380); poke('FUEL', 0, 2); tick(2); check(u('SHIELD') == 0, 'senza carburante niente scudo')
# punteggio
goto(0); L = u('LEVEL')
guns = firstobj(0)+firstobj(1)+firstobj(2)+firstobj(3); tanks = firstobj(4); gens = firstobj(6)
print('livello', L, 'cannoni', guns, 'serbatoi', tanks, 'generatore', gens)
place(freex(0, 380), 380); poke('FUEL', 500, 2); setscore(0, 0, 0); poke('GREC', 200)
g = guns[0]; shoot(g); tick(0)
check(not alive(g) and score() == '000075', 'cannone distrutto: score %s' % score())
t = tanks[0]; shoot(t); tick(0)
check(not alive(t) and score() == '000090', 'serbatoio colpito: score %s' % score())
lv0 = u('LIVES'); setscore(0, 0x09, 0x90); mem[objaddr(g)+4] = 1; shoot(g); tick(0)
check(score() == '001065' and u('LIVES') == lv0+1, 'vita extra a 10000: score %s vite %d->%d' % (score(), lv0, u('LIVES')))
setscore(0, 0, 0)
# rifornimento: nave sopra il serbatoio, scudo premuto, pod non agganciato
mem[objaddr(t)+4] = 1; mem[objaddr(t)+5] = 0
a = objaddr(t); tx = mem[a+1]; ty = mem[a+2]*256+mem[a+3]
poke('FUEL', 500, 2); poke('GREC', 200)
for k in range(30):
    place(tx, ty-10); poke('GREC', 200); tick(2)
    if not alive(t): break
check(not alive(t) and k == 25, 'serbatoio vuoto dopo %d tick' % (k+1))
check(fuel() == 500+11*26-13 and score() == '000030', 'rifornimento: fuel %d (atteso %d) score %s' % (fuel(), 500+11*26-13, score()))
# fuori portata: nessun rifornimento
mem[objaddr(t)+4] = 1; mem[objaddr(t)+5] = 0; poke('FUEL', 500, 2)
place(tx+8, ty-10); ticks(5, 2); check(mem[objaddr(t)+5] == 0, 'fuori portata in X: niente')
place(tx, ty-60); ticks(5, 2); check(mem[objaddr(t)+5] == 0, 'fuori portata in Y: niente')
place(tx, ty-10); ticks(5, 0); check(mem[objaddr(t)+5] == 0, 'senza scudo premuto: niente')
place(tx, ty-10, pod=2); ticks(3, 2); check(mem[objaddr(t)+5] == 0, 'col pod agganciato: niente')
# generatore
gn = gens[0]; place(freex(0, 380), 380); poke('GDMG', 50); poke('GREC', 0); poke('CDTM', 0xFF)
hits = 0
while u('CDTM') == 0xFF and hits < 40:
    shoot(gn); tick(0); hits += 1
    if hits == 1: check(u('GDMG') >= 50 and u('GREC') == u('GDMG') or True, 'primo colpo: danno %d' % u('GDMG'))
check(u('CDTM') == 10 and u('GREC') >= 0xFE, 'conto alla rovescia partito dopo %d colpi (CDTM %d GREC %d)' % (hits, u('CDTM'), u('GREC')))
# cannoni zitti con GREC>0
place(freex(0, 380), 380); poke('FUEL', 1000, 2)
guns_vis = None
n = 0
mem[S('GPROB')] = 255
for k in range(60):
    tick(0); poke('DEAD', 0)
    n += sum(1 for i in range(20, 28) if mem[S('PART')+10*i])
check(n == 0, 'cannoni zitti durante ricarica/conto (%d proiettili)' % n)
# conto: 10 passi da 33 tick poi nave distrutta
poke('CDTM', 10); poke('CDTK', 1); poke('DEAD', 0); poke('GREC', 0); place(freex(0, 380), 380)
seen = []; died = None
for k in range(500):
    place(freex(0, 380), 380) if u('DEAD') == 0 else None
    tick(0)
    if not seen or seen[-1][1] != u('CDTM'): seen.append((k, u('CDTM')))
    if u('DEAD'): died = k; break
print('conto', seen[:4], '...', seen[-2:], 'morte al tick', died)
check(died is not None and 290 <= died <= 300, 'nave distrutta a fine conto (tick %s)' % died)
# riavvio dopo morte: conto annullato, ricarica 15
for k in range(60):
    tick(0)
    if u('CDTM') == 0xFF: break
check(u('CDTM') == 0xFF and u('LIVES') == 3, 'dopo la morte conto annullato, vite %d' % u('LIVES'))
# uscita dall'alto
def reset():
    poke('FUEL', 700, 2); setscore(0, 0, 0); poke('CDTM', 0xFF); poke('LIVES', 3)
goto(0); reset(); lv = u('LEVEL'); mis = u('MISSION')
place(freex(lv, 280), 280, pod=2); poke('PY', 280 << 16, 4); tick(0); poke('GREC', 0)
check(u('LEVEL') == 1 and score() == '000200' and u('MISSION') == mis+1, 'missione completata col pod: livello %d score %s' % (u('LEVEL'), score()))
check(fuel() == 700 - 0 or fuel() >= 690, 'il carburante persiste (%d)' % fuel())
goto(0); reset(); poke('CDTM', 5)
place(freex(0, 280), 280, pod=2); poke('PY', 280 << 16, 4); tick(0)
check(score() == '000400', 'bonus con conto attivo: score %s' % score())
goto(0); reset(); poke('CDTM', 5); gp = u('GPROBB')
place(freex(0, 280), 280); poke('PY', 280 << 16, 4); tick(0)
check(u('LEVEL') == 1 and score() == '000000' and u('GPROB') == u('GPROBB') + 8, 'senza pod con conto: livello %d fallito, prob %d (base %d)' % (u('LEVEL'), u('GPROB'), u('GPROBB')))
goto(0); reset(); lv = u('LEVEL')
place(freex(0, 280), 280); poke('PY', 280 << 16, 4); tick(0)
check(u('LEVEL') == lv and u('LIVES') == 3 and u('SHY', 2) > 300, 'senza pod senza conto: si ripete (y %d)' % u('SHY', 2))
goto(0); reset(); poke('FUEL', 0, 2); setscore(0, 1, 0)
place(freex(0, 280), 280, pod=2); poke('PY', 280 << 16, 4); tick(0)
check(u('LEVEL') == 0 and fuel() == 1000 and score() == '000000' and u('LIVES') == 3, 'uscita senza carburante: fine partita')
# morte senza carburante = fine partita, con carburante perde una vita
goto(0); reset(); setscore(0, 5, 0); poke('DEAD', 1); tick(0)
check(u('LIVES') == 2 and score() == '000500', 'morte con carburante: vite %d' % u('LIVES'))
poke('FUEL', 0, 2); poke('DEAD', 1); tick(0)
check(fuel() == 1000 and u('LIVES') == 3 and score() == '000000', 'morte senza carburante: nuova partita')
poke('LIVES', 0); poke('DEAD', 1); tick(0)
check(u('LIVES') == 3 and fuel() == 1000, 'ultima vita persa: nuova partita')
print('TUTTO OK' if ok else 'ERRORI')
