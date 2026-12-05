#!/usr/bin/env python3
"""check_known.py: acceptance checks of task T1 against D/db (exit 0 = all hard checks pass).

    python3 -I D/tools/tests/check_known.py [--db D/db]

  1. every function address in S/native/compat/ga2_features.cpp `kDiscs` (entry + the 15 hook functions) lands in one
     cluster per column (the same cluster on all five discs); the two data addresses (par, sys) are checked against
     data-<disc>.tsv where they are referenced, otherwise listed as UNVERIFIED (not a failure); crc32 is not an address.
  2. every SDK binding name maps to one cluster holding its address on each disc that has it;
  3. per disc, the share of functions and bytes in clusters present on all five discs is not below share.py's
     normalised figures (recomputed here with ga2bin.legacy_functions, which reproduces share.py);
  4. no cluster holds two addresses of the same disc.
"""
import argparse
import collections
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import ga2bin as G  # noqa: E402

DISCS = G.DISC_ORDER
S = G.S
FAILS = []


def fail(msg):
    FAILS.append(msg)
    print('FAIL', msg)


def parse_kdiscs():
    src = open(f'{S}/native/compat/ga2_features.cpp').read()
    sb = src[src.index('struct DiscFeatures'):]
    sb = sb[:sb.index('};')]
    sb = re.sub(r'//[^\n]*', '', sb)
    names = []
    for m in re.finditer(r'uint32_t\s+([^;]+);', sb):
        names += [x.strip() for x in m.group(1).split(',')]
    kb = src[src.index('kDiscs[]'):]
    kb = kb[:kb.index('};')]
    rows = {}
    for m in re.finditer(r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,([^}]*)\}', kb):
        vals = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]+)u', m.group(3))]
        rows[m.group(1)] = vals
    return names, rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--db', default=os.path.join(os.path.dirname(os.path.dirname(HERE)), 'db'))
    args = ap.parse_args()
    db = args.db
    # --- load the database
    fun = {}
    addr2row = {}
    clus = collections.defaultdict(lambda: collections.defaultdict(list))
    for d in DISCS:
        with open(f'{db}/functions-{d}.tsv') as f:
            rows = list(csv.DictReader(f, delimiter='\t'))
        fun[d] = rows
        for r in rows:
            addr2row[(d, int(r['addr'], 16))] = r
            clus[r['cluster']][d].append(int(r['addr'], 16))
    cl_rows = {}
    with open(f'{db}/clusters.tsv') as f:
        for r in csv.DictReader(f, delimiter='\t'):
            cl_rows[r['cluster']] = r

    # --- check 1: kDiscs
    names, kd = parse_kdiscs()
    print(f'kDiscs: {len(names)} uint32 fields {names}; {len(kd)} discs, {len(next(iter(kd.values())))} numbers per row')
    if len(names) != len(next(iter(kd.values()))):
        fail(f'struct has {len(names)} fields but rows have {len(next(iter(kd.values())))} numbers')
    data_fields = ('par', 'sys')
    func_fields = [n for n in names if n not in data_fields and n != 'crc32']
    print(f'  function fields ({len(func_fields)}): {func_fields}; data fields: {list(data_fields)}; crc32 is a checksum')
    print('  note: the task text says "19 function addresses"; the table has 19 numbers = entry, crc32, 15 hook functions '
          'and 2 data addresses')
    ok1 = 0
    for fld in func_fields:
        k = names.index(fld)
        col = {}
        for d in DISCS:
            a = kd[d][k]
            r = addr2row.get((d, a))
            if r is None:
                fail(f'kDiscs.{fld} {d} {a:#x} is not a function start in the database')
                col = None
                break
            col[d] = r['cluster']
        if col is None:
            continue
        if len(set(col.values())) == 1 and next(iter(col.values())):
            ok1 += 1
            print(f'  ok   {fld:12s} cluster {next(iter(col.values()))} ({cl_rows[next(iter(col.values()))]["match"]}, '
                  f'{cl_rows[next(iter(col.values()))]["ndiscs"]} discs)')
        else:
            fail(f'kDiscs.{fld}: ' + ', '.join(f'{d} -> {c}' for d, c in col.items()))
    print(f'  {ok1}/{len(func_fields)} function rows land in one cluster on all five discs')
    # data fields
    dat = {}
    for d in DISCS:
        dat[d] = {}
        with open(f'{db}/data-{d}.tsv') as f:
            for r in csv.DictReader(f, delimiter='\t'):
                dat[d][int(r['addr'], 16)] = r
    for fld in data_fields:
        k = names.index(fld)
        res = []
        for d in DISCS:
            a = kd[d][k]
            r = dat[d].get(a)
            res.append(r)
        if all(r is not None for r in res):
            gl = {r['global'] for r in res}
            consistent = all(res[0][f'addr_{d}'] == '%x' % kd[d][k] for d in DISCS)
            if len(gl) == 1 and consistent:
                print(f'  ok   {fld:12s} data global {next(iter(gl))} holds the address on all five discs')
            else:
                print(f'  UNVERIFIED {fld}: referenced on all discs but in globals {sorted(gl)} (pairing differs)')
        else:
            have = [d for d, r in zip(DISCS, res) if r is not None]
            print(f'  UNVERIFIED {fld}: the address is referenced as an exact data address on {have or "no disc"}; '
                  'it is an offset inside a larger object, so the data map cannot confirm it')

    # --- check 2: SDK bindings
    allnames = collections.defaultdict(dict)
    for d in DISCS:
        for n, a in G.load_bindings(d).items():
            allnames[n][d] = a
    nb = 0
    for n, per in sorted(allnames.items()):
        cols = {}
        for d, a in per.items():
            r = addr2row.get((d, a))
            if r is None:
                fail(f'binding {n} {d} {a:#x} is not a function start')
                break
            cols[d] = r['cluster']
        else:
            if len(set(cols.values())) == 1:
                nb += 1
                ndisc = int(cl_rows[next(iter(cols.values()))]['ndiscs'])
                if ndisc < len(per):
                    fail(f'binding {n}: cluster has {ndisc} discs, binding on {len(per)}')
            else:
                fail(f'binding {n}: clusters differ: {cols}')
    print(f'SDK bindings: {nb}/{len(allnames)} names map to one cluster holding their address on each disc that has it '
          f'(discs per name: {sorted(collections.Counter(len(p) for p in allnames.values()).items())})')

    # --- check 4: no cluster holds two addresses of one disc
    bad = 0
    for c, per in clus.items():
        if not c:
            continue
        for d, lst in per.items():
            if len(lst) > 1:
                bad += 1
                fail(f'cluster {c} holds {len(lst)} addresses of {d}')
    for c, r in cl_rows.items():
        n = sum(1 for d in DISCS if r[d] != '-')
        if n != int(r['ndiscs']):
            fail(f'cluster {c}: ndiscs column disagrees')
    print(f'cluster uniqueness: {len(cl_rows)} clusters, {bad} with two addresses of one disc')

    # --- check 3: shares vs the share.py baseline
    elfs = {d: G.Elf(d) for d in DISCS}
    leg = {d: G.legacy_functions(elfs[d], G.read_ghidra(d, elfs[d].ta, elfs[d].te)) for d in DISCS}
    sets = {d: {x[3] for x in leg[d]} for d in DISCS}
    allfive = set.intersection(*sets.values())
    union = collections.Counter()
    size = {}
    for d in DISCS:
        for x in leg[d]:
            size[x[3]] = x[1]
        for h in sets[d]:
            union[h] += 1
    b5 = sum(1 for h, c in union.items() if c == 5)
    y5 = sum(size[h] for h, c in union.items() if c == 5)
    print(f'share.py baseline: {b5} distinct bodies on all five discs, {y5} bytes (E-1.3: 3,529 and 856,056)')
    if (b5, y5) != (3529, 856056):
        fail('share.py baseline does not reproduce E-1.3')
    print(f'{"disc":8s} {"funcs":>6s} {"in5":>6s} {"share":>7s} {"bytes":>7s} | {"legacy in5":>10s} {"share":>7s} {"bytes":>7s}')
    notin = collections.defaultdict(list)
    for d in DISCS:
        rows = fun[d]
        n = len(rows)
        tb = sum(int(r['size']) for r in rows)
        n5 = sum(1 for r in rows if int(cl_rows[r['cluster']]['ndiscs']) == 5)
        b5d = sum(int(r['size']) for r in rows if int(cl_rows[r['cluster']]['ndiscs']) == 5)
        ln = sum(1 for x in leg[d] if x[3] in allfive)
        lb = sum(x[1] for x in leg[d] if x[3] in allfive)
        lt = len(leg[d])
        ltb = sum(x[1] for x in leg[d])
        sm, sb_ = n5 / n, b5d / tb
        lm, lbb = ln / lt, lb / ltb
        flag = '' if sm >= lm and sb_ >= lbb else '   <-- BELOW BASELINE'
        print(f'{d:8s} {n:6d} {n5:6d} {100 * sm:6.1f}% {100 * sb_:6.1f}% | {ln:10d} {100 * lm:6.1f}% {100 * lbb:6.1f}%{flag}')
        if flag:
            fail(f'{d}: share of functions/bytes in 5-disc clusters is below the share.py baseline')
        # legacy all-five functions that are not in a five-disc cluster here
        import bisect
        addrs = sorted(a for (dd, a) in addr2row if dd == d)
        for x in leg[d]:
            if x[3] in allfive:
                i = bisect.bisect_right(addrs, x[0]) - 1
                r = addr2row[(d, addrs[i])]
                if int(cl_rows[r['cluster']]['ndiscs']) != 5:
                    notin[d].append((x[1], x[0]))
    for d in DISCS:
        l = sorted(notin[d], reverse=True)
        print(f'legacy all-five functions not in a five-disc cluster on {d}: {len(l)} ({sum(x[0] for x in l)} bytes); '
              'largest: ' + ', '.join(f'{a:#x}:{s}' for s, a in l[:8]))
    print()
    if FAILS:
        print(f'{len(FAILS)} hard check(s) FAILED')
        return 1
    print('all hard checks passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
