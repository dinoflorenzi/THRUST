import sys
from emu import M
class MB(M):
    """finestra $6000-$9FFF a banchi: _mem contiene sempre il banco mappato"""
    def __init__(s, main, files, fill=0xAA):
        super().__init__(main)
        m = s.mem
        for b in s.bank: b[:] = bytes([fill]) * 0x4000
        for n, f in files.items():
            d = open(f, 'rb').read(); i = 0
            while d[i] == 0:
                ln = d[i+1]*256+d[i+2]; a = d[i+3]*256+d[i+4]
                s.bank[n][a-0x6000:a-0x6000+ln] = d[i+5:i+5+ln]; i += 5+ln
        s.switch(7)
        def e5(c, pc, a, v):
            s.switch(v & 7); return v
        m.add_write_byte_middleware(e5, 0xa7e5)
    def switch(s, n):
        mm = s.mem._mem
        s.e5 = n
        mm[0x6000:0xA000] = type(mm)(mm.typecode, s.bank[n]) if hasattr(mm, 'typecode') else list(s.bank[n])
    def step(s):
        pc = s.cpu.program_counter.value
        if 0x6000 <= pc < 0xA000: assert s.e5 == 6, 'codice eseguito col banco %d, PC=%04x' % (s.e5, pc)
        super().step()
