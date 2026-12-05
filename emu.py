import sys, logging
from cycles import cycles
logging.disable(logging.CRITICAL)
from MC6809.components.cpu6809 import CPU
from MC6809.components.memory import Memory
from MC6809.core.configs import BaseConfig

class Cfg(BaseConfig):
    RAM_START, RAM_END = 0, 0x7fff
    ROM_START, ROM_END = 0x8000, 0xffff
    def __init__(s):
        super().__init__({"verbosity": None, "trace": None})
        s.memory_byte_middlewares, s.memory_word_middlewares = {}, {}
        s.rom_cfg = []

class M:
    @property
    def joy(s): return s._joy
    @joy.setter
    def joy(s, v): s._joy = v; s.auto = False; s.nreads = 0
    def __init__(s, binfile):
        cfg = Cfg(); s.mem = Memory(cfg); s.cpu = CPU(s.mem, cfg); s.mem.cpu = s.cpu
        d = open(binfile, 'rb').read(); i = 0
        while d[i] == 0:
            n = d[i+1]*256+d[i+2]; a = d[i+3]*256+d[i+4]
            s.mem.load(a, d[i+5:i+5+n]); i += 5+n
        s.start = d[i+3]*256+d[i+4]
        s.bank = [bytearray(0x4000) for _ in range(8)]
        s.e5 = 7; s.dd = 0; s.next = 20000; s.flag = False; s.joy = 0; s.fire = False
        s.flips = []; s.t = 0; s.auto = True; s.tg = 0
        m = s.mem
        def wr(c, pc, a, v):
            s.bank[s.e5][a-0x6000] = v; s.mem._mem[a] = v; return v
        m.add_write_byte_middleware(wr, 0x6000, 0x9fff)
        def e5(c, pc, a, v): s.e5 = v & 7; return v
        def dd(c, pc, a, v):
            if (v >> 6) != (s.dd >> 6): s.flips.append((s.t, v >> 6))
            s.dd = v; return v
        m.add_write_byte_middleware(e5, 0xa7e5); m.add_write_byte_middleware(dd, 0xa7dd)
        def crb(c, pc, a):
            if s.t >= s.next: s.flag = True
            return 0x84 if s.flag else 0x04
        def prb(c, pc, a):
            s.flag = False
            while s.next <= s.t: s.next += 20000
            return 0
        m.add_read_byte_callback(crb, 0xa7c3); m.add_read_byte_callback(prb, 0xa7c1)
        m.add_read_byte_callback(lambda *a: 0xff ^ s.joy, 0xa7cc)
        m.add_read_byte_callback(lambda *a: 0xbf if s.fire else 0xff, 0xa7cd)
        s.cpu.program_counter.set(s.start)
    def run_flips(s, n, limit=30_000_000):
        t = len(s.flips) + n; k = 0
        while len(s.flips) < t:
            s.step(); k += 1
            assert k < limit, 'nessuno scambio, PC=%04x' % s.cpu.program_counter.value

    def step(s):
        if s.irqmode and s.t >= s.irqnext:
            s.irqnext += 20000; s.nirq += 1
            if s.nirq % 37 == 0: s.spurflag = True
            if not s.cpu.I: s.irq()
        pc = s.cpu.program_counter.value
        s.cpu.get_and_call_next_op()
        s.t += cycles(s.mem._mem, pc, s.cpu.program_counter.value)

    irqmode = False
    def irq(s):
        c = s.cpu; sp = c.system_stack_pointer.value
        cc = c.get_cc_value() | 0x80
        r = c.program_counter.value
        frame = [cc, c.accu_a.value, c.accu_b.value, c.direct_page.value]
        for v in (c.index_x.value, c.index_y.value, c.user_stack_pointer.value, r): frame += [v >> 8, v & 255]
        sp -= 12
        for k, v in enumerate(frame): s.mem._mem[sp + k] = v
        c.system_stack_pointer.set(sp); c.I = 1; s.t += 19
        c.program_counter.set(s.mem._mem[0x2061] * 256 + s.mem._mem[0x2062])
    def enable_irq(s):
        # finto monitor: azzera il flag di sistema e ritorna
        s.irqmode = True; s.irqnext = 20000; s.nirq = 0; s.spurflag = False
        s.mem.load(0x2f00, [0x7c, 0x2f, 0x10, 0x3b])          # INC $2F10 ; RTI
        s.mem.load(0x2061, [0x2f, 0x00])
        s.mem.add_read_byte_callback(lambda *a: 0x84 if s.spurflag else 0x04, 0xa7cf)
        s.mem.add_read_byte_callback(lambda *a: 0x04, 0xa7ce)
        def prb(*a):
            s.spurflag = False
            s.nreads += 1
            if s.auto or s.nreads > 2: s.tg ^= 1; return 0xbf if s.tg else 0xff
            return 0xbf if s.fire else 0xff
        s.mem.add_read_byte_callback(prb, 0xa7cd)
