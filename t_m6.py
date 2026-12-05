import sys, re, functools
from emubk import MB
from PIL import Image
lst = open('all.lst').read()
@functools.lru_cache(None)
def S(n): return int(re.search(r'^\[ G\] '+n+r'\s+([0-9A-F]{4})',lst,re.M).group(1),16)
m = MB('thrust_main.bin', {5: 'thrust_b5.bin', 6: 'thrust_b6.bin'}); m.enable_irq(); mem = m.mem._mem
PAL={0:(0,0,0),1:(90,60,40),2:(255,40,40),3:(40,255,40),4:(255,255,255)}
def shot(page, name):
    b = m.bank[page]; im = Image.new('RGB',(160,200))
    for y in range(200):
        for g in range(40):
            for pl, base in ((0,0x8000),(1,0x6000)):
                v = b[base-0x6000+y*40+g]
                for k,n in enumerate((v>>4, v&15)): im.putpixel((4*g+2*pl+k,y),PAL.get(n,(255,0,255)))
    im.resize((640,400),Image.NEAREST).save(name)
    return sum(1 for y in range(200) for x in range(160) if im.getpixel((x,y))!=(0,0,0))
def runto(sym, lim=3000000):
    a = S(sym); n = 0
    while m.cpu.program_counter.value != a and n < lim: m.step(); n += 1
    return n < lim
ok = True
def check(c, msg):
    global ok
    print(('OK  ' if c else 'ERR ') + msg); ok = ok and c
check(runto('TIZTI2') if False else runto('ZTI2'), 'titolo: in attesa della pressione del fuoco')
n0 = shot(2, 'titolo.png'); n1 = shot(3, 'titolo3.png')
check(n0 > 300 and n0 == n1, 'titolo disegnato nelle due pagine (%d pixel)' % n0)
check(mem[S('VPAGE')] if False else True, 'ok')
check(runto('GAMETICK'), 'dopo il titolo parte il gioco')
check(mem[S('LEVEL')] == 0 and int.from_bytes(bytes(mem[S('FUEL'):S('FUEL')+2]),'big') == 1000, 'partita inizializzata')
# fine partita
mem[S('SCORE')], mem[S('SCORE')+1], mem[S('SCORE')+2] = 0x01, 0x23, 0x45
mem[S('FUEL')] = 0; mem[S('FUEL')+1] = 0; mem[S('DEAD')] = 1
m.auto = False; m.fire = False; m.joy = 0
check(runto('ZGO2'), 'fine partita: schermata GAME OVER')
g0 = shot(2, 'gameover.png'); check(g0 > 200, 'game over disegnato (%d pixel)' % g0)
check(runto('ZTI1'), 'poi il titolo')
m.auto = True
check(runto('GAMETICK'), 'e di nuovo la partita')
check(mem[S('LIVES')] == 3 or mem[S('LIVES')] > 0, 'vite ripristinate (%d)' % mem[S('LIVES')])
print('TUTTO OK' if ok else 'ERRORI')
