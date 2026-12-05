"""Function discovery and per-function features for IRX modules (release: stripped; debug: symbols)."""
import bisect
import struct
from . import mips
from .irx import R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16


class Fn:
    __slots__ = ('start', 'end', 'name', 'words', 'calls', 'refs', 'consts', 'nbr', 'nback', 'nmem', 'ptrs',
                 'callers', 'imports')

    def __init__(self, start, end):
        self.start, self.end, self.name = start, end, ''
        self.calls, self.refs, self.consts, self.ptrs, self.imports = [], [], [], [], []
        self.callers = set()
        self.nbr = self.nback = self.nmem = 0

    @property
    def size(self):
        return self.end - self.start


class Module:
    """Image regions, import stubs, functions."""

    def __init__(self, irx, debug=False):
        self.irx = irx
        s = irx.sec
        self.text_size = irx.text_size
        self.ro = (s['.rodata']['addr'], s['.rodata']['addr'] + s['.rodata']['size'])
        self.da = (s['.data']['addr'], s['.data']['addr'] + s['.data']['size'])
        self.bss_base = self.da[1]
        # import stubs: image offset -> (library, ordinal)
        self.stub = {}
        self.stub_range = None
        tabs = irx.tables()
        self.tables = tabs
        lo = None
        for kind, name, ver, ents, off in tabs:
            if kind == 'import':
                lo = off if lo is None else min(lo, off)
                for num, a in ents:
                    self.stub[a] = (name, num)
        self.code_end = lo if lo is not None else self.text_size   # first import/export table
        exp = [t for t in tabs if t[0] == 'export']
        if exp and exp[0][4] > self.text_size // 2:
            self.code_end = min(self.code_end, exp[0][4])
        if self.code_end < self.text_size // 2:       # tables at the start of .text (e.g. LIBSD): code follows them
            self.code_end = self.text_size
        self.words = irx.text_words
        self.find_functions(debug)
        self.scan()

    def region(self, a):
        if a < self.text_size:
            return 'T'
        if self.ro[0] <= a < self.ro[1]:
            return 'R'
        if self.da[0] <= a < self.da[1]:
            return 'D'
        return 'B'

    def key(self, a):
        """layout-independent key of an address (identical data/bss layout across builds)."""
        r = self.region(a)
        if r == 'T':
            return ('T', a)
        if r == 'R':
            return ('R', a - self.ro[0])
        if r == 'D':
            return ('D', a - self.da[0])
        return ('B', a - self.bss_base)

    def find_functions(self, debug):
        irx = self.irx
        rel = irx.relocs
        starts = {0}
        if irx.mod_entry < self.text_size:
            starts.add(irx.mod_entry)
        # jal targets
        for i in range(0, self.code_end // 4):
            a = 4 * i
            w = self.words[i]
            if rel.get(a) == R_MIPS_26 and (w >> 26) == 3:
                t = (w & 0x3ffffff) << 2
                if t < self.code_end:
                    starts.add(t)
        # code pointers in data/rodata
        for a, t in rel.items():
            if t == R_MIPS_32 and a >= self.text_size:
                v = irx.word(a)
                if v < self.code_end and v % 4 == 0:
                    starts.add(v)
        for kind, name, ver, ents, off in self.tables:
            if kind == 'export':
                for o, a in ents:
                    if a and a < self.code_end and a % 4 == 0:
                        starts.add(a)
        ext_ptr = set(starts)
        if debug:
            for name, (val, size, typ, bind, shndx) in irx.symbols.items():
                if shndx == 2 and typ == 2:
                    starts.add(val)
        else:
            # prologue after a return: addiu sp,sp,-N following jr ra + delay slot (or following padding)
            n = self.code_end // 4
            i = 0
            while i < n - 2:
                if self.words[i] == 0x03e00008:       # jr ra
                    j = i + 2
                    while j < n and self.words[j] == 0:
                        j += 1
                    if j < n and (self.words[j] >> 16) == 0x27bd and (self.words[j] & 0x8000):
                        starts.add(4 * j)
                    i = j
                else:
                    i += 1
        starts = sorted(s for s in starts if s < self.code_end)
        # a start inside a function whose branches span it is a data-label artefact: drop starts that a branch
        # from an earlier function-start-candidate jumps over?  Keep simple: functions are split at all starts.
        fns = []
        for k, s in enumerate(starts):
            e = starts[k + 1] if k + 1 < len(starts) else self.code_end
            # trim trailing zero padding
            while e > s + 4 and self.words[e // 4 - 1] == 0:
                e -= 4
            fns.append(Fn(s, e))
        if debug:
            names = {}
            for name, (val, size, typ, bind, shndx) in irx.symbols.items():
                if shndx == 2 and typ == 2:
                    names[val] = name
            for f in fns:
                f.name = names.get(f.start, '')
        self.fns = fns
        self.starts = [f.start for f in fns]

    def fn_at(self, a):
        i = bisect.bisect_right(self.starts, a) - 1
        return self.fns[i] if i >= 0 and a < self.fns[i].end else None

    def scan(self):
        irx = self.irx
        rel = irx.relocs
        for f in self.fns:
            f.words = self.words[f.start // 4:f.end // 4]
            val = {}
            for i, w in enumerate(f.words):
                a = f.start + 4 * i
                op = w >> 26
                rs, rt = (w >> 21) & 31, (w >> 16) & 31
                r = rel.get(a)
                m, text, kind, tgt = mips.decode(w, a)
                if kind == 'call' and op == 3:
                    t = (w & 0x3ffffff) << 2
                    if t in self.stub:
                        f.calls.append(('I', self.stub[t]))
                        f.imports.append(self.stub[t])
                    else:
                        f.calls.append(('F', t))
                elif kind == 'branch':
                    f.nbr += 1
                    if tgt is not None and tgt <= a:
                        f.nback += 1
                if op in mips.LOADS or op in mips.STORES:
                    f.nmem += 1
                if op == 15:
                    if r == R_MIPS_HI16:
                        val[rt] = (w & 0xffff) << 16
                    else:
                        val.pop(rt, None)
                        if not r:
                            f.consts.append(('H', w & 0xffff))
                    continue
                if r == R_MIPS_LO16 and rs in val:
                    t = (val[rs] + mips.sx16(w & 0xffff)) & 0xffffffff
                    f.refs.append(self.key(t))
                    if self.region(t) == 'T':
                        f.ptrs.append(t)
                    if op in (9, 13, 8) :
                        val[rt] = t
                    elif rt in val and op in mips.LOADS:
                        val.pop(rt, None)
                    continue
                if op in (9, 13, 12, 8, 10, 11) and not r:
                    imm = w & 0xffff
                    if op == 9 or op == 8:
                        imm = mips.sx16(imm)
                    if rs == 0 or abs(imm) >= 0x40:
                        if not (op in (9, 8) and rs == 29):
                            f.consts.append((op, imm))
                # clobbering writes drop tracked lui values
                if op in (9, 13, 8, 12, 14, 10, 11) or op in mips.LOADS:
                    val.pop(rt, None)
                elif op == 0:
                    fn = w & 63
                    if fn not in (8, 9, 12, 13, 24, 25, 26, 27, 17, 19):
                        val.pop((w >> 11) & 31, None)
        for f in self.fns:
            for kind, t in f.calls:
                if kind == 'F':
                    g = self.fn_at(t)
                    if g is not None:
                        g.callers.add(f.start)
