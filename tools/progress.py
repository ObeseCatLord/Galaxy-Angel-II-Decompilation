#!/usr/bin/env python3
"""progress.py: writes progress/progress.svg and progress/report.json (the README's progress meter).

    python3 -I tools/progress.py [--db D/db] [--src D/src] [--out D/progress]

Counts are per cluster: one cluster is one function of the game, shared by every disc it appears on, so code the
five discs have in common counts once. Functions with no code (size 0) are left out of the totals.

    Functions native      clusters with a native C++ implementation / all clusters
    Code native (bytes)   their size (largest copy on any disc) / all code
    Verified on all discs native clusters whose L1 lockstep result is `pass` on every disc they exist on
                          (db/verified.tsv), by size
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
D = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import thunkgen as T  # noqa: E402


def size_of(c):
    return int(c.get('size_max') or 0) if isinstance(c, dict) else 0


def bar(y, label, done, total, detail, colour):
    pct = 100.0 * done / total if total else 0.0
    w = 560
    fill = max(0.0, min(w, w * done / total)) if total else 0
    return (
        f'<text x="20" y="{y}" class="l">{label}</text>'
        f'<text x="580" y="{y}" class="r">{pct:.2f}%</text>'
        f'<rect x="20" y="{y + 8}" width="{w}" height="16" rx="8" class="bg"/>'
        f'<rect x="20" y="{y + 8}" width="{fill:.1f}" height="16" rx="8" fill="{colour}"/>'
        f'<text x="20" y="{y + 42}" class="d">{detail}</text>'
    ), pct


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--db', default=os.path.join(D, 'db'))
    ap.add_argument('--src', default=os.path.join(D, 'src'))
    ap.add_argument('--out', default=os.path.join(D, 'progress'))
    a = ap.parse_args(argv)

    errors = []
    clusters = T.load_clusters(a.db)
    rows = T.load_names(a.db, clusters, a.src, errors)
    if errors:
        for e in errors:
            print('progress: ' + e, file=sys.stderr)
        return 1
    raw = {r['cluster']: r for r in T.read_tsv(os.path.join(a.db, 'clusters.tsv'))}
    verified = {}
    for r in T.read_tsv(os.path.join(a.db, 'verified.tsv')):
        if r['level'] == 'L1':
            verified[(r['cluster'], r['disc'])] = r['result']

    real = {k: v for k, v in raw.items() if size_of(v) > 0}
    total_n = len(real)
    total_b = sum(size_of(v) for v in real.values())
    native = sorted({r.cluster for r in rows if r.implemented and r.cluster in real})
    native_b = sum(size_of(real[c]) for c in native)

    def all_pass(c):
        discs = [d for d in T.DISC_ORDER if clusters[c][d] is not None]
        return bool(discs) and all(verified.get((c, d)) == 'pass' for d in discs)

    ver = [c for c in native if all_pass(c)]
    ver_b = sum(size_of(real[c]) for c in ver)

    parts = []
    b1, p1 = bar(34, 'Functions native', len(native), total_n,
                 f'{len(native):,} / {total_n:,} functions', '#4c9be8')
    b2, p2 = bar(100, 'Code native (bytes)', native_b, total_b,
                 f'{native_b:,} / {total_b:,} bytes', '#3fb37f')
    b3, p3 = bar(166, 'Verified on every disc (bytes)', ver_b, total_b,
                 f'{len(ver):,} functions, lockstep-checked against the original on all five discs', '#e0a43c')
    parts += [b1, b2, b3]
    svg = (
        '<svg xmlns="http://www.w3.org/2000/svg" width="600" height="230" viewBox="0 0 600 230">'
        '<style>'
        'text{font-family:-apple-system,"Segoe UI",Helvetica,Arial,sans-serif;fill:#8b949e}'
        '.l{font-size:15px;font-weight:600;fill:#c9d1d9}.r{font-size:15px;font-weight:600;text-anchor:end;fill:#c9d1d9}'
        '.d{font-size:12px}.bg{fill:#30363d}'
        '</style>'
        '<rect width="600" height="230" rx="10" fill="#0d1117"/>'
        + ''.join(parts) + '</svg>\n'
    )
    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, 'progress.svg'), 'w') as f:
        f.write(svg)
    report = {
        'functions_total': total_n, 'functions_native': len(native), 'functions_native_pct': round(p1, 2),
        'bytes_total': total_b, 'bytes_native': native_b, 'bytes_native_pct': round(p2, 2),
        'functions_verified_all_discs': len(ver), 'bytes_verified_all_discs': ver_b,
        'bytes_verified_all_discs_pct': round(p3, 2),
    }
    with open(os.path.join(a.out, 'report.json'), 'w') as f:
        json.dump(report, f, indent=2)
        f.write('\n')
    print(json.dumps(report))
    return 0


if __name__ == '__main__':
    sys.exit(main())
