"""ga2bin: read-only loader and per-function analysis of the five Galaxy Angel II EE programs.

Everything here is static analysis of P/extracted/<disc>/<ELF> and P/analysis/<disc>/functions.csv.
Nothing is written to the inputs.  match.py builds the cross-disc database on top of this module.
"""
import bisect
import csv
import hashlib
import json
import os
import re
import struct

# P: private root (extracted ELFs, analysis output; never in a repository). S: the port checkout.
P = os.environ.get('GA2_PRIVATE', '')
S = os.environ.get('GA2_PORT', '')
DISCS = {'zettai': 'SLPM_662.43', 'mugen-1': 'SLPM_667.79', 'mugen-2': 'SLPM_667.80',
         'eigou-1': 'SLPM_551.18', 'eigou-2': 'SLPM_551.19'}
DISC_ORDER = ['zettai', 'mugen-1', 'mugen-2', 'eigou-1', 'eigou-2']
FAMILY = {'zettai': 'A', 'mugen-2': 'A', 'mugen-1': 'B', 'eigou-2': 'B', 'eigou-1': 'C'}
M32 = 0xffffffff

CALLER_SAVED = (2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31)
LOAD_OPS = frozenset((32, 33, 34, 35, 36, 37, 38, 39, 26, 27, 30, 55))
MEM_OPS = frozenset(range(32, 48)) | frozenset((49, 53, 54, 55, 57, 61, 62, 63, 30, 31, 26, 27))
FLOAT_LOAD = frozenset((49,))      # lwc1
FLAG_J, FLAG_G, FLAG_P, FLAG_C, FLAG_B, FLAG_T, FLAG_S, FLAG_E, FLAG_X, FLAG_V = 1, 2, 4, 8, 16, 32, 64, 128, 256, 512
FLAG_NAMES = ((FLAG_J, 'J'), (FLAG_G, 'G'), (FLAG_P, 'P'), (FLAG_C, 'C'), (FLAG_B, 'B'), (FLAG_T, 'T'), (FLAG_S, 'S'), (FLAG_E, 'E'), (FLAG_X, 'X'), (FLAG_V, 'V'))
# J = JAL target, G = Ghidra FUN_/named start, P = pointer word in data, C = pointer formed in code (lui/addiu),
# B = bal/bgezal target, T = target of a j that leaves its function, S = start of .text, E = ELF entry point,
# X = split point inferred from another disc's function (match.py, prefix test)
# V = vtable slot target (rtti.py, T2): a leaf method with no prologue that the pointer scan cannot see


def sections(b):
    shoff, = struct.unpack_from('<I', b, 0x20)
    shentsize, shnum, shstr = struct.unpack_from('<HHH', b, 0x2e)
    raw = []
    for i in range(shnum):
        n, t, f, addr, off, size = struct.unpack_from('<IIIIII', b, shoff + i * shentsize)
        raw.append((n, t, f, addr, off, size))
    so = raw[shstr][4]
    out = {}
    for n, t, f, addr, off, size in raw:
        name = b[so + n:b.index(b'\0', so + n)].decode()
        out[name] = dict(type=t, flags=f, addr=addr, off=off, size=size)
    return out


class Elf:
    def __init__(self, disc):
        self.disc = disc
        self.path = f'{P}/extracted/{disc}/{DISCS[disc]}'
        self.b = open(self.path, 'rb').read()
        self.sec = sections(self.b)
        self.entry, = struct.unpack_from('<I', self.b, 0x18)
        t = self.sec['.text']
        self.ta, self.to, self.ts = t['addr'], t['off'], t['size']
        self.te = self.ta + self.ts
        self.words = struct.unpack_from('<%dI' % (self.ts // 4), self.b, self.to)
        # allocated data-like ranges (everything with SHF_ALLOC, an address and a size, except .text itself)
        rng = []
        for name, s in self.sec.items():
            if s['addr'] and s['size'] and (s['flags'] & 2) and name != '.text':
                rng.append((s['addr'], s['addr'] + s['size'], name))
        rng.sort()
        self.ranges = rng
        self.range_starts = [r[0] for r in rng]
        self.gp = self._find_gp()
        self._strcache = {}
        self.strlist = None

    def _find_gp(self):
        """gp is set once in the startup stub: lui/addiu into a0, then `daddu gp,a0,zero` (move)"""
        w = self.words
        val = {}
        for i in range(0, min(len(w), 1024)):
            x = w[i]
            op = x >> 26
            rs = (x >> 21) & 31
            rt = (x >> 16) & 31
            rd = (x >> 11) & 31
            imm = x & 0xffff
            if op == 15:
                val[rt] = imm << 16
            elif op in (9, 13) and rs in val:
                si = imm - 0x10000 if (op == 9 and imm & 0x8000) else imm
                val[rt] = ((val[rs] + si) & M32) if op == 9 else (val[rs] | imm)
            elif op == 0 and rd == 28 and (x & 63) in (33, 37, 45) and rt == 0 and rs in val:
                return val[rs] & M32
            elif op == 0 and rd == 28:
                return None
        return None

    def section_of(self, a):
        """name of the allocated non-text section holding address a, or ('.text') or None"""
        if self.ta <= a < self.te:
            return '.text'
        i = bisect.bisect_right(self.range_starts, a) - 1
        if i >= 0 and a < self.ranges[i][1]:
            return self.ranges[i][2]
        return None

    def read_bytes(self, a, n):
        name = self.section_of(a)
        if name is None:
            return None
        s = self.sec[name]
        if s['type'] == 8:  # NOBITS
            return None
        o = s['off'] + (a - s['addr'])
        return self.b[o:o + n]

    def cstring(self, a):
        """printable NUL-terminated string at a (length >= 2), or None"""
        if a in self._strcache:
            return self._strcache[a]
        r = None
        name = self.section_of(a)
        if name in ('.rodata', '.data', '.sdata', '.eh_frame', '.gcc_except_table'):
            s = self.sec[name]
            o = s['off'] + (a - s['addr'])
            end = s['off'] + s['size']
            j = o
            b = self.b
            while j < end and 0x20 <= b[j] < 0x7f:
                j += 1
            if j < end and b[j] == 0 and j - o >= 2:
                r = b[o:j].decode('ascii')
        self._strcache[a] = r
        return r

    def build_strlist(self):
        """sorted (addr, text) of every printable NUL-terminated run in the string-bearing sections"""
        out = []
        for name in ('.rodata', '.data', '.sdata'):
            s = self.sec.get(name)
            if not s or s['type'] == 8:
                continue
            blob = self.b[s['off']:s['off'] + s['size']]
            for m in re.finditer(rb'[\x20-\x7e]{2,}\x00', blob):
                out.append((s['addr'] + m.start(), m.group()[:-1].decode('ascii')))
        out.sort()
        self.strlist = out
        self.str_addrs = [a for a, _ in out]
        return out


def read_ghidra(disc, ta, te):
    """-> {addr: name} for Ghidra functions inside .text that are not recompiler fragments"""
    out = {}
    with open(f'{P}/analysis/{disc}/functions.csv') as f:
        for r in csv.DictReader(f):
            n = r['Name']
            if n.startswith('entry') or n.startswith('caseD') or n.startswith('default'):
                continue
            a = int(r['Start'], 16)
            if ta <= a < te:
                out[a & ~3] = n
    return out


def _dest_clear(w, op, rs, rt, rd):
    """register number written by instruction w (for value tracking), or -1"""
    if op == 0:
        f = w & 63
        if f in (8, 12, 13, 15, 17, 19, 41, 26, 27):   # jr, syscall, break, sync, mthi, mtlo, mtsa, div, divu
            return -1
        return rd
    if 8 <= op <= 15 or op in (24, 25):
        return rt
    if op in LOAD_OPS:
        return rt
    if op == 16:
        return rt if rs == 0 else -1
    if op == 17:
        return rt if rs in (0, 2) else -1
    if op == 18:
        return rt if rs in (1, 2) else -1
    if op == 28:
        return rd
    return -1


def find_starts(elf, ghidra):
    """Function start discovery.  -> {addr: flags}"""
    ta, te, words = elf.ta, elf.te, elf.words
    n = len(words)
    starts = {ta: FLAG_S}
    starts[elf.entry] = starts.get(elf.entry, 0) | FLAG_E

    def add(a, fl):
        if ta <= a < te and a % 4 == 0:
            starts[a] = starts.get(a, 0) | fl

    # JAL targets and bal/bgezal targets
    for i, w in enumerate(words):
        op = w >> 26
        if op == 3:
            add((w & 0x3ffffff) << 2, FLAG_J)
        elif op == 1 and ((w >> 16) & 31) in (16, 17, 18, 19):  # bltzal bgezal bltzall bgezall
            off = w & 0xffff
            if off & 0x8000:
                off -= 0x10000
            add(ta + (i + 1 + off) * 4, FLAG_B)
    for a, nm in ghidra.items():
        add(a, FLAG_G)

    def prologue_like(a):
        i = (a - ta) // 4
        if i < 2:
            return False
        return words[i - 2] == 0x03e00008 or (words[i - 1] == 0 and words[i] >> 16 in (0x27bd, 0x67bd))

    # pointer words in data
    for name in ('.data', '.rodata', '.ctors', '.sdata'):
        s = elf.sec.get(name)
        if not s or s['type'] == 8:
            continue
        for w in struct.unpack_from('<%dI' % (s['size'] // 4), elf.b, s['off']):
            if ta <= w < te and w % 4 == 0 and prologue_like(w):
                add(w, FLAG_P)
    # pointers formed in code (lui/addiu/ori), tracked within a straight-line stretch
    val = {}
    for i, w in enumerate(words):
        op = w >> 26
        rs = (w >> 21) & 31
        rt = (w >> 16) & 31
        if op == 15:
            val[rt] = (w & 0xffff) << 16
        elif op in (9, 13) and rs in val:
            imm = w & 0xffff
            if op == 9 and imm & 0x8000:
                imm -= 0x10000
            v = (val[rs] + imm) & M32 if op == 9 else val[rs] | imm
            val[rt] = v
            if ta <= v < te and v % 4 == 0 and prologue_like(v):
                add(v, FLAG_C)
        else:
            d = _dest_clear(w, op, rs, rt, (w >> 11) & 31)
            if d > 0:
                val.pop(d, None)
        if w == 0x03e00008:
            val = {}
    # j that leaves its function: its target begins a function the other passes missed
    for _ in range(4):
        st = sorted(starts)
        added = 0
        for i, w in enumerate(words):
            if w >> 26 != 2:
                continue
            t = (w & 0x3ffffff) << 2
            if not (ta <= t < te) or t in starts:
                continue
            a = ta + i * 4
            fs = bisect.bisect_right(st, a) - 1
            ft = bisect.bisect_right(st, t) - 1
            if fs != ft:
                add(t, FLAG_T)
                added += 1
        if not added:
            break
    return starts


def legacy_norm_hash(ws):
    """share.py's normalisation, verbatim"""
    lui = set()
    norm = []
    for w in ws:
        op = w >> 26
        rs = (w >> 21) & 31
        rt = (w >> 16) & 31
        if op in (2, 3):
            norm.append(op << 26)
            continue
        if op == 15:
            lui.add(rt)
            norm.append(w & 0xffff0000)
            continue
        if op >= 8 and op not in (16, 17, 18, 19) and not (op in (20, 21, 22, 23)):
            if rs == 28 or rs in lui:
                norm.append(w & 0xffff0000)
                if op in (9, 13) or 32 <= op < 40 or op in (55, 49, 53):
                    lui.discard(rt) if rt != rs else None
                continue
        norm.append(w)
    return hashlib.sha1(struct.pack('<%dI' % len(norm), *norm)).hexdigest()


class Func:
    __slots__ = ('disc', 'idx', 'addr', 'size', 'ninstr', 'flags', 'raw', 'norm1', 'norm2', 'stack', 'calls',
                 'tails', 'ptrs', 'callers', 'strs', 'fnames', 'consts', 'floats', 'data', 'grams', 'ghidra_name',
                 'ghidra_end', 'sdk', 'owner', 'owner_src', 'name', 'name_src', 'inl_names', 'srcfiles', 'nmem',
                 'cluster', 'kind', 'score', 'dataref_pos', 'straddr', 'memlist', 'shapesig', 'sites', 'gid', 'nwb')

    def __init__(self, disc, idx, addr):
        self.disc, self.idx, self.addr = disc, idx, addr
        self.calls = []       # JAL/bal targets (function indexes), ordered, with repeats removed
        self.tails = []       # j targets outside the function (tail calls)
        self.ptrs = []        # code pointers formed in this function that equal a function start
        self.callers = set()
        self.strs = []
        self.fnames = []
        self.consts = []
        self.floats = []
        self.data = []
        self.dataref_pos = []
        self.sdk = None
        self.owner = 'unknown'
        self.owner_src = ''
        self.name = ''
        self.name_src = ''
        self.inl_names = []
        self.srcfiles = []
        self.cluster = -1
        self.kind = ''
        self.score = 0.0
        self.ghidra_name = ''
        self.ghidra_end = 0


IDENT = re.compile(r'^[A-Za-z_][A-Za-z0-9_]{3,}$')
SRCFILE = re.compile(r'\.(c|cpp|h)$')


def scan_function(elf, f, ws, start_index):
    """Fill the content-derived fields of f from its instruction words ws (trailing zeros already dropped).

    Value tracking is a linear lui/addiu/ori/gp forward pass; it is a heuristic (it does not follow branches), the
    same one the legacy normaliser uses, but it only treats a value as an address when it falls in an allocated
    section of this very ELF.
    """
    ta = elf.ta
    base = f.addr
    n = len(ws)
    gp = elf.gp
    val = [None] * 32
    src = [None] * 32
    mask = set()           # instruction positions that only encode an absolute address (masked by norm2)
    shape = []
    memlist = []
    data_seen = {}
    consts = []
    floats = []
    strs = []
    ptrs = []
    mem = 0
    section_of = elf.section_of
    cstring = elf.cstring
    calls = []
    tails = []
    sites = []

    def ref(a, positions, load_op, pos):
        nonlocal mem
        sname = section_of(a)
        if sname is None:
            return False
        for p in positions:
            mask.add(p)
        if sname == '.text':
            ptrs.append(a)
            return True
        if load_op == 49 and sname in ('.rodata', '.sdata', '.data') and (a & 3) == 0:
            bb = elf.read_bytes(a, 4)
            if bb and len(bb) == 4:
                floats.append(struct.unpack('<I', bb)[0])
        s = cstring(a) if sname in ('.rodata', '.data', '.sdata') else None
        if s is not None and not load_op:
            strs.append(a)
        if a not in data_seen:
            data_seen[a] = pos
        return True

    clr = -2
    for i in range(n):
        if i == clr + 2:
            # a call returned: caller-saved registers are gone (after its delay slot has executed)
            for r in CALLER_SAVED:
                val[r] = None
        w = ws[i]
        op = w >> 26
        rs = (w >> 21) & 31
        rt = (w >> 16) & 31
        rd = (w >> 11) & 31
        imm = w & 0xffff
        simm = imm - 0x10000 if imm & 0x8000 else imm
        if op == 0:
            shape.append(w & 63)
        elif op == 28:
            shape.append(256 + (w & 63))
        elif op == 1:
            shape.append(512 + rt)
        else:
            shape.append(1024 + op)
        if op == 15:
            val[rt] = imm << 16
            src[rt] = [i]
            continue
        if op in (9, 13) or op == 8:
            if rs == 0:
                v = (simm if op != 13 else imm) & M32
                val[rt] = None
                if rt:
                    sv = v if v < 0x80000000 else v - (1 << 32)
                    if abs(sv) >= 16:
                        consts.append(v)
                continue
            if rs == 28 and op in (9, 8):
                mask.add(i)
                if gp is not None:
                    v = (gp + simm) & M32
                    if rt:
                        val[rt] = v
                        src[rt] = [i]
                    ref(v, [i], 0, i)
                elif rt:
                    val[rt] = None
                continue
            if val[rs] is not None:
                pv = val[rs]
                v = ((pv + simm) if op != 13 else (pv | imm)) & M32
                chain = src[rs] + [i]
                if rt:
                    val[rt] = v
                    src[rt] = chain
                # ori never forms an address here (the compiler uses addiu): only 10 of 2,500 lui+ori values fall in a
                # section on families B/C against 34 on family A (bigger .bss), so a section hit is a coincidence
                if op != 13 and ref(v, chain, 0, i):
                    pass
                else:
                    sv = v if v < 0x80000000 else v - (1 << 32)
                    if abs(sv) >= 0x10000:
                        consts.append(v)
                continue
            if rt:
                val[rt] = None
            continue
        if op in MEM_OPS:
            mem += 1
            if rs == 28:
                mask.add(i)
                if gp is not None:
                    a = (gp + simm) & M32
                    ref(a, [i], op if op in FLOAT_LOAD else (1 if op in LOAD_OPS else 0), i)
            elif val[rs] is not None:
                a = (val[rs] + simm) & M32
                if ref(a, src[rs] + [i], op if op in FLOAT_LOAD else (1 if op in LOAD_OPS else 0), i):
                    pass
            if rs != 28 and val[rs] is None:
                memlist.append((i, op, rs, simm))
            if op in LOAD_OPS and rt:
                val[rt] = None
            continue
        if op == 17 and rs == 4 and val[rt] is not None:   # mtc1: a float literal built with lui
            v = val[rt]
            if section_of(v) is None:
                floats.append(v)
            continue
        if op == 3:
            t = (w & 0x3ffffff) << 2
            calls.append(t)
            mask.add(i)
            # string arguments of this call (the delay slot may still set one): assert printers get the file in
            # a1 and the function name in a3
            av = {r: val[r] for r in (4, 5, 6, 7)}
            if i + 1 < n:
                d = ws[i + 1]
                dop = d >> 26
                drs, drt = (d >> 21) & 31, (d >> 16) & 31
                dimm = d & 0xffff
                if dop == 15 and drt in av:
                    av[drt] = dimm << 16
                elif dop in (9, 13) and drt in av:
                    b0 = av[drs] if drs in av else val[drs]
                    if b0 is not None:
                        av[drt] = ((b0 + (dimm - 0x10000 if dimm & 0x8000 else dimm)) & M32) if dop == 9 else (b0 | dimm)
                    else:
                        av[drt] = None
            sa = [cstring(v) if v is not None and section_of(v) in ('.rodata', '.data', '.sdata') else None
                  for v in av.values()]
            if any(sa):
                sites.append(tuple(sa))
            clr = i
            continue
        if op == 2:
            t = (w & 0x3ffffff) << 2
            mask.add(i)
            if not (base <= t < base + n * 4):
                tails.append(t)
            continue
        if op == 1 and rt in (16, 17, 18, 19):
            off = simm
            calls.append(base + (i + 1 + off) * 4)
            clr = i
            continue
        if op == 0 and (w & 63) == 9:   # jalr
            clr = i
            continue
        d = _dest_clear(w, op, rs, rt, rd)
        if d > 0:
            val[d] = None
    f.ninstr = n
    f.raw = hashlib.sha1(struct.pack('<%dI' % n, *ws)).hexdigest()
    f.norm1 = legacy_norm_hash(ws)
    # norm2: mask only the absolute addresses (J/JAL targets, address-forming lui/addiu/ori, gp offsets, address-
    # carrying loads/stores); constants and struct offsets stay.
    nw = []
    for i, w in enumerate(ws):
        op = w >> 26
        if i in mask:
            if op in (2, 3):
                nw.append(op << 26)
            elif op == 15:
                nw.append(w & 0xffff0000)
            else:
                nw.append(w & 0xffff0000)
        else:
            nw.append(w)
    f.nwb = struct.pack('<%dI' % n, *nw)
    f.norm2 = hashlib.sha1(f.nwb).hexdigest()
    # opcode 3-grams
    g = set()
    for i in range(max(0, n - 2)):
        g.add(hash((shape[i], shape[i + 1], shape[i + 2])) & 0xffffffff)
    if n < 3:
        g.add(hash(tuple(shape)) & 0xffffffff)
    f.grams = g
    f.nmem = mem
    f.memlist = memlist
    f.sites = sites
    f.shapesig = hashlib.sha1(struct.pack('<%dH' % n, *shape)).hexdigest()[:16]
    f.stack = 0
    for i in range(min(n, 10)):
        w = ws[i]
        if w >> 16 in (0x27bd, 0x67bd) and w & 0x8000:
            f.stack = 0x10000 - (w & 0xffff)
            break
    f.consts = consts
    f.floats = floats
    f.strs = strs
    f.data = sorted(data_seen)
    f.dataref_pos = [data_seen[a] for a in f.data]
    return calls, tails, ptrs


def load_disc(disc, extra_starts=(), vtable_starts=()):
    elf = Elf(disc)
    ghidra = read_ghidra(disc, elf.ta, elf.te)
    starts = find_starts(elf, ghidra)
    for a in extra_starts:
        starts[a] = starts.get(a, 0) | FLAG_X
    for a in vtable_starts:
        if elf.ta <= a < elf.te and a % 4 == 0:
            starts[a] = starts.get(a, 0) | FLAG_V
    st = sorted(starts)
    index = {a: i for i, a in enumerate(st)}
    funcs = []
    ta, words = elf.ta, elf.words
    raw_calls = []
    for k, a in enumerate(st):
        e = st[k + 1] if k + 1 < len(st) else elf.te
        ws = list(words[(a - ta) // 4:(e - ta) // 4])
        while ws and ws[-1] == 0:
            ws.pop()
        f = Func(disc, k, a)
        f.flags = starts[a]
        f.size = len(ws) * 4
        f.ghidra_name = ghidra.get(a, '')
        calls, tails, ptrs = scan_function(elf, f, ws, k)
        f.straddr = f.strs
        f.strs = [elf.cstring(a) for a in f.straddr]
        raw_calls.append((calls, tails, ptrs))
        funcs.append(f)
    # resolve edges to function indexes
    for f, (calls, tails, ptrs) in zip(funcs, raw_calls):
        seen = set()
        for t in calls:
            j = index.get(t)
            if j is not None and j != f.idx and j not in seen:
                seen.add(j)
                f.calls.append(j)
        for t in tails:
            j = index.get(t)
            if j is not None and j != f.idx and j not in seen:
                seen.add(j)
                f.tails.append(j)
        for t in ptrs:
            j = index.get(t)
            if j is not None and j != f.idx and j not in seen:
                seen.add(j)
                f.ptrs.append(j)
    for f in funcs:
        for j in f.calls + f.tails + f.ptrs:
            funcs[j].callers.add(f.idx)
    return elf, funcs, index


def load_bindings(disc):
    fn = f'{S}/configs/sdk-bindings.json' if disc == 'zettai' else f'{S}/configs/sdk-bindings-{disc}.json'
    j = json.load(open(fn))
    return {x['name']: int(x['address'], 16) for x in j['bindings']}


# ---------------------------------------------------------------------------------------------------------------
# owners and name hints

def owner_of_file(t):
    """owner for a source-file-name string, or None (headers are not used: inline code lands in other owners)"""
    t = t.replace('\\', '/')
    low = t.lower()
    base = low.rsplit('/', 1)[-1]
    if not re.search(r'\.(c|cpp)$', low):
        return None
    if low.startswith('game/') or '/game/' in low:
        return 'game'
    if low.startswith('common/') or base.startswith('asn') or low.startswith('hbcommon'):
        return 'common'
    if 'multistream' in low:
        return 'multistream-ee'
    if 'scream' in low:
        return 'scream-ee'
    if base.startswith('axl') or base.startswith('plg_') or '/plg_' in low or low.startswith('plg_') or '/axl' in low:
        return 'axl'
    if base.startswith('sce') or 'ee/include' in low:
        return 'sce'
    return None


_KW_LIBC = ('(null)', '0123456789abcdef', '0123456789ABCDEF', 'NaN', 'Inf', 'Infinity')
_KW_SCE = re.compile(r'^(sce[A-Z_]|Sce[A-Z]|D\d_[TM]ADR|internal alignment error|Invalid m|Unknown Extension|slice_start_code|'
                     r'load_chroma|_sequence|_picture|unknown picture|Error code detected)')


def owner_of_keyword(t):
    """weak owner evidence from the text of a referenced string"""
    if t in _KW_LIBC or re.match(r'^\d+__\w*type_info$', t) or t.endswith('bad_exception'):
        return 'libc'
    if _KW_SCE.match(t) or t.startswith('sceMc'):
        return 'sce'
    if t.endswith('.tbl') or t.startswith('adv/') or t.startswith('FILES_'):
        return 'game'
    return None


def annotate(elf, funcs, ghidra_names, bindings, problems):
    """owner (direct labels then link-order fill) and name hints, per function"""
    if elf.strlist is None:
        elf.build_strlist()
    sl, sa = elf.strlist, elf.str_addrs
    byaddr = {f.addr: f for f in funcs}
    # SDK bindings
    for name, a in bindings.items():
        f = byaddr.get(a)
        if f is None:
            problems.append(f'{elf.disc}: sdk binding {name} at {a:#x} is not a function start')
            continue
        f.sdk = name
        f.owner, f.owner_src = 'sce', 'sdk-binding'
        f.name, f.name_src = name, 'sdk-binding'
    for f in funcs:
        gname = f.ghidra_name
        if gname and not re.match(r'^(thunk_)?FUN_[0-9a-fA-F]+$', gname) and not f.name:
            f.name, f.name_src = gname, 'ghidra'
            if not f.owner_src:
                f.owner, f.owner_src = 'sce', 'ghidra-name'
        defs, inls, files = [], [], []
        for site in f.sites:
            fl = [t for t in site if t and SRCFILE.search(t)]
            nm = [t for t in site if t and IDENT.match(t) and not SRCFILE.search(t)]
            if fl and nm:
                for t in nm:
                    (defs if re.search(r'\.(c|cpp)$', fl[0]) else inls).append((t, fl[0]))
        for t in f.strs:
            if SRCFILE.search(t):
                files.append(t)
        f.srcfiles = sorted(set(files))
        f.fnames = sorted(set(x[0] for x in defs))
        f.inl_names = sorted(set(x[0] for x in inls))
        if not f.name:
            if len(f.fnames) == 1:
                f.name, f.name_src = f.fnames[0], 'assert-def'
            elif not f.fnames and len(f.inl_names) == 1 and f.size <= 0x200:
                f.name, f.name_src = f.inl_names[0], 'assert-inl'
        # direct owner labels
        if not f.owner_src:
            votes = {}
            for t in f.srcfiles:
                o = owner_of_file(t)
                if o:
                    votes[o] = votes.get(o, 0) + 1
            for nm in f.fnames:
                o = 'axl' if nm.startswith('Axl') else ('sce' if re.match(r'^sce[A-Z]', nm) else None)
                if o:
                    votes[o] = votes.get(o, 0) + 1
            for t in f.strs:
                if re.match(r'^sce[A-Z][A-Za-z]+$', t):
                    votes['sce'] = votes.get('sce', 0) + 1
            if votes:
                best = max(votes.items(), key=lambda kv: kv[1])
                f.owner, f.owner_src = best[0], 'string'
                if len(votes) > 1:
                    f.owner_src = 'string-mixed'
            else:
                kv = {}
                for t in f.strs:
                    o = owner_of_keyword(t)
                    if o:
                        kv[o] = kv.get(o, 0) + 1
                if kv:
                    f.owner, f.owner_src = max(kv.items(), key=lambda x: x[1])[0], 'string-kw'
    # link-order fill: between two labelled functions of the same owner
    lab = [i for i, f in enumerate(funcs) if f.owner_src]
    for a, b in zip(lab, lab[1:]):
        if b - a > 1 and funcs[a].owner == funcs[b].owner:
            for k in range(a + 1, b):
                funcs[k].owner, funcs[k].owner_src = funcs[a].owner, 'link-order'


# ---------------------------------------------------------------------------------------------------------------
# share.py baseline (E-1.3), reproduced so the report can compare against it

def legacy_functions(elf, ghidra):
    """-> [(addr, bytes, raw_sha1, norm_sha1)] exactly as research/native-decomp/tools/share.py makes them"""
    ta, ts, words = elf.ta, elf.ts, elf.words
    starts = set()
    for w in words:
        if w >> 26 == 3:
            tgt = (w & 0x3ffffff) << 2
            if ta <= tgt < ta + ts:
                starts.add(tgt)
    for a in ghidra:
        starts.add(a & ~3)
    for name in ('.data', '.rodata', '.ctors', '.sdata'):
        s = elf.sec.get(name)
        if not s:
            continue
        for w in struct.unpack_from('<%dI' % (s['size'] // 4), elf.b, s['off']):
            if ta <= w < ta + ts and w % 4 == 0:
                i = (w - ta) // 4
                if i >= 2 and (words[i - 2] == 0x03e00008 or (words[i - 1] == 0 and words[i] >> 16 == 0x27bd)):
                    starts.add(w)
    starts.add(ta)
    st = sorted(starts)
    out = []
    for k, a in enumerate(st):
        e = st[k + 1] if k + 1 < len(st) else ta + ts
        ws = list(words[(a - ta) // 4:(e - ta) // 4])
        while ws and ws[-1] == 0:
            ws.pop()
        raw = hashlib.sha1(struct.pack('<%dI' % len(ws), *ws)).hexdigest()
        out.append((a, len(ws) * 4, raw, legacy_norm_hash(ws)))
    return out
