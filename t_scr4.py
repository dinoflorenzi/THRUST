import sys, re, random, collections
from emubk import MB
import conv_levels as C, gen_ship as G, gen_pod as P, gen_obj as O
import os, runpy
if os.environ.get('SPR_ORIG'):
    os.environ['SPR_PATCH_ONLY']='1'
    try: runpy.run_path('conv_sprites_m5.py', run_name='x') if False else exec(open('conv_sprites_m5.py').read().replace("sys.argv[1] if len(sys.argv) > 1 else 'thrust-c64'", "os.environ['SPR_ORIG']"))
    except SystemExit: pass
clone = sys.argv[1]=='clone'
levels,grav,pods,objs,rsts = C.dal_clone('/tmp/thrust-c64') if clone else C.prova()
spr=G.main(); ball,base,phit,*_=P.main()
OG={t:O.dati(i) for t,i in O.oggetti().items()}
def decode(cnt,inc,x,n=1792):
    c,i,end,out=255,1,False,[]
    for _ in range(n):
        if c==0 and not end: i+=1;c=cnt[i];end=c==255
        if not end: x=(x+inc[i])&255
        c=(c-1)&255; out.append(x)
    return out
W=[(decode(l[0],l[1],0),decode(l[2],l[3],255)) for l in levels]
lst=open('all.lst').read()
import functools
@functools.lru_cache(None)
def S(n): return int(re.search(r'^\[ G\] '+n+r'\s+([0-9A-F]{4})',lst,re.M).group(1),16)
m=MB('thrust_main.bin',{5:'thrust_b5.bin',6:'thrust_b6.bin'}); m.enable_irq(); mem=m.mem._mem
def u(n,k=1,off=0,signed=False):
    a=S(n)+off; return int.from_bytes(bytes(mem[a:a+k]),'big',signed=signed)
def poke(n,v,k=1,off=0):
    a=S(n)+off
    for i,b in enumerate((v&((1<<(8*k))-1)).to_bytes(k,'big')): mem[a+i]=b
def wall(lv,x,y):
    L,R=W[lv][0][y],W[lv][1][y]
    if y>=256: L,R=mem[0x2200+y-256],mem[0x2800+y-256]
    return L>=R or x<L or (R!=255 and x>R)
def alive(i): return mem[S('OBJTBL')+6*i+4]
def parts():
    out=[]
    for i in range(28):
        b=mem[S('PART')+10*i:S('PART')+10*i+10]
        if b[0]: out.append((i,b[1],b[2],b[3]*256+b[4]))
    return out
def expected():
    lv,wx,wy=u('LEVEL'),u('WX'),u('WY',2); sx,sy,px,py=u('SHX'),u('SHY',2),u('PODX'),u('PODY',2)
    st,dead,ang=u('PODST'),u('DEAD'),u('ANGLE'); stx,sty=u('STANDX'),u('STANDY',2)
    img=[[0x11 if ly%2==0 and wall(lv,c+wx,wy+ly//2) else 0 for c in range(80)] for ly in range(184)]
    def blit(data,w,h,c0,r0):
        for k in range(w):
            for l in range(2*h):
                c,ly=c0+k,2*r0+l; v=data[k*2*h+l]
                if v and 0<=c<80 and 0<=ly<184: img[ly][c]=v
    for i,(t,x,y,p) in enumerate(objs[lv]):
        if t!=5 and alive(i): w,h,d,_=OG[t]; blit(d,w,h,x-wx,y-wy)
    blit(base,5,4,stx-wx,sty+5-wy)
    if st and not dead:
        x0=(sx-wx)*16; x1=(px-wx)*16; y0=(sy-wy)*32; y1=(py-wy)*32
        dx=(x1-x0)>>4; dy=(y1-y0)>>4
        for i in range(1,16):
            x0+=dx; y0+=dy
            if st!=2 and not i&1: continue
            c,l=x0>>4,y0>>4
            if 0<=c<80 and 0<=l<184: img[l][c]=0x33
    if st!=2 or not dead: blit(ball,3,6,px-1-wx,py-3-wy)
    if not dead: blit(spr[ang],5,8,sx-2-wx,sy-4-wy)
    if u('SHIELD') and not dead: blit(SHD,9,13,sx-4-wx,sy-6-wy)
    for i,x,xf,y in parts():
        c,r=x-wx,y-wy
        if 0<=c<80 and 0<=r<92 and not wall(lv,x,y):
            v=(0x40 if i<4 or i>=20 else 0x20); v=v>>4 if xf>=128 else v
            img[2*r][c]=img[2*r+1][c]=v
    return img
import re as _re
SHD=[int(v,16) for v in _re.findall(r'\$([0-9A-F]{2})',open('thrust_shield.inc').read())]
errs=[]; stats=collections.Counter(); costs=[]
PE,HUD,GT=S('PERASE'),S('HUD'),S('GAMETICK'); MAIN=S('MAIN')
def frame(joy=0,tag=''):
    poke('LIVES',9)
    m.joy=joy&15; m.fire=bool(joy&64); t0=None
    while True:
        pc=m.cpu.program_counter.value
        if pc==PE: t0=m.t
        if pc==HUD and t0 is not None: break
        m.step()
    costs.append(m.t-t0)
    img=expected(); b=m.bank[2+u('BACK')]; bad=[]
    for ly in range(184):
        o=(16+ly)*40
        for c in range(80):
            g=b[(0x2000,0)[c&1]+o+c//2]
            if g!=img[ly][c]: bad.append((c,ly,g,img[ly][c]))
    stats['frames']+=1
    if bad: errs.append((tag,u('LEVEL'),len(bad),bad[:4]))
    m.step()
def goto_level(lv):
    while u('LEVEL')!=lv:
        cur=u('LEVEL')
        for _ in range(200):
            frame(2|64,'cambio')
            if u('LEVEL')!=cur: break
        frame(0)
def place(x,y,ang):
    poke('PX',x<<16,3); poke('PY',y<<16,4); poke('VX',0,3); poke('VY',0,3); poke('ARMED',0)
    poke('SHX',x); poke('SHY',y,2); poke('ANGLE',ang); poke('DEAD',0); poke('PODST',0)
    poke('PODX',u('STANDX')+2); poke('PODY',u('STANDY',2)+2,2)
    poke('WX',max(0,min(176,x-40))); poke('WY',y-46,2)
def shot(lv,i):
    """cerca una posizione in aria da cui colpire l'oggetto i"""
    t,x,y,p=objs[lv][i]; w,h=OG[t][:2]
    for ang,dx,dy in ((0,w//2,h+14),(16,w//2,-14),(8,-14,h//2),(24,w+14,h//2),(0,w//2,h+9),(16,w//2,-9)):
        sx,sy=x+dx,y+dy
        if not (12<=sx<244): continue
        line=[(sx+(x+w//2-sx)*k//12, sy+(y+h//2-sy)*k//12) for k in range(0,9)]
        free=all(not wall(lv,a,b) for a,b in line) and all(not wall(lv,sx+a,sy+b) for a in range(-3,4) for b in range(-5,5))
        if free: return sx,sy,ang
random.seed(int(sys.argv[2]) if len(sys.argv)>2 else 1)
for _ in range(4): frame()
which=range(len(levels)) if len(sys.argv)<4 else [int(a) for a in sys.argv[3:]]
for lv in which:
    goto_level(lv); frame()
    tried=hit=nopos=0; fail=[]
    for i,(t,x,y,p) in enumerate(objs[lv]):
        if t>4 or not alive(i): continue
        pos=shot(lv,i)
        if not pos: nopos+=1; continue
        place(*pos); frame(0,'posa'); frame(0,'posa'); frame(0,'posa')
        if u('DEAD'): nopos+=1; continue
        tried+=1
        for k in range(40):
            frame(64 if k%8<2 else 0,'tiro')
            if not alive(i): break
        if alive(i): fail.append((i,t,pos))
        else:
            hit+=1
            for k in range(14): frame(0,'detriti')
    # urto con un oggetto ancora vivo
    crash=None
    for i,(t,x,y,p) in enumerate(objs[lv]):
        if t!=5 and alive(i):
            place(x+OG[t][0]//2,y+OG[t][1]//2,0)
            for k in range(6):
                frame(8,'urto')
                if u('ARMED')==0: frame(1,'urto')
                if u('DEAD'): break
            crash=bool(u('DEAD')); break
    for k in range(50): frame(0,'dopo')
    if lv in (3,4,5):
        yy={3:617,4:836,5:880}[lv]-14
        xs=[x for x in range(20,230) if not any(wall(lv,x+a,yy+b) for a in range(-4,5) for b in range(-6,6))]
        poke('DOORA',163)
        for k in range(200):
            if k%6==0: place(xs[len(xs)//2],yy,0); poke('FUEL',1000,2)
            frame(0,'porta')
        print('  porta L%d: 200 frame con tabella viva, ok'%lv)
    # volo casuale con spari
    cur=[1,0]
    for k in range(240):
        if cur[1]<=0: cur[:]=[random.choice([1,1,5,9,4,8,0,1,2,3,6,10,2,2])|random.choice([0,64]),random.randint(2,8)]
        cur[1]-=1
        if k%4==0:
            sl=20+(k//4)%8; a=S('PART')+10*sl; ang=random.randrange(32)
            sx,sy=u('SHX'),u('SHY',2); bv=S('BVEL')+4*ang
            mem[a]=30; mem[a+1]=(sx+random.randint(-9,9))&255; mem[a+2]=random.randrange(256)
            yy=sy+random.randint(-12,12); mem[a+3]=yy>>8; mem[a+4]=yy&255; mem[a+5]=0
            for j in range(4): mem[a+6+j]=mem[bv+j]
        frame(cur[0] if k%5 else cur[0]&~64,'volo')
    print('livello',lv+1,'bersagli',tried,'colpiti',hit,'senza posizione',nopos,'mancati',fail,'urto',crash,'errori',len(errs),flush=True)
c=sorted(costs)
print('quadri',stats['frames'],'errati',len(errs),'cicli disegno mediana',c[len(c)//2],'95%',c[int(len(c)*.95)],'max',c[-1])
for e in errs[:12]: print(e)
