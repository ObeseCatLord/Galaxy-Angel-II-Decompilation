#!/usr/bin/env python3
"""match.py: function inventory of the five Galaxy Angel II programs and the cross-disc matcher (plan task T1).

    python3 -I D/tools/match.py [--out D/db] [--thresh 0.55] [--margin 0.08]

Inputs (read only): P/extracted/<disc>/<ELF>, P/analysis/<disc>/functions.csv, S/configs/sdk-bindings*.json.
Outputs: D/db/functions-<disc>.tsv, clusters.tsv, data-<disc>.tsv, match-report.md (+ a few json side files).
"""
import argparse
import collections
import math
import os
import random
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ga2bin as G  # noqa: E402
import rtti  # noqa: E402

DISCS = G.DISC_ORDER
DISC_NO = {d: i for i, d in enumerate(DISCS)}
# family pairs first (97 % of the bodies agree there), then B<->C, then A<->B, then A<->C
PAIR_ORDER = [('zettai', 'mugen-2'), ('mugen-1', 'eigou-2'),
              ('mugen-1', 'eigou-1'), ('eigou-2', 'eigou-1'),
              ('zettai', 'mugen-1'), ('zettai', 'eigou-2'), ('mugen-2', 'mugen-1'), ('mugen-2', 'eigou-2'),
              ('zettai', 'eigou-1'), ('mugen-2', 'eigou-1')]
KIND_RANK = {'manual': 0, 'raw': 1, 'norm2': 2, 'norm1': 3, 'vslot': 4, 'table': 5, 'fuzzy': 6}
OWNER_RANK = {'sdk-binding': 5, 'string': 4, 'string-mixed': 3, 'ghidra-name': 4, 'string-kw': 2, 'vtable': 1.5, 'link-order': 1, '': 0}
NAME_RANK = {'sdk-binding': 4, 'ghidra': 3, 'assert-def': 2, 'rtti': 2, 'assert-inl': 1, 'vtable': 0.5, '': 0}


def log(*a):
    print(time.strftime('%H:%M:%S'), *a, file=sys.stderr, flush=True)


# ---------------------------------------------------------------------------------------------------------------
class World:
    """all functions of all discs under one global index"""

    def __init__(self, extra=None, quiet=False, vextra=None):
        self.elf, self.funcs, self.index, self.first, self.problems = {}, {}, {}, {}, []
        self.all = []
        self.wr = None
        extra = extra or {}
        vextra = vextra or {}
        for d in DISCS:
            t = time.time()
            elf, funcs, index = G.load_disc(d, extra.get(d, ()), vextra.get(d, ()))
            G.annotate(elf, funcs, None, G.load_bindings(d), self.problems)
            self.elf[d], self.funcs[d], self.index[d] = elf, funcs, index
            self.first[d] = len(self.all)
            for f in funcs:
                f.gid = len(self.all)
                self.all.append(f)
            if not quiet:
                log(f'loaded {d}: {len(funcs)} functions {time.time() - t:.1f}s')
        self.N = len(self.all)

    def disc_of(self, gid):
        return self.all[gid].disc

    def callees(self, f):
        b = self.first[f.disc]
        return [b + c for c in f.calls + f.tails + f.ptrs]

    def callers(self, f):
        b = self.first[f.disc]
        return [b + c for c in f.callers]


class Clusters:
    """union-find over global ids with the rule: never two functions of one disc in a cluster"""

    def __init__(self, world):
        self.w = world
        N = world.N
        self.parent = list(range(N))
        self.mem = {g: {world.all[g].disc: g} for g in range(N)}
        self.edges = []          # (a, b, kind, score)
        self.refused = collections.Counter()
        self.kinds = {}          # root -> weakest kind rank
        self.minscore = {}

    def find(self, x):
        p = self.parent
        while p[x] != x:
            p[x] = p[p[x]]
            x = p[x]
        return x

    def compatible(self, a, b):
        ra, rb = self.find(a), self.find(b)
        return ra != rb and not (self.mem[ra].keys() & self.mem[rb].keys())

    def link(self, a, b, kind, score=1.0):
        ra, rb = self.find(a), self.find(b)
        if ra == rb:
            return False
        ma, mb = self.mem[ra], self.mem[rb]
        if ma.keys() & mb.keys():
            self.refused[kind] += 1
            return False
        if len(ma) < len(mb):
            ra, rb, ma, mb = rb, ra, mb, ma
        self.parent[rb] = ra
        ma.update(mb)
        del self.mem[rb]
        rk = max(KIND_RANK[kind], self.kinds.get(ra, 0), self.kinds.get(rb, 0))
        self.kinds[ra] = rk
        self.minscore[ra] = min(score, self.minscore.get(ra, 9), self.minscore.get(rb, 9))
        self.edges.append((a, b, kind, score))
        return True

    def size_disc(self, g):
        return len(self.mem[self.find(g)])


def hash_pass(world, cl, attr, kind):
    """link functions with equal hash that are unique on both sides (per disc pair, in PAIR_ORDER)"""
    by = {}
    for d in DISCS:
        m = collections.defaultdict(list)
        for f in world.funcs[d]:
            m[getattr(f, attr)].append(f.gid)
        by[d] = m
    n0 = len(cl.edges)
    for a, b in PAIR_ORDER:
        mb = by[b]
        for h, la in by[a].items():
            if len(la) == 1:
                lb = mb.get(h)
                if lb is not None and len(lb) == 1:
                    cl.link(la[0], lb[0], kind, 1.0)
    return len(cl.edges) - n0


def wj(da, db):
    """weighted Jaccard of two {key: weight} dicts (both empty -> None)"""
    if not da and not db:
        return None
    common = 0.0
    for k, w in da.items():
        v = db.get(k)
        if v is not None:
            common += min(w, v)
    tot = sum(da.values()) + sum(db.values()) - common
    return common / tot if tot > 0 else 0.0


class Scorer:
    W = dict(callee=3.0, caller=2.0, strs=3.0, const=1.5, gram=2.0, hashed=3.0, size=1.0, adj=2.5, stack=0.5, tab=3.0)

    def __init__(self, world, cl):
        self.w, self.cl = world, cl
        # idf-like weights for strings and constants: rarer = heavier
        dfs, dfc = collections.Counter(), collections.Counter()
        for f in world.all:
            for s in set(f.strs):
                dfs[s] += 1
            for c in set(f.consts) | set(('f', x) for x in f.floats):
                dfc[c] += 1
        self.sw = {k: 1.0 / (1.0 + math.log(max(1.0, v / 5.0))) for k, v in dfs.items()}
        self.cw = {k: 1.0 / (1.0 + math.log(max(1.0, v / 5.0))) for k, v in dfc.items()}
        self.strd, self.cond = {}, {}
        for f in world.all:
            self.strd[f.gid] = {s: self.sw[s] for s in set(f.strs)}
            self.cond[f.gid] = {c: self.cw[c] for c in set(f.consts) | set(('f', x) for x in f.floats)}
        self.reset()

    def reset(self):
        self.cal, self.cer = {}, {}

    def callee_keys(self, g):
        r = self.cal.get(g)
        if r is None:
            f, w = self.w.all[g], self.w
            r = {}
            for h in w.callees(f):
                k = self.cl.find(h)
                wt = 1.0 / (1.0 + math.log(1.0 + len(w.all[h].callers)))
                if r.get(k, 0) < wt:
                    r[k] = wt
            self.cal[g] = r
        return r

    def caller_keys(self, g):
        r = self.cer.get(g)
        if r is None:
            f, w = self.w.all[g], self.w
            r = {}
            for h in w.callers(f):
                k = self.cl.find(h)
                wt = 1.0 / (1.0 + math.log(1.0 + len(w.all[h].callers)))
                if r.get(k, 0) < wt:
                    r[k] = wt
            self.cer[g] = r
        return r

    def score(self, a, b, tab=0.0):
        """-> (score, ctx) for global ids a, b of different discs"""
        w, cl = self.w, self.cl
        fa, fb = w.all[a], w.all[b]
        parts = []
        ctx = 0.0
        c = wj(self.callee_keys(a), self.callee_keys(b))
        if c is not None:
            parts.append((self.W['callee'], c))
            ctx = max(ctx, c)
        c = wj(self.caller_keys(a), self.caller_keys(b))
        if c is not None:
            parts.append((self.W['caller'], c))
            ctx = max(ctx, c)
        c = wj(self.strd[a], self.strd[b])
        if c is not None:
            parts.append((self.W['strs'], c))
            ctx = max(ctx, c)
        c = wj(self.cond[a], self.cond[b])
        if c is not None:
            parts.append((self.W['const'], c))
        ga, gb = fa.grams, fb.grams
        u = len(ga | gb)
        parts.append((self.W['gram'], len(ga & gb) / u if u else 1.0))
        if fa.norm2 == fb.norm2:
            h = 1.0
        elif fa.norm1 == fb.norm1:
            h = 0.8
        elif fa.shapesig == fb.shapesig:
            h = 0.5
        else:
            h = 0.0
        parts.append((self.W['hashed'], h))
        parts.append((self.W['size'], min(fa.ninstr, fb.ninstr) / max(1, max(fa.ninstr, fb.ninstr))))
        parts.append((self.W['stack'], 1.0 if fa.stack == fb.stack else 0.0))
        adj = 0.0
        for d in (-1, 1):
            ia, ib = fa.idx + d, fb.idx + d
            if 0 <= ia < len(w.funcs[fa.disc]) and 0 <= ib < len(w.funcs[fb.disc]):
                if cl.find(w.first[fa.disc] + ia) == cl.find(w.first[fb.disc] + ib):
                    adj += 0.5
        parts.append((self.W['adj'], adj))
        ctx = max(ctx, adj)
        if tab:
            parts.append((self.W['tab'], tab))
            ctx = max(ctx, tab)
        tw = sum(p[0] for p in parts)
        return sum(p[0] * p[1] for p in parts) / tw, ctx


def propagate(world, cl, thresh, margin, ctx_min, max_rounds=40, tables=None, only=None):
    """iterative fuzzy matching in cluster space; returns the number of links added per round"""
    sc = Scorer(world, cl)
    # indexes by hash and by (rare) string, per disc
    byh = {d: collections.defaultdict(list) for d in DISCS}
    bys = {d: collections.defaultdict(list) for d in DISCS}
    for f in world.all:
        byh[f.disc][f.norm1].append(f.gid)
        for s in set(f.strs):
            bys[f.disc][s].append(f.gid)
    hist = []
    for rnd in range(max_rounds):
        sc.reset()
        cand_edges = []
        t_round = time.time()
        for da in DISCS:
            for db in DISCS:
                if da == db:
                    continue
                best = {}
                for f in world.funcs[da]:
                    if only is not None and f.gid not in only:
                        continue
                    r = cl.find(f.gid)
                    mem = cl.mem[r]
                    if db in mem:
                        continue
                    cs = set()
                    for h in world.callees(f):
                        m = cl.mem[cl.find(h)].get(db)
                        if m is not None and len(world.all[m].callers) <= 25:
                            cs.update(world.callers(world.all[m]))
                    for h in world.callers(f):
                        m = cl.mem[cl.find(h)].get(db)
                        if m is not None:
                            fm = world.all[m]
                            if len(fm.calls) + len(fm.tails) + len(fm.ptrs) <= 40:
                                cs.update(world.callees(fm))
                    for d in (-1, 1):
                        i = f.idx + d
                        if 0 <= i < len(world.funcs[da]):
                            m = cl.mem[cl.find(world.first[da] + i)].get(db)
                            if m is not None:
                                j = world.all[m].idx - d
                                if 0 <= j < len(world.funcs[db]):
                                    cs.add(world.first[db] + j)
                    for s in set(f.strs):
                        lst = bys[db].get(s)
                        if lst is not None and len(lst) <= 12:
                            cs.update(lst)
                    lst = byh[db].get(f.norm1)
                    if lst is not None and len(lst) <= 40:
                        cs.update(lst)
                    if tables is not None:
                        cs.update(tables.candidates(f.gid, db))
                    scored = []
                    for g in cs:
                        if world.all[g].disc != db or g == f.gid:
                            continue
                        rg = cl.find(g)
                        if cl.mem[rg].keys() & mem.keys():
                            continue
                        tab = tables.score(f.gid, g) if tables is not None else 0.0
                        s, c = sc.score(f.gid, g, tab)
                        scored.append((s, c, g))
                    if not scored:
                        continue
                    scored.sort(reverse=True)
                    s1, c1, g1 = scored[0]
                    s2 = scored[1][0] if len(scored) > 1 else 0.0
                    best[f.gid] = (s1, c1, g1, s1 - s2)
                cand_edges.append((da, db, best))
        # mutual best
        bestmap = {(da, db): b for da, db, b in cand_edges}
        found = []
        for (da, db), b in bestmap.items():
            if DISC_NO[da] > DISC_NO[db]:
                continue
            rev = bestmap[(db, da)]
            for f, (s, c, g, mg) in b.items():
                r = rev.get(g)
                if r is None or r[2] != f:
                    continue
                if min(s, r[0]) >= thresh and min(c, r[1]) >= ctx_min and mg >= margin and r[3] >= margin:
                    found.append((min(s, r[0]), f, g))
        found.sort(reverse=True)
        added = 0
        for s, f, g in found:
            if cl.link(f, g, 'fuzzy', round(s, 3)):
                added += 1
        hist.append(added)
        log(f'  ({time.time() - t_round:.0f}s)  propagation round {rnd + 1}: {len(found)} mutual-best candidates, {added} linked')
        if not added:
            break
    return hist


# ---------------------------------------------------------------------------------------------------------------
# tables of code pointers (virtual tables, callback tables): pass 7

class Tables:
    """runs of function pointers in .data/.rodata; tables are paired by their already matched slots"""

    def __init__(self, world, cl):
        self.w, self.cl = world, cl
        self.tabs = {}      # disc -> list of (addr, stride, [gid or None])
        self.slot = {}      # gid -> list of (disc table index, slot)
        for d in DISCS:
            elf = world.elf[d]
            starts = {f.addr: f.gid for f in world.funcs[d]}
            out = []
            import struct
            for name in ('.data', '.rodata'):
                s = elf.sec.get(name)
                if not s:
                    continue
                words = struct.unpack_from('<%dI' % (s['size'] // 4), elf.b, s['off'])
                i = 0
                n = len(words)
                while i < n:
                    if words[i] in starts:
                        j = i
                        while j < n and (words[j] in starts or (words[j] == 0 and j + 1 < n and words[j + 1] in starts)):
                            j += 1
                        run = [starts.get(x) for x in words[i:j]]
                        real = [x for x in run if x is not None]
                        if len(real) >= 2:
                            out.append((s['addr'] + i * 4, run))
                        i = j
                    else:
                        i += 1
            self.tabs[d] = out
            for ti, (a, run) in enumerate(out):
                for k, g in enumerate(run):
                    if g is not None:
                        self.slot.setdefault(g, []).append((ti, k))
        self.pair_cache = {}

    def candidates(self, gid, db):
        out = []
        f = self.w.all[gid]
        for ti, k in self.slot.get(gid, ()):
            run = self.tabs[f.disc][ti][1]
            # tables of db that contain a function matched with another slot of this table
            for k2, g2 in enumerate(run):
                if g2 is None:
                    continue
                m = self.cl.mem[self.cl.find(g2)].get(db)
                if m is None:
                    continue
                for tj, kk in self.slot.get(m, ()):
                    run2 = self.tabs[db][tj][1]
                    j = kk + (k - k2)
                    if 0 <= j < len(run2) and run2[j] is not None:
                        out.append(run2[j])
        return out

    def score(self, a, b):
        """fraction of table neighbours of a and b that agree (matched to each other), 0 if none"""
        fa, fb = self.w.all[a], self.w.all[b]
        best = 0.0
        for ti, k in self.slot.get(a, ()):
            run = self.tabs[fa.disc][ti][1]
            for tj, kk in self.slot.get(b, ()):
                run2 = self.tabs[fb.disc][tj][1]
                agree = tot = 0
                for d in (-2, -1, 1, 2):
                    i, j = k + d, kk + d
                    if 0 <= i < len(run) and 0 <= j < len(run2) and run[i] is not None and run2[j] is not None:
                        tot += 1
                        if self.cl.find(run[i]) == self.cl.find(run2[j]):
                            agree += 1
                if tot:
                    best = max(best, agree / tot * (0.5 + 0.5 * (agree >= 1)) * (1.0 if len(run) == len(run2) else 0.8))
        return best


# ---------------------------------------------------------------------------------------------------------------
def prefix_splits(world, cl):
    """functions that exist as one body on one disc and as prefix + separate function on another: where the
    long body should be split on the disc that has it merged.  -> {disc: set(addr)}"""
    out = collections.defaultdict(set)
    jr = struct_pack_jr()
    free = {d: [f for f in world.funcs[d] if cl.size_disc(f.gid) < 5] for d in DISCS}
    for da in DISCS:
        # index candidate long bodies on the other discs by their first 24 bytes
        for db in DISCS:
            if da == db:
                continue
            idx = collections.defaultdict(list)
            for g in free[db]:
                if g.ninstr >= 8:
                    idx[g.nwb[:32]].append(g)
            for f in free[da]:
                if f.ninstr < 8 or f.nwb[-4:] != jr and f.nwb[-8:-4] != jr:
                    continue
                for g in idx.get(f.nwb[:32], ()):
                    if g.ninstr > f.ninstr + 3 and g.nwb.startswith(f.nwb) and cl.size_disc(g.gid) < 5:
                        # remainder starts at the first non-zero word after f
                        e = world.elf[db]
                        a = g.addr + len(f.nwb)
                        lim = g.addr + g.size
                        while a < lim and e.words[(a - e.ta) // 4] == 0:
                            a += 4
                        if a < lim:
                            out[db].add(a)
    return out


def struct_pack_jr():
    import struct
    return struct.pack('<I', 0x03e00008)


# ---------------------------------------------------------------------------------------------------------------
def build(world, args, report):
    cl = Clusters(world)
    passes = []
    for attr, kind in (('raw', 'raw'), ('norm2', 'norm2'), ('norm1', 'norm1')):
        n = hash_pass(world, cl, attr, kind)
        passes.append((kind, n))
        log(f'pass {kind}: {n} links, refused {cl.refused[kind]}')
    return cl, passes


def complete_pass(world, cl):
    """Identical-body leftovers: a cluster that lacks some discs and has exactly one compatible partner cluster
    (the partner also has the first as its only compatible one) with an equal body hash is joined.  This resolves the
    4 + 1 case of a duplicate-hash group where the last copy could not be told apart by context alone, but only
    because nothing else is left to pair it with."""
    n = 0
    for attr in ('norm2', 'norm1'):
        while True:
            byh = collections.defaultdict(set)
            for r, m in cl.mem.items():
                if len(m) < 5:
                    for g in m.values():
                        byh[getattr(world.all[g], attr)].add(r)
            partner = {}
            for h, rs in byh.items():
                rs = sorted(rs)
                if len(rs) < 2 or len(rs) > 12:
                    continue
                for r in rs:
                    comp = [q for q in rs if q != r and not (cl.mem[q].keys() & cl.mem[r].keys())]
                    partner.setdefault(r, set()).update(comp)
            done = 0
            for r, ps in partner.items():
                if r not in cl.mem or len(ps) != 1:
                    continue
                q = next(iter(ps))
                if q in cl.mem and partner.get(q) == {r}:
                    a = next(iter(cl.mem[r].values()))
                    b = next(iter(cl.mem[q].values()))
                    if cl.link(a, b, 'fuzzy', 0.5):
                        done += 1
            n += done
            if not done:
                break
    return n


class Combined:
    """Tables plus the soft class evidence of T2: the function at the same (class, delta, slot) on a disc whose vtable
    has a different length than ours (the class layout changed, so the slot is a hint and not a rule)"""
    SOFT = 0.35      # below ctx_min: never enough context on its own, only adds weight to the score

    def __init__(self, tabs, soft):
        self.tabs, self.soft = tabs, soft

    def candidates(self, gid, db):
        out = list(self.tabs.candidates(gid, db))
        out.extend(self.soft.get(gid, {}).get(db, ()))
        return out

    def score(self, a, b):
        s = self.tabs.score(a, b)
        sf = self.soft.get(a)
        if sf and b in sf.get(self.tabs.w.all[b].disc, ()):
            s = max(s, self.SOFT)
        return s


def finish(world, cl, args, passes):
    """post passes that need clusters: tables, class slots (T2), fuzzy propagation"""
    tabs = Tables(world, cl)
    log('tables: ' + ', '.join(f'{d} {len(tabs.tabs[d])}' for d in DISCS))
    wr = world.wr
    ev = tabs
    vst = []
    contra = []
    if wr is not None:
        st, contra = wr.vslot_pass(cl)
        vst.append(dict(st, stage='before fuzzy'))
        passes.append(('vslot', st['linked']))
        log(f'vslot pass: {dict(st)}')
        ev = Combined(tabs, wr.soft())
    hist = propagate(world, cl, args.thresh, args.margin, args.ctx, tables=ev)
    total = sum(hist)
    for _ in range(3 if wr is None else 4):
        c = complete_pass(world, cl)
        log(f'complete pass: {c} links')
        passes.append(('complete', c))
        v = 0
        if wr is not None:
            st, contra = wr.vslot_pass(cl)
            vst.append(dict(st, stage='after fuzzy'))
            log(f'vslot pass: {dict(st)}')
            passes.append(('vslot', st['linked']))
            v = st['linked']
        if not c and not v:
            break
        h2 = propagate(world, cl, args.thresh, args.margin, args.ctx, tables=ev)
        hist += [0] + h2
        total += sum(h2)
    passes.append(('fuzzy', total))
    world.vslot_stats = vst
    world.vslot_contra = contra if wr is not None else []
    return tabs, hist


def cluster_table(world, cl):
    """stable cluster ids and attribute consensus"""
    roots = [r for r in cl.mem]
    # order: by the address of the first member in the preferred disc order
    pref = ['eigou-1', 'zettai', 'mugen-1', 'mugen-2', 'eigou-2']

    def keyf(r):
        m = cl.mem[r]
        for d in pref:
            if d in m:
                return (pref.index(d), world.all[m[d]].addr)
        return (9, 0)
    roots.sort(key=keyf)
    cid = {r: 'C%05d' % i for i, r in enumerate(roots)}
    rows = []
    stats = collections.Counter()
    for r in roots:
        m = cl.mem[r]
        owners, names = collections.Counter(), collections.Counter()
        osrc, nsrc = {}, {}
        for d, g in m.items():
            f = world.all[g]
            if f.owner != 'unknown':
                owners[f.owner] += OWNER_RANK[f.owner_src]
                osrc[f.owner] = max(osrc.get(f.owner, ''), f.owner_src, key=lambda x: OWNER_RANK[x])
            if f.name:
                names[f.name] += NAME_RANK[f.name_src] * 10 + 1
                nsrc[f.name] = max(nsrc.get(f.name, ''), f.name_src, key=lambda x: NAME_RANK[x])
        owner = owners.most_common(1)[0][0] if owners else 'unknown'
        name = names.most_common(1)[0][0] if names else ''
        if len(owners) > 1:
            stats['owner_conflict'] += 1
        if len(names) > 1:
            stats['name_conflict'] += 1
        rk = cl.kinds.get(r, 0)
        kind = [k for k, v in KIND_RANK.items() if v == rk][0] if len(m) > 1 else 'single'
        rows.append((cid[r], r, m, owner, osrc.get(owner, ''), name, nsrc.get(name, ''), kind,
                     cl.minscore.get(r, 1.0) if len(m) > 1 else 0.0))
    # push consensus back to members
    for cidx, r, m, owner, osr, name, nsr, kind, score in rows:
        for d, g in m.items():
            f = world.all[g]
            f.cluster = cidx
            f.kind, f.score = kind, score
            if f.owner == 'unknown' and owner != 'unknown':
                f.owner, f.owner_src = owner, 'cluster'
            if not f.name and name:
                f.name, f.name_src = name, 'cluster'
    return rows, stats, cid


# ---------------------------------------------------------------------------------------------------------------
def data_map(world, cl, rows):
    """step 6: pair the absolute data addresses referenced at the same instruction position of matched bodies"""
    votes = collections.Counter()
    for cidx, r, m, *_ in rows:
        if len(m) < 2:
            continue
        discs = sorted(m, key=lambda d: DISC_NO[d])
        for i, da in enumerate(discs):
            fa = world.all[m[da]]
            for db in discs[i + 1:]:
                fb = world.all[m[db]]
                if fa.shapesig != fb.shapesig or fa.dataref_pos != fb.dataref_pos or not fa.data:
                    continue
                pa = sorted(zip(fa.dataref_pos, fa.data))
                pb = sorted(zip(fb.dataref_pos, fb.data))
                lvl = 2 if fa.norm2 == fb.norm2 else 1
                for (_, x), (_, y) in zip(pa, pb):
                    votes[(da, x, db, y)] += lvl
    # union-find over (disc, addr)
    parent = {}
    members = {}

    def find(x):
        parent.setdefault(x, x)
        members.setdefault(x, {x[0]: x[1]})
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    refused = 0
    contradictions = collections.Counter()
    for (da, x, db, y), v in sorted(votes.items(), key=lambda kv: -kv[1]):
        ra, rb = find((da, x)), find((db, y))
        if ra == rb:
            continue
        ma, mb = members[ra], members[rb]
        if ma.keys() & mb.keys():
            refused += 1
            contradictions[(da, x, db, y)] += v
            continue
        if len(ma) < len(mb):
            ra, rb, ma, mb = rb, ra, mb, ma
        parent[rb] = ra
        ma.update(mb)
        del members[rb]
    # every referenced address gets a global
    refs = collections.defaultdict(set)   # (disc, addr) -> cluster ids
    for cidx, r, m, *_ in rows:
        for d, g in m.items():
            for a in world.all[g].data:
                refs[(d, a)].add(cidx)
    for k in refs:
        find(k)
    roots = sorted({find(k) for k in refs}, key=lambda x: (DISC_NO[x[0]], x[1]))
    gid = {}
    glob = []
    for i, r in enumerate(roots):
        gid[r] = 'D%05d' % i
        glob.append((gid[r], dict(members[r])))
    where = {}
    for gname, mm in glob:
        for d, a in mm.items():
            where[(d, a)] = gname
    return glob, where, refs, refused, votes, contradictions


def data_rows(world, glob, where, refs, disc):
    elf = world.elf[disc]
    addrs = sorted(a for (d, a) in refs if d == disc)
    gm = {g: m for g, m in glob}
    out = []
    for k, a in enumerate(addrs):
        sec = elf.section_of(a) or '?'
        s = elf.cstring(a) if sec in ('.rodata', '.data', '.sdata') else None
        if s is not None:
            size, kind = len(s) + 1, 'str'
        else:
            nxt = None
            for b in addrs[k + 1:k + 2]:
                nxt = b
            size = min(nxt - a, 4096) if nxt is not None and elf.section_of(nxt) == sec else 0
            kind = 'gap'
        g = where[(disc, a)]
        m = gm[g]
        cl = sorted(refs[(disc, a)])
        out.append((g, a, sec, kind, size, len(cl), ';'.join(cl[:8]), [m.get(d) for d in DISCS]))
    return out


def struct_stats(world, rows):
    """for matched pairs with the same instruction shape: how often do load/store offsets differ"""
    pair = collections.defaultdict(lambda: [0, 0, 0, 0])   # (famA,famB) -> pairs, memops, differing, identical-body pairs
    perfunc = []
    for cidx, r, m, owner, *_ in rows:
        discs = sorted(m, key=lambda d: DISC_NO[d])
        for i, da in enumerate(discs):
            fa = world.all[m[da]]
            for db in discs[i + 1:]:
                fb = world.all[m[db]]
                if fa.shapesig != fb.shapesig:
                    continue
                key = tuple(sorted((G.FAMILY[da], G.FAMILY[db])))
                st = pair[key]
                st[0] += 1
                if fa.norm2 == fb.norm2:
                    st[3] += 1
                if len(fa.memlist) != len(fb.memlist):
                    continue
                diff = 0
                for x, y in zip(fa.memlist, fb.memlist):
                    if x[0] == y[0]:
                        st[1] += 1
                        if x[3] != y[3]:
                            st[2] += 1
                            diff += 1
                if diff:
                    perfunc.append((diff, len(fa.memlist), cidx, da, hex(fa.addr), db, hex(fb.addr), fa.name or fb.name, owner))
    perfunc.sort(reverse=True)
    return pair, perfunc


# ---------------------------------------------------------------------------------------------------------------
def legacy_baseline(world):
    """share.py's normalised figures on share.py's own function sets, and per disc the functions whose body hash is
    present on all five discs"""
    sets, fl = {}, {}
    for d in DISCS:
        g = G.read_ghidra(d, world.elf[d].ta, world.elf[d].te)
        fl[d] = G.legacy_functions(world.elf[d], g)
        sets[d] = {x[3] for x in fl[d]}
    allfive = set.intersection(*sets.values())
    res = {}
    for d in DISCS:
        n = sum(1 for x in fl[d] if x[3] in allfive)
        b = sum(x[1] for x in fl[d] if x[3] in allfive)
        res[d] = (n, len(fl[d]), b, sum(x[1] for x in fl[d]))
    union = collections.Counter()
    size = {}
    for d in DISCS:
        for x in fl[d]:
            size[x[3]] = x[1]
        for h in sets[d]:
            union[h] += 1
    bodies5 = sum(1 for h, c in union.items() if c == 5)
    bytes5 = sum(size[h] for h, c in union.items() if c == 5)
    return res, bodies5, bytes5


def vkeys(world, f):
    wr = world.wr
    if wr is None:
        return ''
    ks = wr.keys.get(f.gid)
    if not ks:
        return ''
    return ';'.join(f'{c}@{d}:{sl}' for c, d, sl in sorted(ks)[:6]) + (';...' if len(ks) > 6 else '')


def cluster_vclass(world, m):
    """[vclass, nvkeys]: the class slot that names the cluster (most common root key over its members) and how many keys"""
    wr = world.wr
    if wr is None:
        return ['', '0']
    c = collections.Counter()
    allk = set()
    for g in m.values():
        k = wr.root_key(g)
        if k:
            c[k] += 1
            allk.update(wr.keys[g])
    if not c:
        tf = [d for d in m if any(m[d] == v for v in wr.tf_gid[d].values())]
        return ['', '0']
    k = c.most_common(1)[0][0]
    return [f'{k[0]}@{k[1]}:{k[2]}', str(len(allk))]


def write_outputs(world, cl, rows, cid, passes, hist, args, extra):
    out = args.out
    os.makedirs(out, exist_ok=True)
    # functions-<disc>.tsv
    for d in DISCS:
        elf = world.elf[d]
        with open(f'{out}/functions-{d}.tsv', 'w') as fo:
            fo.write('\t'.join(['addr', 'end', 'size', 'instrs', 'starts', 'raw', 'norm1', 'norm2', 'shape', 'stack',
                                'callees', 'callers', 'ptrs', 'strings', 'consts', 'data', 'owner', 'owner_src',
                                'name', 'name_src', 'inl_names', 'srcfiles', 'ghidra', 'cluster', 'match', 'score', 'vkeys']) + '\n')
            for f in world.funcs[d]:
                base = world.first[d]
                fl = ''.join(n for b, n in G.FLAG_NAMES if f.flags & b)
                cal = ';'.join('%x' % world.all[base + c].addr for c in f.calls + f.tails)
                cer = ';'.join('%x' % world.all[base + c].addr for c in sorted(f.callers))
                pt = ';'.join('%x' % world.all[base + c].addr for c in f.ptrs)
                strs = '|'.join(sorted(set(s.replace('\t', ' ').replace('\n', ' ') for s in f.strs)))
                consts = ';'.join(sorted(set('%x' % c for c in f.consts) | set('f%x' % c for c in f.floats)))
                data = ';'.join('%x' % a for a in f.data)
                fo.write('\t'.join([
                    '%x' % f.addr, '%x' % (f.addr + f.size), str(f.size), str(f.ninstr), fl, f.raw[:12], f.norm1[:12],
                    f.norm2[:12], f.shapesig[:8], str(f.stack), cal, cer, pt, strs, consts, data, f.owner, f.owner_src,
                    f.name, f.name_src, ';'.join(f.inl_names), ';'.join(f.srcfiles), f.ghidra_name, f.cluster, f.kind,
                    '%.3f' % f.score, vkeys(world, f)]) + '\n')
    with open(f'{out}/clusters.tsv', 'w') as fo:
        fo.write('\t'.join(['cluster', 'name_hint', 'name_src', 'owner', 'owner_src', 'ndiscs'] + DISCS +
                           ['size_max', 'match', 'min_score', 'vclass', 'nvkeys']) + '\n')
        for cidx, r, m, owner, osr, name, nsr, kind, score in rows:
            sz = max(world.all[g].size for g in m.values())
            fo.write('\t'.join([cidx, name, nsr, owner, osr, str(len(m))] +
                               [('%x' % world.all[m[d]].addr) if d in m else '-' for d in DISCS] +
                               [str(sz), kind, '%.3f' % score] + cluster_vclass(world, m)) + '\n')


# ---------------------------------------------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'db'))
    ap.add_argument('--thresh', type=float, default=0.50)
    ap.add_argument('--margin', type=float, default=0.06)
    ap.add_argument('--ctx', type=float, default=0.40)
    ap.add_argument('--no-split', action='store_true')
    ap.add_argument('--no-rtti', action='store_true', help='skip the class/vtable evidence of T2 (reproduces T1)')
    args = ap.parse_args()
    t0 = time.time()
    world = World()
    extra = {}
    cl, passes = build(world, args, None)
    split_info = {}
    if not args.no_split:
        sp = prefix_splits(world, cl)
        if any(sp.values()):
            split_info = {d: sorted(v) for d, v in sp.items()}
            log('start splits inferred: ' + ', '.join(f'{d} {len(v)}' for d, v in sp.items()))
    vextra = {}
    if not args.no_rtti:
        # T2: every code word held in a vtable slot is a function start (leaf methods without a prologue are invisible to the
        # pointer scan); the extraction only needs the type_info functions, which are ordinary J/P starts
        wr0 = rtti.WorldRtti(world, rtti.extract_all(world=world))
        vextra = wr0.vtable_starts()
        log('vtable slot targets that were not starts: ' + ', '.join(f'{d} {len(v)}' for d, v in vextra.items()))
    if split_info or any(vextra.values()):
        world = World(extra={d: list(v) for d, v in split_info.items()}, quiet=True, vextra={d: sorted(v) for d, v in vextra.items()})
        cl, passes = build(world, args, None)
    if not args.no_rtti:
        rt = rtti.extract_all(world=world)
        wr = rtti.WorldRtti(world, rt)
        world.wr = wr
        for d in DISCS:
            for p in rt[d].problems:
                world.problems.append('rtti: ' + p)
        n_ctor = wr.ctor_names()
        n_vfn, n_tf = wr.name_functions()
        owners_before = {d: sum(1 for f in world.funcs[d] if f.owner == 'unknown') for d in DISCS}
        filled, cown, valid = wr.fill_owners()
        log(f'rtti: named {n_vfn} vfn, {n_tf} tf, {n_ctor} ctors; owners filled {dict(filled)}; leave-one-out {dict(valid)}')
        world.rtti_stats = dict(n_vfn=n_vfn, n_tf=n_tf, n_ctor=n_ctor, owners_before=owners_before, filled=filled,
                                class_owner=cown, valid=valid, vextra={d: len(v) for d, v in vextra.items()})
    tabs, hist = finish(world, cl, args, passes)
    rows, cstats, cid = cluster_table(world, cl)
    glob, where, refs, drefused, votes, contra = data_map(world, cl, rows)
    if world.wr is not None:
        os.makedirs(args.out, exist_ok=True)
        nc, nv, reasons = rtti.write_tables(args.out, world.wr, rows, cid, cl)
        world.class_reasons = reasons
        log(f'classes.tsv {nc} rows, vtables.tsv {nv} rows')
    log(f'clusters {len(rows)}, data globals {len(glob)}, {time.time() - t0:.0f}s')
    import report
    report.write(world, cl, rows, cid, passes, hist, args, dict(cstats=cstats, glob=glob, where=where, refs=refs,
                 drefused=drefused, votes=votes, contra=contra, split=split_info, tabs=tabs))


if __name__ == '__main__':
    main()
