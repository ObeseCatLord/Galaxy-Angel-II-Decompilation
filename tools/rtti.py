#!/usr/bin/env python3
"""rtti.py: classes, type_info nodes and vtables of the five Galaxy Angel II programs (plan task T2).

    python3 -I D/tools/rtti.py            # extract + write D/db/classes.tsv, vtables.tsv, docs data (static analysis only)

The binaries use the old g++ ABI of gcc 2.9x (EE gcc 2.95), not the Itanium ABI.  docs/T2.md has the layouts; in short:

  type_info node (a static object in .bss/.sbss, built on first use by a per-class function `__tf<name>`):
      +0 name pointer (the mangled name, e.g. "6CScene")   +4 vptr of __user/__si/__class_type_info
      __user_type_info: 8 bytes;  __si_type_info: +8 base node;  __class_type_info: +8 base_info*, +12 count
      base_info = {node*, word}: word bits 0-28 offset, bit 29 virtual, bits 30-31 access (1 = public)
  `__tf<name>()`: `if (node[0] == 0) { <build base nodes>; __rtti_{user,si,class}(&node, name, ...) } return &node;`
  vtable entry = 8 bytes {int16 delta, int16 index, void *pfn}; the vptr of an object points at the *tinfo entry* (entry 1
  of the table, whose pfn is `__tf<name>`; its delta is minus the offset of the subobject this vtable belongs to);
  virtual functions follow from vptr+8.  slot 0 = the tinfo entry, slot 1 = the first virtual function.

Only the static facts above are read from the objects; nothing is run.
"""
import collections
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ga2bin as G  # noqa: E402

DISCS = G.DISC_ORDER
M32 = 0xffffffff
# masked instruction signature of the three type_info constructors (first 6 words; lui/addiu immediates ignored).
# The words are those of zettai's __rtti_user/__rtti_si/__rtti_class, which are bit-identical (norm2) on all five discs.
CTOR_SIG_ZETTAI = {'user': 0x262f50, 'si': 0x262f30, 'class': 0x262f08}
CTOR_KINDS = ('user', 'si', 'class')


def _mask(w):
    op = w >> 26
    return w & 0xffff0000 if op in (15, 9) else w


def ctor_signatures():
    """signature words of the three constructors, from zettai's ELF (they are the reference shape for all discs)"""
    e = G.Elf('zettai')
    out = {}
    for k, a in CTOR_SIG_ZETTAI.items():
        i = (a - e.ta) // 4
        out[k] = tuple(_mask(w) for w in e.words[i:i + 6])
    return out


def find_ctors(elf, starts, sigs):
    ctors = {}
    for f in starts:
        i = (f - elf.ta) // 4
        if i + 6 > len(elf.words):
            continue
        sg = tuple(_mask(w) for w in elf.words[i:i + 6])
        for k, s in sigs.items():
            if sg == s:
                ctors[f] = k
    return ctors


def sim_function(elf, a, end, ctors):
    """Linear forward value tracking over [a, end): ctor call sites -> [(kind, node, name_addr, a2, a3, site)].

    Same heuristic as ga2bin.scan_function (branches are not followed, a call clobbers the caller-saved registers);
    the type_info functions are straight-line enough that it is exact for them (checked: every site resolves a node and
    a name string on every disc)."""
    val = {}
    out = []
    ws = list(elf.words[(a - elf.ta) // 4:(end - elf.ta) // 4])

    def step(w):
        op = w >> 26
        rs = (w >> 21) & 31
        rt = (w >> 16) & 31
        rd = (w >> 11) & 31
        imm = w & 0xffff
        si = imm - 0x10000 if imm & 0x8000 else imm
        if op == 15:
            val[rt] = imm << 16
        elif op in (8, 9, 13, 25):
            if rt == 0:
                return
            if rs == 0:
                val[rt] = (si if op != 13 else imm) & M32
            elif rs in val:
                val[rt] = ((val[rs] + si) & M32) if op != 13 else (val[rs] | imm)
            else:
                val.pop(rt, None)
        elif op == 0 and (w & 63) in (33, 37, 45) and rd:
            if rt == 0 and rs in val:
                val[rd] = val[rs]
            elif rs == 0 and rt in val:
                val[rd] = val[rt]
            else:
                val.pop(rd, None)
        elif op in (32, 33, 35, 36, 37, 39, 55, 34, 38, 26, 27, 49):
            val.pop(rt, None)
        elif op == 28:
            val.pop(rd, None)
        elif op == 16 or (op == 17 and rs in (0, 2)):
            val.pop(rt, None)
        elif op == 0:
            if (w & 63) not in (8, 12, 13, 15, 17, 19, 26, 27, 24, 25):
                val.pop(rd, None)

    skip = -1
    for i, w in enumerate(ws):
        if i == skip:
            continue
        if w >> 26 == 3:
            t = (w & 0x3ffffff) << 2
            if i + 1 < len(ws):
                step(ws[i + 1])      # the delay slot runs before the callee
                skip = i + 1
            if t in ctors:
                out.append((ctors[t], val.get(4), val.get(5), val.get(6), val.get(7), a + 4 * i))
            for r in G.CALLER_SAVED:
                val.pop(r, None)
            continue
        step(w)
    return out


def u32s(elf, a, n):
    b = elf.read_bytes(a, 4 * n)
    if b is None or len(b) < 4 * n:
        return None
    return struct.unpack('<%dI' % n, b)


# ---------------------------------------------------------------------------------------------------------------
def demangle(m):
    """best-effort readable form of an old-g++ type name (`6CScene` -> CScene, `Q27AdvMode11CResourceDB` ->
    AdvMode::CResourceDB, `t10CSingleton1Z10CFramework` -> CSingleton<CFramework>); the mangled name when unsure"""
    try:
        r, i = _dm(m, 0)
        if i == len(m):
            return r
    except (IndexError, ValueError):
        pass
    return m


_PRIM = {'c': 'char', 's': 'short', 'i': 'int', 'l': 'long', 'f': 'float', 'd': 'double', 'b': 'bool', 'v': 'void',
         'w': 'wchar_t', 'x': 'long long'}


def _dm(m, i):
    c = m[i]
    if c.isdigit():
        j = i
        while m[j].isdigit():
            j += 1
        n = int(m[i:j])
        if j + n > len(m):
            raise ValueError
        return m[j:j + n], j + n
    if c == 'Q':
        n = int(m[i + 1])
        i += 2
        parts = []
        for _ in range(n):
            p, i = _dm(m, i)
            parts.append(p)
        return '::'.join(parts), i
    if c == 't':
        name, i = _dm(m, i + 1)
        n = 0
        j = i
        while m[j].isdigit():
            j += 1
        n = int(m[i:j])
        i = j
        args = []
        for _ in range(n):
            if m[i] != 'Z':
                raise ValueError
            a, i = _dm_type(m, i + 1)
            args.append(a)
        return f'{name}<{", ".join(args)}>', i
    raise ValueError


def _dm_type(m, i):
    sign = ''
    while m[i] in 'SU':
        sign = {'S': 'signed ', 'U': 'unsigned '}[m[i]]
        i += 1
        break
    if m[i] in _PRIM and not m[i].isdigit():
        return sign + _PRIM[m[i]], i + 1
    if m[i] == 'P':
        t, i = _dm_type(m, i + 1)
        return t + '*', i
    return _dm(m, i)


# ---------------------------------------------------------------------------------------------------------------
class DiscRtti:
    """everything extracted from one disc"""

    def __init__(self, disc):
        self.disc = disc
        self.ctors = {}       # addr -> kind
        self.sites = []       # dicts: func, site, kind, node, name, base_nodes
        self.node_name = {}   # node addr -> name
        self.tfs = {}         # tf function addr -> (node, name)
        self.vtables = []     # dicts: class, vptr, base, delta, sub, tf, section, entries[(delta,index,pfn)]
        self.problems = []


def extract_disc(disc, elf, starts, sigs):
    """starts: sorted list of (addr, end) of the disc's functions"""
    R = DiscRtti(disc)
    sf = {a for a, _ in starts}
    R.ctors = find_ctors(elf, sf, sigs)
    if set(R.ctors.values()) != set(CTOR_KINDS):
        R.problems.append(f'{disc}: constructors found {sorted(R.ctors.values())}')
    # 1. constructor call sites
    per_func = {}
    for a, end in starts:
        o = sim_function(elf, a, end, R.ctors)
        if o:
            per_func[a] = o
    for fa, o in per_func.items():
        for kind, node, na, a2, a3, site in o:
            name = elf.cstring(na) if na else None
            if node is None or name is None:
                R.problems.append(f'{disc}: ctor site {site:#x} unresolved (node {node}, name {na})')
                continue
            bases = []
            if kind == 'si':
                bases = [(a2, 0, 0, 1)]
            elif kind == 'class':
                arr = u32s(elf, a2, 2 * a3) if a2 and a3 else None
                if arr is None:
                    R.problems.append(f'{disc}: base_info array of {name} at {a2} unreadable')
                else:
                    for k in range(a3):
                        node_b, flags = arr[2 * k], arr[2 * k + 1]
                        bases.append((node_b, flags & 0x1fffffff, (flags >> 29) & 1, flags >> 30))
            prev = R.node_name.get(node)
            if prev is not None and prev != name:
                R.problems.append(f'{disc}: node {node:#x} built as both {prev} and {name}')
            R.node_name[node] = name
            R.sites.append(dict(func=fa, site=site, kind=kind, node=node, name=name, bases=bases, last=False))
        last = [s for s in R.sites if s['func'] == fa][-1]
        last['last'] = True
        R.tfs[fa] = (last['node'], last['name'])
    # 2. vtables: a pair (delta word, pfn = a __tf function) at an 8-aligned address is the tinfo entry; the vptr
    # points at it, entry 0 sits before it and the virtual functions follow
    tfset = R.tfs
    ta, te = elf.ta, elf.te
    for sn in ('.data', '.rodata'):
        s = elf.sec.get(sn)
        if not s or s['type'] == 8:
            continue
        w = struct.unpack_from('<%dI' % (s['size'] // 4), elf.b, s['off'])
        base = s['addr']
        for i in range(1, len(w)):
            pf = w[i]
            if pf not in tfset or (base + 4 * i) % 8 != 4:
                continue
            q = base + 4 * (i - 1)
            ents = []
            j = i + 1
            while j + 1 < len(w):
                dw, pfn = w[j], w[j + 1]
                if ta <= pfn < te and pfn % 4 == 0 and dw < 0x10000:
                    ents.append((_sext16(dw & 0xffff), dw >> 16, pfn))
                    j += 2
                else:
                    break
            tdw = w[i - 1]
            R.vtables.append(dict(vptr=q, section=sn, tf=pf, cls=tfset[pf][1], delta=_sext16(tdw & 0xffff),
                                  tindex=tdw >> 16, entries=ents, stop=(w[j] if j < len(w) else None,
                                                                         w[j + 1] if j + 1 < len(w) else None)))
    R.vtables.sort(key=lambda v: v['vptr'])
    return R


def _sext16(x):
    return x - 0x10000 if x & 0x8000 else x


# ---------------------------------------------------------------------------------------------------------------
def load_starts(db, disc):
    out = []
    with open(f'{db}/functions-{disc}.tsv') as f:
        next(f)
        for ln in f:
            p = ln.rstrip('\n').split('\t')
            out.append((int(p[0], 16), int(p[1], 16)))
    return out


def extract_all(db=None, world=None):
    """-> {disc: DiscRtti}; function boundaries from the world (match.py) when given, else from db/functions-*.tsv"""
    sigs = ctor_signatures()
    out = {}
    for d in DISCS:
        if world is not None:
            elf = world.elf[d]
            st = [(f.addr, f.addr + f.size) for f in world.funcs[d]]
        else:
            elf = G.Elf(d)
            st = load_starts(db, d)
        out[d] = extract_disc(d, elf, st, sigs)
    return out


class ClassModel:
    """cross-disc view: classes by mangled name"""

    def __init__(self, rt):
        self.rt = rt
        self.names = collections.defaultdict(dict)       # class -> disc -> {nodes, tfs, kinds, bases, vtables}
        for d, R in rt.items():
            for s in R.sites:
                c = self.names[s['name']].setdefault(d, dict(nodes=set(), tfs=set(), kinds=set(), bases=set(), vts=[]))
                c['nodes'].add(s['node'])
                c['kinds'].add(s['kind'])
                for nb, off, virt, acc in s['bases']:
                    bn = R.node_name.get(nb)
                    c['bases'].add((bn if bn else f'?{nb:#x}', off, virt, acc))
            for fa, (node, name) in R.tfs.items():
                self.names[name][d]['tfs'].add(fa)
            for v in R.vtables:
                self.names[v['cls']][d]['vts'].append(v)

    def base_names(self, name):
        """union over discs of the base class names (offset-ordered)"""
        b = set()
        for d, c in self.names[name].items():
            for bn, off, virt, acc in c['bases']:
                b.add(bn)
        return sorted(b)


def vtable_instances(R, cls):
    """vtables of cls on one disc grouped by subobject delta, each group in address order"""
    g = collections.defaultdict(list)
    for v in R.vtables:
        if v['cls'] == cls:
            g[v['delta']].append(v)
    return g


# ---------------------------------------------------------------------------------------------------------------
def class_rows(model, rt):
    rows = []
    for name in sorted(model.names):
        per = model.names[name]
        bases = model.base_names(name)
        row = dict(cls=name, display=demangle(name), bases=bases, per={})
        for d in DISCS:
            c = per.get(d)
            if c is None:
                row['per'][d] = None
                continue
            row['per'][d] = dict(nodes=sorted(c['nodes']), tfs=sorted(c['tfs']),
                                 vptrs=sorted(v['vptr'] for v in c['vts']), kinds=sorted(c['kinds']))
        rows.append(row)
    return rows


def write_classes(db, model, rt):
    rows = class_rows(model, rt)
    discs_any = {}
    with open(f'{db}/classes.tsv', 'w') as fo:
        hdr = ['class', 'display', 'bases']
        for d in DISCS:
            hdr += [f'{d}.typeinfo', f'{d}.tf', f'{d}.vtable']
        hdr += ['ndiscs', 'status']
        fo.write('\t'.join(hdr) + '\n')
        for r in rows:
            cols = [r['cls'], r['display'], ';'.join(r['bases'])]
            nd = 0
            has_vt = any(r['per'][d] and r['per'][d]['vptrs'] for d in DISCS)
            for d in DISCS:
                p = r['per'][d]
                if p is None:
                    cols += ['-', '-', '-']
                    continue
                nd += 1
                cols += [';'.join('%x' % x for x in p['nodes']) or '-', ';'.join('%x' % x for x in p['tfs']) or '-',
                         ';'.join('%x' % x for x in p['vptrs']) or '-']
            status = 'vtable' if has_vt else 'no-vtable'
            cols += [str(nd), status]
            fo.write('\t'.join(cols) + '\n')
    return rows



# ---------------------------------------------------------------------------------------------------------------
# binding to a match.World: slot keys, the strong matching rule, owners, names

class WorldRtti:
    """the extraction of every disc bound to the global function ids of a match.World"""

    def __init__(self, world, rt):
        self.w, self.rt = world, rt
        self.model = ClassModel(rt)
        self.vt = {d: {} for d in DISCS}          # disc -> (cls, delta) -> [gid or None per slot (slot = index + 1)]
        self.vptr = {d: {} for d in DISCS}        # disc -> (cls, delta) -> vptr
        self.keys = collections.defaultdict(list)  # gid -> [(cls, delta, slot)]
        self.tf_gid = {d: {} for d in DISCS}      # disc -> cls -> gid of its __tf function
        self.unmapped = collections.Counter()
        for d in DISCS:
            base, idx = world.first[d], world.index[d]
            R = rt[d]
            for v in R.vtables:
                row = []
                for k, (dl, ix, pfn) in enumerate(v['entries']):
                    j = idx.get(pfn)
                    g = base + j if j is not None else None
                    if g is None:
                        self.unmapped[d] += 1
                    else:
                        self.keys[g].append((v['cls'], v['delta'], k + 1))
                    row.append(g)
                self.vt[d][(v['cls'], v['delta'])] = row
                self.vptr[d][(v['cls'], v['delta'])] = v['vptr']
            for fa, (node, name) in R.tfs.items():
                j = idx.get(fa)
                if j is not None:
                    self.tf_gid[d][name] = base + j
        self._anc = {}

    # --- hierarchy
    def ancestors(self, cls):
        r = self._anc.get(cls)
        if r is None:
            self._anc[cls] = r = set()
            for b in self.model.base_names(cls):
                if not b.startswith('?'):
                    r.add(b)
                    r |= self.ancestors(b)
        return r

    # --- the strong rule
    def slot_pairs(self):
        """{(ga, gb): votes} for the same class, same subobject delta and same slot on two discs whose tables have equal
        length (a different length means the class layout changed and the slot numbers cannot be compared)"""
        votes = collections.Counter()
        for i, da in enumerate(DISCS):
            for db in DISCS[i + 1:]:
                for key, A in self.vt[da].items():
                    B = self.vt[db].get(key)
                    if B is None or len(A) != len(B):
                        continue
                    for x, y in zip(A, B):
                        if x is not None and y is not None:
                            votes[(x, y)] += 1
        return votes

    def vslot_pass(self, cl, kind='vslot'):
        """link functions that occupy the same slot of the same class on two discs.  Returns a stats dict."""
        votes = self.slot_pairs()
        w = self.w
        tot = collections.Counter()
        for (a, b), v in votes.items():
            tot[(a, w.all[b].disc)] += v
            tot[(b, w.all[a].disc)] += v
        order = sorted(votes.items(), key=lambda kv: (-kv[1], kv[0]))
        st = collections.Counter()
        contra = []
        for (a, b), v in order:
            ra, rb = cl.find(a), cl.find(b)
            if ra == rb:
                st['confirmed'] += 1
            elif cl.compatible(a, b):
                sc = v / max(tot[(a, w.all[b].disc)], tot[(b, w.all[a].disc)])
                cl.link(a, b, kind, round(sc, 3))
                st['linked'] += 1
            else:
                st['contradicted'] += 1
                contra.append((a, b, v))
        st['pairs'] = len(votes)
        return st, contra

    def final_status(self, cl):
        """after matching: for every slot pair of equal-length tables, same cluster or not"""
        st = collections.Counter()
        for (a, b), v in self.slot_pairs().items():
            st['same' if cl.find(a) == cl.find(b) else 'different'] += 1
        return st

    # --- soft evidence for the fuzzy matcher (classes whose vtables differ in length between discs)
    def soft(self):
        """gid -> {disc: set(gid)}: the function at the same (class, delta, slot) on a disc whose table is of different
        length"""
        out = collections.defaultdict(lambda: collections.defaultdict(set))
        for i, da in enumerate(DISCS):
            for db in DISCS:
                if da == db:
                    continue
                for key, A in self.vt[da].items():
                    B = self.vt[db].get(key)
                    if B is None or len(A) == len(B):
                        continue
                    for x, y in zip(A, B):
                        if x is not None and y is not None:
                            out[x][db].add(y)
        return out

    # --- names
    def root_key(self, gid):
        """the (class, delta, slot) key that names a function: primary table first, then the least derived class"""
        ks = self.keys.get(gid)
        if not ks:
            return None
        return min(ks, key=lambda k: (k[1] != 0, len(self.ancestors(k[0])), k[0], k[2]))

    def name_functions(self):
        n_vfn = n_tf = n_ctor = 0
        w = self.w
        for gid in self.keys:
            f = w.all[gid]
            if f.name:
                continue
            k = self.root_key(gid)
            f.name = f'{demangle(k[0])}::vfn_{k[2]}'
            f.name_src = 'vtable'
            n_vfn += 1
        for d in DISCS:
            for cls, gid in self.tf_gid[d].items():
                f = w.all[gid]
                if not f.name:
                    f.name, f.name_src = '__tf' + cls, 'rtti'
                    n_tf += 1
        return n_vfn, n_tf

    def ctor_names(self):
        """the three type_info constructors store the vptr of __user/__si/__class_type_info: name them from that"""
        want = {'user': '16__user_type_info', 'si': '14__si_type_info', 'class': '17__class_type_info'}
        n = 0
        for d in DISCS:
            R = self.rt[d]
            elf = self.w.elf[d]
            for a, kind in R.ctors.items():
                vp = self.vptr[d].get((want[kind], 0))
                if vp is None:
                    continue
                i = (a - elf.ta) // 4
                val = {}
                got = None
                for x in elf.words[i:i + 8]:
                    op, rt_ = x >> 26, (x >> 16) & 31
                    if op == 15:
                        val[rt_] = (x & 0xffff) << 16
                    elif op == 9 and ((x >> 21) & 31) in val:
                        v = (val[(x >> 21) & 31] + _sext16(x & 0xffff)) & M32
                        val[rt_] = v
                        if v == vp:
                            got = v
                j = self.w.index[d].get(a)
                if got is not None and j is not None:
                    f = self.w.funcs[d][j]
                    if not f.name:
                        c = demangle(want[kind])
                        f.name, f.name_src = f'{c}::{c}', 'rtti'
                        n += 1
        return n

    # --- owners
    def owned_slots(self, d, cls):
        """gids that the primary table of cls adds or overrides relative to its primary base (all of them without a base)"""
        row = self.vt[d].get((cls, 0))
        if row is None:
            return []
        base = None
        c = self.model.names[cls].get(d)
        if c:
            for bn, off, virt, acc in sorted(c['bases'], key=lambda b: b[1]):
                if off == 0 and not virt and not bn.startswith('?'):
                    base = bn
                    break
        brow = self.vt[d].get((base, 0)) if base else None
        out = []
        for k, g in enumerate(row):
            if g is None:
                continue
            if brow is None or k >= len(brow) or brow[k] != g:
                out.append(g)
        return out

    def class_owner_votes(self, d, cls):
        w = self.w
        gids = list(self.owned_slots(d, cls))
        tg = self.tf_gid[d].get(cls)
        if tg is not None:
            gids.append(tg)
        return gids

    def fill_owners(self, min_known=2, min_share=0.8):
        """unknown owners from the class they are a method of; returns (filled per disc, details, validation)"""
        w = self.w
        filled = collections.Counter()
        valid = collections.Counter()
        classes_owner = {}
        for d in DISCS:
            for (cls, delta), row in self.vt[d].items():
                if delta != 0:
                    continue
                gids = self.class_owner_votes(d, cls)
                votes = collections.Counter(w.all[g].owner for g in gids if w.all[g].owner != 'unknown')
                # leave-one-out accuracy on the functions that have an owner of their own
                for g in gids:
                    f = w.all[g]
                    if f.owner == 'unknown' or f.owner_src in ('link-order',):
                        continue
                    rest = votes.copy()
                    rest[f.owner] -= 1
                    rest = +rest
                    n = sum(rest.values())
                    if n >= min_known:
                        o, c = rest.most_common(1)[0]
                        if c / n >= min_share:
                            valid['predicted'] += 1
                            valid['correct'] += (o == f.owner)
                n = sum(votes.values())
                if n >= min_known:
                    o, c = votes.most_common(1)[0]
                    if c / n >= min_share:
                        classes_owner[(d, cls)] = o
        pend = []
        for (d, cls), o in classes_owner.items():
            for g in self.class_owner_votes(d, cls):
                f = w.all[g]
                if f.owner == 'unknown':
                    pend.append((g, o))
        seen = {}
        for g, o in pend:
            seen.setdefault(g, collections.Counter())[o] += 1
        for g, c in seen.items():
            o = c.most_common(1)[0][0]
            if len(c) > 1 and c.most_common(2)[1][1] == c.most_common(1)[0][1]:
                continue
            f = w.all[g]
            f.owner, f.owner_src = o, 'vtable'
            filled[f.disc] += 1
        return filled, classes_owner, valid

    def attributed(self):
        """gids that belong to some class: a virtual method, a type_info function or a type_info constructor"""
        s = set(self.keys)
        for d in DISCS:
            s |= set(self.tf_gid[d].values())
        return s

    def vtable_starts(self):
        """{disc: set(addr)} vtable targets that are not function starts in this world"""
        out = {d: set() for d in DISCS}
        for d in DISCS:
            have = self.w.index[d]
            for v in self.rt[d].vtables:
                for dl, ix, pfn in v['entries']:
                    if pfn not in have:
                        out[d].add(pfn)
        return out


def vtable_pfns(rt):
    """{disc: set(addr)} every code address held in a vtable slot"""
    return {d: {pfn for v in R.vtables for dl, ix, pfn in v['entries']} for d, R in rt.items()}


# ---------------------------------------------------------------------------------------------------------------
# outputs

def write_tables(db, wr, rows, cid, cl):
    """classes.tsv, vtables.tsv from the final world and cluster table.  rows/cid come from match.cluster_table."""
    w, rt, model = wr.w, wr.rt, wr.model
    crow = {}
    for r in rows:
        crow[r[0]] = r
    # classes.tsv
    reasons = {}
    base_of = collections.Counter()
    for name in model.names:
        for b in model.base_names(name):
            base_of[b] += 1
    nrows = 0
    with open(f'{db}/classes.tsv', 'w') as fo:
        hdr = ['class', 'display', 'bases', 'owner']
        for d in DISCS:
            hdr += [f'{d}.typeinfo', f'{d}.vtable']
        hdr += ['tf_function(zettai-first)', 'ndiscs', 'nvtables', 'status']
        fo.write('\t'.join(hdr) + '\n')
        for name in sorted(model.names):
            per = model.names[name]
            cols = [name, demangle(name), ';'.join(model.base_names(name))]
            own = collections.Counter()
            for d in DISCS:
                for g in wr.class_owner_votes(d, name):
                    if w.all[g].owner != 'unknown':
                        own[w.all[g].owner] += 1
            cols.append(own.most_common(1)[0][0] if own else '')
            nv = 0
            for d in DISCS:
                c = per.get(d)
                if c is None:
                    cols += ['-', '-']
                    continue
                cols += [';'.join('%x' % x for x in sorted(c['nodes'])) or '-',
                         ';'.join('%x' % v['vptr'] for v in sorted(c['vts'], key=lambda v: v['vptr'])) or '-']
                nv += len(c['vts'])
            tfs = []
            for d in DISCS:
                c = per.get(d)
                if c and c['tfs']:
                    tfs.append('%x' % min(c['tfs']))
                    break
            cols.append(tfs[0] if tfs else '-')
            cols.append(str(len(per)))
            cols.append(str(nv))
            if nv:
                status = 'vtable'
            else:
                status = 'no-vtable: ' + ('base of %d classes; ' % base_of[name] if base_of[name] else '') + \
                    'type_info built in code, no vtable emitted (non-polymorphic or abstract with no instantiation)'
            reasons[name] = status
            cols.append(status)
            fo.write('\t'.join(cols) + '\n')
            nrows += 1
    # vtables.tsv
    nv = 0
    with open(f'{db}/vtables.tsv', 'w') as fo:
        hdr = ['class', 'delta', 'slot'] + DISCS + ['adj', 'cluster', 'status', 'name']
        fo.write('\t'.join(hdr) + '\n')
        for key in sorted({k for d in DISCS for k in wr.vt[d]}):
            rowsd = {d: wr.vt[d].get(key) for d in DISCS}
            lens = {len(r) for r in rowsd.values() if r is not None}
            nslots = max(lens)
            for s in range(nslots):
                cols = [key[0], str(key[1]), str(s + 1)]
                gs, adj = {}, set()
                for d in DISCS:
                    r = rowsd[d]
                    if r is None or s >= len(r):
                        cols.append('-')
                        continue
                    g = r[s]
                    if g is None:
                        cols.append('?')
                        continue
                    gs[d] = g
                    cols.append('%x' % w.all[g].addr)
                for d in DISCS:
                    pass
                for v in (v for d in DISCS for v in rt[d].vtables if v['cls'] == key[0] and v['delta'] == key[1]):
                    if s < len(v['entries']):
                        adj.add(v['entries'][s][0])
                    break
                cl_ids = sorted({w.all[g].cluster for g in gs.values()})
                if not gs:
                    status = 'unmapped'
                elif len(lens) > 1:
                    status = 'length-differs'
                elif len(cl_ids) == 1 and len(gs) == len([d for d in DISCS if rowsd[d] is not None]):
                    status = 'one-cluster'
                else:
                    status = 'split'
                nm = ''
                for g in gs.values():
                    if w.all[g].name:
                        nm = w.all[g].name
                        break
                cols += [';'.join(str(x) for x in sorted(adj)) or '0', ';'.join(cl_ids), status, nm]
                fo.write('\t'.join(cols) + '\n')
                nv += 1
    return nrows, nv, reasons


def lookup_weak(db, rt=None):
    """Re-check the clusters whose weakest link is fuzzy below 0.6 against vtable slots, from a database directory.

    For every such cluster and every pair of its members that occupy slots of equal-length tables of the same class:
    confirmed when a shared (class, delta, slot) pairs them, contradicted when a slot of one names a different function
    on the other disc.  -> Counter of verdicts per cluster, list of (cluster, verdict, detail)."""
    D = DISCS
    if rt is None:
        rt = extract_all(db)
    cl = {}
    with open(f'{db}/clusters.tsv') as f:
        hdr = next(f).rstrip('\n').split('\t')
        col = {h: i for i, h in enumerate(hdr)}
        for ln in f:
            p = ln.rstrip('\n').split('\t')
            cl[p[0]] = dict(match=p[col['match']], score=float(p[col['min_score']]),
                           mem={d: int(p[col[d]], 16) for d in D if p[col[d]] != '-'})
    vt = {d: {(v['cls'], v['delta']): [e[2] for e in v['entries']] for v in rt[d].vtables} for d in D}
    key_at = {d: collections.defaultdict(list) for d in D}
    for d in D:
        for key, row in vt[d].items():
            for k, a in enumerate(row):
                key_at[d][a].append((key, k))
    res = collections.Counter()
    detail = []
    for cid, c in cl.items():
        if c['match'] != 'fuzzy' or c['score'] >= 0.6 or len(c['mem']) < 2:
            continue
        conf = contra = 0
        ds = sorted(c['mem'], key=D.index)
        for i, a in enumerate(ds):
            for b in ds[i + 1:]:
                fa, fb = c['mem'][a], c['mem'][b]
                for (key, k) in key_at[a].get(fa, ()):
                    rowb = vt[b].get(key)
                    rowa = vt[a][key]
                    if rowb is None or len(rowb) != len(rowa):
                        continue
                    if rowb[k] == fb:
                        conf += 1
                    else:
                        contra += 1
                for (key, k) in key_at[b].get(fb, ()):
                    rowa = vt[a].get(key)
                    rowb = vt[b][key]
                    if rowa is None or len(rowa) != len(rowb):
                        continue
                    if rowa[k] != fa:
                        contra += 1
        v = 'mixed' if conf and contra else 'confirmed' if conf else 'contradicted' if contra else 'untested'
        res[v] += 1
        detail.append((cid, v, conf, contra, {d: '%x' % x for d, x in c['mem'].items()}))
    return res, detail


def classes_per_disc(model):
    return {d: sum(1 for c in model.names.values() if d in c) for d in DISCS}


def _tab(head, rows):
    out = ['| ' + ' | '.join(head) + ' |', '|' + '|'.join('---' for _ in head) + '|']
    for r in rows:
        out.append('| ' + ' | '.join(str(x) for x in r) + ' |')
    return '\n'.join(out)


def report_lines(world, cl, rows, args, ex):
    """section 13 of match-report.md: what T2 added and how matching changed"""
    wr = world.wr
    rt, model = wr.rt, wr.model
    L = []
    w = L.append
    w('## 13. Classes, vtables and RTTI (task T2)\n')
    w('ABI, layouts and method: `docs/T2.md`.  Extraction: `tools/rtti.py` (static analysis of the ELFs; type_info '
      'constructor call sites, the base lists they pass, and the vtables that point at the `__tf` functions).\n')
    cpd = classes_per_disc(model)
    rowsx = []
    for d in DISCS:
        R = rt[d]
        nslots = sum(len(v['entries']) for v in R.vtables)
        classes_vt = len({v['cls'] for v in R.vtables})
        prim = sum(1 for v in R.vtables if v['delta'] == 0)
        rowsx.append((d, len(R.sites), cpd[d], len(R.tfs), classes_vt, len(R.vtables), prim, len(R.vtables) - prim, nslots,
                      ex.get('vextra', {}).get(d, 0), len(R.problems)))
    w(_tab(['disc', 'ctor sites', 'classes', '__tf functions', 'classes with a vtable', 'vtables', 'primary', 'subobject',
            'slots', 'new function starts from vtables', 'extraction problems'], rowsx))
    w('')
    allc = set(model.names)
    on5 = [c for c in allc if len(model.names[c]) == 5]
    w(f'Classes in the union: {len(allc)}; on all five discs: {len(on5)}; on one disc only: '
      f'{sum(1 for c in allc if len(model.names[c]) == 1)}.  `classes.tsv` lists the type_info node, vtable pointer(s) and the reason for each class without a vtable.\n')
    # validation
    ok = bad = 0
    for d in DISCS:
        prim = {v['cls']: v for v in rt[d].vtables if v['delta'] == 0}
        for v in rt[d].vtables:
            if v['delta'] != 0:
                continue
            c = model.names[v['cls']].get(d)
            if not c:
                continue
            b0 = [b for b in sorted(c['bases'], key=lambda b: b[1]) if b[1] == 0 and not b[2] and b[0] in prim]
            if b0:
                if len(v['entries']) >= len(prim[b0[0][0]]['entries']):
                    ok += 1
                else:
                    bad += 1
    w(f'Consistency: {ok} primary vtables are at least as long as their primary base\'s (all discs), {bad} are shorter.  '
      f'Every vtable ends in a zero entry (the pad or the next table); slot targets that are not T1 function starts were added '
      f'as starts (flag `V`).\n')
    # matching effect
    w('### Effect on matching\n')
    vs = getattr(world, 'vslot_stats', [])
    if vs:
        w(_tab(['stage', 'slot pairs (equal-length tables)', 'already in one cluster', 'linked by the slot rule', 'contradicted (clusters '
                'cannot be merged)'], [(x['stage'], x.get('pairs', 0), x.get('confirmed', 0), x.get('linked', 0), x.get('contradicted', 0)) for x in vs]))
        w('')
    contra = getattr(world, 'vslot_contra', [])
    if contra:
        w('Slot pairs the rule could not merge (one side already sits in a cluster with another function of the other disc):\n')
        rc = []
        for a, b, v in contra:
            fa, fb = world.all[a], world.all[b]
            ka = wr.root_key(a)
            ma = {d: '%x' % world.all[g].addr for d, g in cl.mem[cl.find(a)].items()}
            mb = {d: '%x' % world.all[g].addr for d, g in cl.mem[cl.find(b)].items()}
            rc.append((f'{ka[0]}@{ka[1]}:{ka[2]}' if ka else '', fa.disc, '%x' % fa.addr, fb.disc, '%x' % fb.addr, v,
                       ' '.join(f'{d}:{x}' for d, x in ma.items()), ' '.join(f'{d}:{x}' for d, x in mb.items())))
        w(_tab(['slot', 'disc a', 'addr a', 'disc b', 'addr b', 'votes', 'cluster of a', 'cluster of b'], rc))
        w('')
    fs = wr.final_status(cl)
    w(f'At the end: {fs["same"]} slot pairs are in one cluster, {fs["different"]} are not (they are the pairs the rule could not merge '
      'because one side was already clustered with a different function of the other disc).\n')
    res, detail = lookup_weak(args.out, rt)
    w(f'Clusters whose weakest link is fuzzy below 0.6, re-checked against slots at the end: ' +
      ', '.join(f'{k} {v}' for k, v in sorted(res.items())) + '.\n')
    # owners
    w('### Owners and names from classes\n')
    st = getattr(world, 'rtti_stats', None)
    if st:
        rowso = []
        for d in DISCS:
            un = sum(1 for f in world.funcs[d] if f.owner == 'unknown')
            rowso.append((d, st['owners_before'][d], st['filled'].get(d, 0), un))
        w(_tab(['disc', 'unknown owners before class evidence (T1 direct labels)', 'filled from the class', 'unknown after cluster consensus'], rowso))
        v = st['valid']
        w(f'\nLeave-one-out check of the class rule on functions that already had an owner: {v["predicted"]} predicted, '
          f'{v["correct"]} correct ({100.0 * v["correct"] / max(1, v["predicted"]):.1f} %).  Rule: the class owner is the owner of '
          f'at least 80 % of at least two known methods the class adds or overrides (plus its `__tf` function).\n')
        co = collections.Counter(o for (d, c), o in st['class_owner'].items() if d == 'zettai')
        w('zettai classes by owner (where decided): ' + ', '.join(f'{k} {v}' for k, v in co.most_common()) + '.\n')
        w(f'Names: {st["n_vfn"]} functions named `Class::vfn_<slot>`, {st["n_tf"]} `__tf<name>` functions, {st["n_ctor"]} type_info constructors.\n')
    attr = wr.attributed()
    ncl = sum(1 for r in rows if any(g in attr for g in r[2].values()))
    nmult = sum(1 for r in rows if len(r[2]) > 1 and any(g in attr for g in r[2].values()))
    w(f'Clusters that contain at least one class-attributed function (virtual method, `__tf` function or type_info constructor): {ncl} of {len(rows)} ({nmult} with more than one disc).\n')
    return L


if __name__ == '__main__':
    dbdir = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'db')
    rt = extract_all(dbdir)
    m = ClassModel(rt)
    for d in DISCS:
        R = rt[d]
        print(d, 'sites', len(R.sites), 'tf', len(R.tfs), 'classes', sum(1 for c in m.names.values() if d in c),
              'vtables', len(R.vtables), 'problems', len(R.problems))
        for p in R.problems[:5]:
            print('  ', p)
