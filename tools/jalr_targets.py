#!/usr/bin/env python3
"""jalr_targets.py: merge GA2_JALR_LOG runs into the observed indirect-call targets per site (N7, ai-process.md rule 7).

    python3 -I tools/jalr_targets.py merge --out jalr-targets.tsv [--db db] <disc>:<scenario>:<log> ...
    python3 -I tools/jalr_targets.py summary jalr-targets.tsv

A GA2_JALR_LOG file has one "<site hex>\t<target hex>\t<count>" line per jalr site and target (guest addresses of the
disc that ran). The functions of db/functions-<disc>.tsv give each address its cluster, so one row of the merged file
is a site known by (cluster, offset of the jalr inside its function; "native" when a native function made the call
with ga2::call, bit 31 of the logged site) and a target known by cluster, the same on every
disc that has the cluster:

    site_cluster  site_offset  target_cluster  target_offset  count  discs  scenarios  target_name

Counts are summed over the runs. A target that is not the entry of its function has target_offset != 0x0 (a jump into
the middle of a function); a target that lies in no known function has an empty target_cluster and the raw address in
target_name. Rows are sorted by site, then by count (largest first).
"""
import argparse
import bisect
import collections
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
D = os.path.dirname(HERE)
DISCS = ['zettai', 'mugen-1', 'mugen-2', 'eigou-1', 'eigou-2']


def load_functions(db, disc):
    """Sorted starts, and per start (end, cluster, name)."""
    starts, info = [], {}
    path = os.path.join(db, 'functions-%s.tsv' % disc)
    with open(path) as f:
        for r in csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE):
            try:
                a, e = int(r['addr'], 16), int(r['end'], 16)
            except ValueError:
                continue
            if e <= a:
                continue
            starts.append(a)
            info[a] = (e, r.get('cluster', ''), r.get('name', '') or '')
    starts.sort()
    return starts, info


def locate(fn, addr):
    starts, info = fn
    i = bisect.bisect_right(starts, addr) - 1
    if i >= 0:
        a = starts[i]
        e, cluster, name = info[a]
        if addr < e:
            return a, cluster, name
    return None


def cmd_merge(a):
    rows = collections.defaultdict(lambda: [0, set(), set(), ''])
    funcs = {}
    for spec in a.runs:
        disc, scenario, path = spec.split(':', 2)
        if disc not in funcs:
            funcs[disc] = load_functions(a.db, disc)
        fn = funcs[disc]
        with open(path) as f:
            for line in f:
                if line.startswith('#') or not line.strip():
                    continue
                site, target, count = line.split('\t')
                site, target, count = int(site, 16), int(target, 16), int(count)
                native_frame = bool(site & 0x80000000)  # a ga2::call made by a native (the site is the frame's entry)
                site &= 0x7fffffff
                s = locate(fn, site)
                t = locate(fn, target)
                s_key = (s[1], site - s[0]) if s else ('', site)
                if native_frame:
                    s_key = (s_key[0], -1)
                t_key = (t[1], target - t[0]) if t else ('', target)
                row = rows[(s_key, t_key)]
                row[0] += count
                row[1].add(disc)
                row[2].add(scenario)
                row[3] = (t[2] if t and t[2] else ('0x%x' % target if not t else ''))
    out = sorted(rows.items(), key=lambda kv: (kv[0][0], -kv[1][0], kv[0][1]))
    with open(a.out, 'w') as f:
        f.write('site_cluster\tsite_offset\ttarget_cluster\ttarget_offset\tcount\tdiscs\tscenarios\ttarget_name\n')
        for ((sc, so), (tc, to)), (n, discs, scen, name) in out:
            f.write('%s\t%s\t%s\t0x%x\t%d\t%s\t%s\t%s\n' % (sc, 'native' if so < 0 else '0x%x' % so, tc, to, n,
                                                         ','.join(d for d in DISCS if d in discs), ','.join(sorted(scen)), name))
    print('jalr_targets: %d site-target rows from %d runs -> %s' % (len(out), len(a.runs), a.out))
    return 0


def cmd_summary(a):
    sites = collections.defaultdict(list)
    with open(a.file) as f:
        for r in csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE):
            sites[(r['site_cluster'], r['site_offset'])].append((r['target_cluster'] or r['target_name'], int(r['count'])))
    single = sum(1 for v in sites.values() if len({t for t, _ in v}) == 1)
    clusters = {c for c, _ in sites}
    print('sites: %d in %d clusters; single-target sites: %d; multi-target: %d; calls: %d' %
          (len(sites), len(clusters), single, len(sites) - single, sum(n for v in sites.values() for _, n in v)))
    big = sorted(sites.items(), key=lambda kv: -len({t for t, _ in kv[1]}))[:5]
    for (c, o), v in big:
        print('  most targets: %s+%s: %d targets' % (c, o, len({t for t, _ in v})))
    return 0


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    m = sub.add_parser('merge')
    m.add_argument('--out', required=True)
    m.add_argument('--db', default=os.path.join(D, 'db'))
    m.add_argument('runs', nargs='+', help='<disc>:<scenario>:<GA2_JALR_LOG file>')
    s = sub.add_parser('summary')
    s.add_argument('file')
    a = ap.parse_args(argv)
    return {'merge': cmd_merge, 'summary': cmd_summary}[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
