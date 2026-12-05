#!/usr/bin/env python3
"""merge_verified.py <out db/verified.tsv> <rows.tsv>...: merges lockstep result files (GA2_DIFF_VERIFIED) into one table.
One row per (cluster, disc): pass when every run passed, with the summed checked count and the number of runs."""
import csv
import re
import sys

agg = {}
for path in sys.argv[2:]:
    for r in csv.DictReader(open(path), delimiter='\t'):
        k = (r['cluster'], r['disc'])
        m = re.search(r'checked (\d+) failed (\d+)', r['note'])
        a = agg.setdefault(k, [0, 0, 0, True])
        runs = re.search(r'in (\d+) run', r['note'])
        a[0] += int(m.group(1)); a[1] += int(m.group(2)); a[2] += int(runs.group(1)) if runs else 1
        a[3] = a[3] and r['result'] == 'pass'
with open(sys.argv[1], 'w') as f:
    f.write('cluster\tdisc\tlevel\tresult\tnote\n')
    for (c, d), (chk, fail, runs, ok) in sorted(agg.items()):
        f.write('%s\t%s\tL1\t%s\tchecked %d failed %d in %d run(s)\n' % (c, d, 'pass' if ok and not fail else 'fail', chk, fail, runs))
