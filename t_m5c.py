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
W7=[]
def wr(c,pc,a,v): W7.append(v); return v
m.mem.add_write_byte_middleware(wr,0xa7cd)
ticks(4)
def sg(): return (u('SNDCUR'),u('SNDREM'))
# riposo: nessuna scrittura
W7.clear(); ticks(3); check(len(W7)==0,'a riposo nessuna scrittura al DAC')
# effetto 5 diretto
poke('SNDREQ',5); W7.clear(); tick(0)
check(len(W7)>=96 and all(1<=v<=63 for v in W7[:-1]) and W7[-1]==0x20,'sparo: %d campioni, min %d max %d, finale %02X'%(len(W7),min(W7),max(W7),W7[-1]))
check(len(set(W7[:-1]))==2,'onda quadra a due livelli %s'%sorted(set(W7[:-1])))
check(sg()==(5,5),'dopo 1 tick: effetto 5, restano %s'%(sg(),))
n=0
while u('SNDREM'): tick(0); n+=1
check(n==5 and u('SNDCUR')==0,'finisce dopo 6 tick (altri %d)'%n)
W7.clear(); ticks(2); check(not W7,'silenzio dopo la fine')
# rumore
poke('SNDREQ',7); W7.clear(); tick(0)
check(len(set(W7[:-1]))>8 and all(1<=v<=63 for v in W7),'esplosione: rumore, %d livelli, %d..%d'%(len(set(W7[:-1])),min(W7),max(W7)))
# priorita'
poke('SNDREQ',1); tick(0); check(u('SNDCUR')==7,'spinta non interrompe esplosione')
poke('SNDREQ',9); tick(0); check(u('SNDCUR')==9,'morte interrompe esplosione')
while u('SNDREM'): tick(0)
# aggancio agli eventi (la richiesta viene suonata al tick successivo)
def clr():
    for n in ('SNDCUR','SNDREM','SNDREQ'): poke(n,0)
def seen(name,joy,n=3,setup=None):
    clr(); x=freex(0,380); place(x,380); poke('FIREPREV',0); poke('FUEL',1000,2)
    if setup: setup()
    got=set()
    for k in range(n):
        tick(joy); got.add(u('SNDCUR'))
    return got
check(1 in seen('spinta',1),'spinta -> effetto 1')
check(2 in seen('scudo',2),'scudo -> effetto 2')
check(5 in seen('sparo',64),'sparo -> effetto 5')
check(9 in seen('morte',0,3,lambda: poke('DEAD',40)),'morte nave -> effetto 9')
# esplosione + punteggio: cannone distrutto
gi=[i for i,o in enumerate(objs[u('LEVEL')]) if o[0]<4][0]
def killgun():
    shoot(gi); poke('PODST',0)
    mem[objaddr(gi)+4]=1
got=seen('cannone',0,3,killgun)
check(7 in got,'cannone distrutto -> esplosione 7 (%s)'%got)
# vita extra
def xl():
    setscore(0,0x99,0x90); poke('LIVES',3)
    mem[objaddr(gi)+4]=1; shoot(gi)
got=seen('vita extra',0,4,xl)
check(8 in got or u('LIVES')==4,'vita extra (vite %d, effetti %s)'%(u('LIVES'),got))
# conto alla rovescia
def cd(): poke('CDTM',5); poke('CDTK',1)
got=seen('conto',0,40,cd)
check(6 in got,'conto alla rovescia -> effetto 6 (%s)'%got)
# sparo nemico: cannoni con probabilita' alta
poke('GPROB',255); poke('GREC',0); poke('CDTM',255); poke('DEAD',0); clr()
for i in range(len(objs[u('LEVEL')])):
    if objs[u('LEVEL')][i][0]<4: mem[objaddr(i)+4]=1
x=freex(0,415); got=set()
for k in range(400):
    if k%40==0: place(x,415); poke('DEAD',0); poke('GREC',0)
    tick(0); got.add(u('SNDCUR'))
check(4 in got,'sparo nemico -> effetto 4 (%s)'%sorted(got))
print('TUTTO OK' if ok else 'ERRORI')
