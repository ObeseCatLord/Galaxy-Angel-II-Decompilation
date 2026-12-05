"""scream_match.py: match the release SCREAM.IRX (stripped) to the debug SCREAM_D.IRX (symbols) structurally.

Both are relocatable MIPS-I modules of the same source (identical .rodata/.data sizes and relocation counts, same bss
size, identical import tables) but the debug text is twice the size (-O0 against -O2), so instruction hashes cannot
match; T1's hash passes are run once for the record (hash_baseline).  The matcher:
  1. seeds from structure: .data pointer tables at the same data offset (command table, others), the export table
     slots, the entry point;
  2. then scores candidate pairs by TF-IDF cosine over layout-independent tokens (data/rodata/bss references by
     section-relative offset, imported functions by (library, ordinal), non-trivial constants, and the
     already-matched callees/callers), accepting mutual-best pairs with a margin, and iterating;
  3. validates itself by hiding a random half of the seeds (they stay ground truth) and counting what the scorer
     recovers, per score band.
Usage: python3 -I scream_match.py <SCREAM.IRX> <SCREAM_D.IRX> <out-dir> [--ee-hash-module <path to ga2bin dir>]
"""
import collections
import math
import os
import random
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from iop.irx import Irx, R_MIPS_32          # noqa: E402
from iop.funcs import Module                 # noqa: E402


def hash_baseline(rel, dbg, ga2bin_dir):
    """Number of release functions with an identical T1 normalised hash in the debug module (expected ~0)."""
    sys.path.insert(0, ga2bin_dir)
    import ga2bin   # T1 module; read-only use of legacy_norm_hash (works on any word list)
    import hashlib
    import struct
    out = {}
    hd = collections.defaultdict(list)
    for f in dbg.fns:
        hd[ga2bin.legacy_norm_hash(f.words)].append(f)
    raw = collections.defaultdict(list)
    for f in dbg.fns:
        raw[hashlib.sha1(struct.pack('<%dI' % len(f.words), *f.words)).hexdigest()].append(f)
    n_norm = sum(1 for f in rel.fns if ga2bin.legacy_norm_hash(f.words) in hd)
    n_raw = sum(1 for f in rel.fns if hashlib.sha1(struct.pack('<%dI' % len(f.words), *f.words)).hexdigest() in raw)
    return dict(release_functions=len(rel.fns), raw_hash_equal=n_raw, t1_norm_hash_equal=n_norm)


def seeds(rel, dbg):
    """-> {release_start: (debug_start, source)}: structural pairs; conflicts dropped."""
    pairs = {}

    def add(r, d, src):
        if r in rel.fstart and d in dbg.fstart:
            pairs.setdefault(r, set()).add((d, src))
    ri, di = rel.irx, dbg.irx
    # same data/rodata offset pointer slots
    for a, t in ri.relocs.items():
        if t == R_MIPS_32 and a >= rel.text_size:
            k = rel.key(a)
            da = {'R': dbg.ro[0], 'D': dbg.da[0]}.get(k[0])
            if da is None:
                continue
            a2 = da + k[1]
            if di.relocs.get(a2) == R_MIPS_32:
                add(ri.word(a), di.word(a2), 'ptr-%s+%x' % (k[0], k[1]))
    # export tables: same slot
    for (k1, n1, v1, e1, o1), (k2, n2, v2, e2, o2) in zip([t for t in ri.tables() if t[0] == 'export'],
                                                          [t for t in di.tables() if t[0] == 'export']):
        for (i, a), (j, b) in zip(e1, e2):
            add(a, b, 'export#%d' % i)
    add(ri.mod_entry, di.mod_entry, 'entry')
    out = {}
    for r, s in pairs.items():
        ds = {d for d, _ in s}
        if len(ds) == 1:
            d = next(iter(ds))
            out[r] = (d, ','.join(sorted(src for _, src in s))[:60])
    # one-to-one only
    cnt = collections.Counter(d for d, _ in out.values())
    return {r: v for r, v in out.items() if cnt[v[0]] == 1}


class Features:
    def __init__(self, mod):
        self.mod = mod
        self.tok = {}
        for f in mod.fns:
            c = collections.Counter()
            for k in f.refs:
                c['ref:%s:%x' % k] += 1
            for lib, num in f.imports:
                c['imp:%s:%d' % (lib, num)] += 1
            for kind, v in f.consts:
                if kind in (9, 13, 8, 12, 10, 11, 'H'):
                    if kind == 'H' and v in (0, 1, 2):
                        continue
                    c['k:%s:%d' % (kind if kind in (12,) else 'v', v)] += 1
            self.tok[f.start] = c


def score_all(rel, dbg, fr, fd, known, hidden=()):
    """TF-IDF cosine over base tokens plus matched-neighbour tokens."""
    # token ids shared across both modules
    cid = {r: i for i, (r, d) in enumerate(sorted(known.items()))}      # cluster id per known pair
    d2c = {d: cid[r] for r, (d, _) in known.items()}
    toks_r, toks_d = {}, {}
    for f in rel.fns:
        c = collections.Counter(fr.tok[f.start])
        for kind, t in f.calls:
            if kind == 'F' and t in known and t in rel.fstart:
                c['callee:%d' % cid[t]] += 1
        toks_r[f.start] = c
    for f in dbg.fns:
        c = collections.Counter(fd.tok[f.start])
        for kind, t in f.calls:
            if kind == 'F' and t in d2c:
                c['callee:%d' % d2c[t]] += 1
        toks_d[f.start] = c
    # callers: a function called by matched function X has token 'caller:X'
    for f in rel.fns:
        if f.start in known:
            for kind, t in f.calls:
                if kind == 'F' and t in toks_r:
                    toks_r[t]['caller:%d' % cid[f.start]] += 1
    for f in dbg.fns:
        if f.start in d2c:
            for kind, t in f.calls:
                if kind == 'F' and t in toks_d:
                    toks_d[t]['caller:%d' % d2c[f.start]] += 1
    df = collections.Counter()
    for c in list(toks_r.values()) + list(toks_d.values()):
        for t in c:
            df[t] += 1
    N = len(toks_r) + len(toks_d)
    w = {t: math.log(1 + N / n) for t, n in df.items()}

    def vec(c):
        v = {t: (1 + math.log(n)) * w[t] for t, n in c.items() if n > 0}
        return v, math.sqrt(sum(x * x for x in v.values()))
    vr = {s: vec(c) for s, c in toks_r.items()}
    vd = {s: vec(c) for s, c in toks_d.items()}
    inv = collections.defaultdict(list)
    for s, (v, n) in vd.items():
        for t in v:
            inv[t].append(s)
    scores = {}
    for s, (v, n) in vr.items():
        if n == 0:
            continue
        acc = collections.defaultdict(float)
        for t, x in v.items():
            if len(inv[t]) > 25:
                continue
            for d in inv[t]:
                acc[d] += x * vd[d][0][t]
        for d, dot in acc.items():
            nd = vd[d][1]
            if nd:
                scores[(s, d)] = dot / (n * nd)
    return scores


def propagate(rel, dbg, fr, fd, seed, rounds=12, thr=0.55, margin=1.25, log=None):
    known = {r: (d, 'A', 0.0, 0) for r, (d, _) in seed.items()}
    # stages: strong (B/C), then weak (W: score 0.35-0.55, margin 1.5)
    stage, thr0, margin0 = 'S', thr, margin
    rd = 0
    while rd < rounds * 2:
        rd += 1
        thr, margin = (thr0, margin0) if stage == 'S' else (0.35, 1.5)
        scores = score_all(rel, dbg, fr, fd, {r: (d, s) for r, (d, *s) in known.items()})
        best_r, best_d = {}, {}
        for (r, d), sc in scores.items():
            if r in known or any(d == v[0] for v in known.values()):
                continue
            best_r.setdefault(r, []).append((sc, d))
            best_d.setdefault(d, []).append((sc, r))
        for l in list(best_r.values()) + list(best_d.values()):
            l.sort(reverse=True)
        added = 0
        take = {}
        for r, l in best_r.items():
            sc, d = l[0]
            sec_r = l[1][0] if len(l) > 1 else 0.0
            ld = best_d[d]
            if ld[0][1] != r:
                continue
            sec_d = ld[1][0] if len(ld) > 1 else 0.0
            if sc >= thr and sc >= margin * max(sec_r, sec_d):
                take[r] = (d, sc)
        for r, (d, sc) in take.items():
            tier = 'W' if stage == 'W' else ('B' if rd == 1 and sc >= 0.8 else 'C')
            known[r] = (d, tier, sc, rd)
            added += 1
        if log:
            log('round %d%s: +%d (total %d)' % (rd, stage, added, len(known)))
        if not added:
            if stage == 'S':
                stage = 'W'
            else:
                break
    return known


def run(rel_path, dbg_path, outdir, ga2bin_dir=None, seed_hidden_frac=0.5, rng_seed=1):
    rel, dbg = Module(Irx(rel_path), False), Module(Irx(dbg_path), True)
    for m in (rel, dbg):
        m.fstart = {f.start: f for f in m.fns}
    log = lambda s: print(s, flush=True)
    sd = seeds(rel, dbg)
    fr, fd = Features(rel), Features(dbg)
    res = dict(release=len(rel.fns), debug=len(dbg.fns), debug_named=sum(1 for f in dbg.fns if f.name), seeds=len(sd))
    if ga2bin_dir:
        res['hash'] = hash_baseline(rel, dbg, ga2bin_dir)
    # validation: hide part of the seeds
    rnd = random.Random(rng_seed)
    keys = sorted(sd)
    rnd.shuffle(keys)
    hidden = set(keys[:int(len(keys) * seed_hidden_frac)])
    visible = {r: v for r, v in sd.items() if r not in hidden}
    got = propagate(rel, dbg, fr, fd, visible, log=log)
    val = collections.defaultdict(lambda: [0, 0])      # band -> [right, total] among hidden seeds
    for r in hidden:
        if r in got and got[r][1] != 'A':
            band = ('weak ' if got[r][1] == 'W' else '') + ('>=0.9' if got[r][2] >= 0.9 else '0.7-0.9' if got[r][2] >= 0.7 else '0.55-0.7' if got[r][2] >= 0.55 else '0.35-0.55')
            val[band][1] += 1
            val[band][0] += got[r][0] == sd[r][0]
    res['validation'] = dict(hidden=len(hidden), recovered=sum(v[1] for v in val.values()),
                             bands={k: v for k, v in val.items()})
    # also: of ALL non-seed assignments in the validation run, how many agree with the full-seed run (consistency)
    full = propagate(rel, dbg, fr, fd, sd, log=log)
    res['full'] = collections.Counter(v[1] for v in full.values())
    return rel, dbg, sd, full, res


if __name__ == '__main__':
    import json
    rel_path, dbg_path, outdir = sys.argv[1:4]
    ga = sys.argv[sys.argv.index('--ga2bin') + 1] if '--ga2bin' in sys.argv else None
    rel, dbg, sd, full, res = run(rel_path, dbg_path, outdir, ga)
    os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, 'scream-match.tsv'), 'w') as f:
        f.write('release_addr\tsize\tdebug_addr\tname\ttier\tscore\tround\tseed_source\n')
        for fn in rel.fns:
            r = fn.start
            if r in full:
                d, tier, sc, rd = full[r]
                f.write('%x\t%d\t%x\t%s\t%s\t%.3f\t%d\t%s\n' % (r, fn.size, d, dbg.fstart[d].name, tier, sc, rd,
                                                               sd.get(r, ('', ''))[1]))
            else:
                f.write('%x\t%d\t\t\tU\t\t\t\n' % (r, fn.size))
    json.dump(res, open(os.path.join(outdir, 'scream-match.json'), 'w'), indent=1, default=lambda o: dict(o))
    print(json.dumps(res, indent=1, default=lambda o: dict(o)))
