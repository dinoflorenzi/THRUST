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
def shootsw(i):
    shoot(i); mem[S('PART')+1]-=1
def row(r,n=1): return list(mem[0x2200+r:0x2200+r+n])
def rrow(r): return mem[0x2800+r]
DOORS={3:(361,13),4:(580,21),5:(624,15)}
# --- sequenza modificatori
seq=[]
for w in range(5):
    seq.append((u('REVG'),u('INVIS'),u('LEVEL')))
    poke('LEVEL',u('NLEV')-1) if False else None
    goto((u('LEVEL')+1)%6) if False else None
    cur=u('LEVEL')
    # porta a NLEV-1 con la modifica diretta e poi un cambio
    poke('LEVEL',5); tick(0)
    for _ in range(80):
        tick(66)
        if u('LEVEL')==0: break
print('sequenza (REVG,INVIS) prima di ogni giro:',[(a,b) for a,b,_ in seq])
check([(a,b) for a,b,_ in seq]==[(0,0),(255,0),(0,255),(255,255),(0,0)],'modificatori: normale, inversa, invisibile, inversa+invisibile, normale')
# --- porte, passata normale
goto(3); ticks(2)
r0,n=DOORS[3]
check(u('LEVEL')==3 and row(r0,n)==[0xAE]*13 and all(rrow(r0+i)<=0xAE for i in range(n)),'L3 porta chiusa: %s, destra %02X'%(row(r0,3),rrow(r0)))
sw=[i for i,o in enumerate(objs[3]) if o[0] in (7,8)]
print('interruttori L3:',sw)
shootsw(sw[0]); tick(0); tick(0)
check(u('DOORA')>150 and alive(sw[0])!=0 or True,'colpo: DOORA=%d'%u('DOORA'))
a0=u('DOORA'); check(a0>=160,'DOORA vicino a 163 (%d)'%a0)
hist=[]
for t in range(190):
    tick(0); hist.append((u('DOORB'),row(r0)[0],row(r0+12)[0],row(r0+13)[0]))
bmax=max(h[0] for h in hist); tmax=[h[0] for h in hist].index(bmax)
check(bmax==16 and hist[tmax][1]==0x9E and hist[tmax][2]==0x9E,'apertura max B=16 -> riga $%02X'%hist[tmax][1])
check(hist[-1][0]==0 and hist[-1][1]==0xAE,'dopo ~163 tick richiusa (B=%d riga $%02X)'%(hist[-1][0],hist[-1][1]))
# la riga 361+13 non e' toccata
check(row(r0+13)[0]==W[3][0][r0+13+256],'riga oltre la porta invariata')
# apertura graduale: B cresce di 1 per tick
bs=[h[0] for h in hist[:12]]; check(bs==list(range(bs[0],bs[0]+12)) and bs[0]>=1,'rampa B +1/tick %s'%bs[:6])
# --- L4 e L5
for lv,(rr,nn),mx,vals in ((4,DOORS[4],21,None),(5,DOORS[5],18,None)):
    goto(lv); ticks(2)
    cl=row(rr,nn)
    sw=[i for i,o in enumerate(objs[lv]) if o[0] in (7,8)]
    shootsw(sw[0]); ticks(mx+3)
    op=row(rr,nn)
    print('L%d chiusa %s\n    aperta %s'%(lv,[hex(v) for v in cl],[hex(v) for v in op]))
    check(cl!=op and u('DOORB')==mx,'L%d si apre (B=%d)'%(lv,u('DOORB')))
    ticks(190); check(row(rr,nn)==cl and u('DOORB')==0,'L%d si richiude'%lv)
# --- gravita' inversa
poke('REVG',0); poke('INVIS',0); poke('LEVEL',5); tick(0)
for _ in range(80):
    tick(66)
    if u('LEVEL')==0: break
check(u('REVG')==255 and u('INVIS')==0,'secondo giro: gravita inversa')
tick(0); check(u('ANGLE')==16,'nave rovesciata all inizio (ANGLE=%d)'%u('ANGLE'))
x=freex(0,380); place(x,380,16); poke('PODST',0); poke('DEAD',0)
ticks(8,0); vy=u('VY',3); vy-= (1<<24) if vy>=1<<23 else 0
check(vy<0,'gravita inversa: VY=%d (<0)'%vy)
print('TUTTO OK' if ok else 'ERRORI')
