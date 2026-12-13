#!/usr/bin/env python3
"""progress.py: writes progress/progress.svg and progress/report.json (the README's progress meter).

    python3 -I tools/progress.py [--db D/db] [--src D/src] [--out D/progress] [--readme README.md] [--handoff HANDOFF.md] [--gaps gaps.tsv]

Counts are per cluster: one cluster is one function of the game, shared by every disc it appears on, so code the
five discs have in common counts once. Functions with no code (size 0) are left out of the totals.

    Functions native      clusters with a native C++ implementation / all clusters
    Code native (bytes)   their size (largest copy on any disc) / all code
    Verified on all discs native clusters whose L1 lockstep result is `pass` on every disc they exist on
                          (db/verified.tsv), by count and size
    Directed proof checks newly covered comparisons in the recorded candidate proof batches (db/proof_batches.tsv)
"""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import sys
from xml.sax.saxutils import escape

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


def proof_history(batches, total):
    """Cumulative comparisons by batch. No fixed denominator exists for directed tests."""
    if not batches:
        return ''
    points = ['398,344']
    count = 0
    for i, batch in enumerate(batches, 1):
        count += batch['checks_passed']
        points.append(f'{398 + 178 * i / len(batches):.2f},{344 - 37 * count / total:.2f}')
    latest = batches[-1]['checks_passed']
    label = 'batch' if len(batches) == 1 else 'batches'
    return (
        '<path d="M20 293H580" stroke="#30363d"/>'
        f'<text x="20" y="319" class="l">{total:,} directed proof checks</text>'
        f'<text x="20" y="340" class="d">{len(batches):,} {label} · Latest batch +{latest:,}</text>'
        '<g><title>Cumulative directed checks by batch</title>'
        f'<polyline points="{" ".join(points)}" fill="none" stroke="#64c5e8" '
        'stroke-width="2" stroke-linejoin="round"/>'
        '<circle cx="576" cy="307" r="3" fill="#64c5e8"/></g>'
    )


def proof_batches(db):
    path = os.path.join(db, 'proof_batches.tsv')
    if not os.path.exists(path):
        return []
    batches = []
    seen = set()
    with open(path, encoding='utf-8', newline='') as file:
        reader = csv.reader(file, delimiter='\t')
        if next(reader, None) != ['id', 'summary', 'checks_passed']:
            raise ValueError('proof_batches.tsv needs id, summary and checks_passed columns')
        for row in reader:
            if len(row) != 3:
                raise ValueError(f'proof_batches.tsv:{reader.line_num}: expected three columns')
            batch, summary, checks = row
            if (not re.fullmatch(r'[a-z0-9][a-z0-9-]*', batch) or batch in seen or
                    not summary.strip() or not summary.isprintable() or len(summary) > 64 or
                    not re.fullmatch(r'[1-9][0-9]*', checks)):
                raise ValueError(f'proof_batches.tsv:{reader.line_num}: invalid or duplicate proof batch')
            seen.add(batch)
            batches.append({'id': batch, 'summary': summary, 'checks_passed': int(checks)})
    return batches


MILESTONES = (50, 75, 100)


def gameplay_schedule(native, total, completed):
    """Use integer thresholds so rounded display percentages cannot open a batch early."""
    if completed != list(MILESTONES[:len(completed)]):
        raise ValueError('gameplay milestones must be completed in order')
    targets = [(total * pct + 99) // 100 for pct in MILESTONES]
    if completed and native < targets[len(completed) - 1]:
        raise ValueError('gameplay completion exceeds merged implementation coverage')
    return [{'percent': pct, 'target': target, 'remaining': max(0, target - native),
             'status': 'completed' if pct in completed else
                       'due' if total and native >= target and i == len(completed) else 'scheduled'}
            for i, (pct, target) in enumerate(zip(MILESTONES, targets))]


def schedule_text(schedule):
    for item in schedule:
        if item['status'] != 'completed':
            when = 'due' if item['status'] == 'due' else 'scheduled'
            return (f"Gameplay batch {when} at {item['percent']}% "
                    f"({item['target']:,} functions, {item['remaining']:,} remaining)")
    return 'All three gameplay batches completed'


def update_readme(path, report, latest, chart_name):
    proof = report["directed_proofs"]
    start = '<!-- BEGIN GENERATED PROGRESS -->'
    end = '<!-- END GENERATED PROGRESS -->'
    readme = path.read_text(encoding='utf-8')
    before, found_start, block = readme.partition(start)
    _, found_end, after = block.partition(end)
    if not found_start or not found_end or readme.count(start) != 1 or readme.count(end) != 1:
        raise ValueError('README needs exactly one generated progress block')

    lines = [
        '',
        f'**{report["functions_native_pct"]:.2f}% decompiled** '
        f'({report["functions_native"]:,} of {report["functions_total"]:,} functions merged) · '
        f'{report["bytes_native_pct"]:.2f}% of code bytes',
        '',
        schedule_text(report['gameplay_batches']) + '.',
        '',
        f'**{report["functions_verified_all_discs_pct"]:.2f}% gameplay verified** '
        f'({report["functions_verified_all_discs"]:,} functions on every applicable disc) · '
        f'{report["bytes_verified_all_discs_pct"]:.2f}% of code bytes verified',
        '',
        f'**{proof["checks_passed"]:,} directed proof checks** across {proof["batches"]:,} batches',
        '',
    ]
    if latest:
        lines.extend([
            f'Latest proof batch · {escape(latest["summary"])} (+{latest["checks_passed"]:,} checks)',
            '',
        ])
    lines.extend([
        f'<p align="center"><a href="progress/{chart_name}">'
        f'<img src="progress/{chart_name}" alt="Decompilation progress" width="600"></a></p>',
        '',
    ])
    path.write_text(before + start + '\n' + '\n'.join(lines) + '\n' + end + after, encoding='utf-8')


def update_handoff(path, report):
    """Refresh the generated measures without recording a new wave."""
    text = path.read_text(encoding='utf-8')
    start, end = '<!-- progress:begin -->', '<!-- progress:end -->'
    if text.count(start) != 1 or text.count(end) != 1 or text.index(start) >= text.index(end):
        raise ValueError('expected one handoff progress block')
    before, block = text.split(start)
    block, after = block.split(end)
    rows = [
        ('Native functions', f"{report['functions_native']} of {report['functions_total']} "
         f"({report['functions_native_pct']:.2f}%)"),
        ('Native code bytes', f"{report['bytes_native_pct']:.2f}%"),
        ('Verified on every applicable disc (L1)', f"{report['functions_verified_all_discs']} functions, "
         f"{report['bytes_verified_all_discs_pct']:.2f}% of bytes"),
    ]
    block = block.replace('| Verified on all five discs (L1) |', '| Verified on every applicable disc (L1) |')
    for label, value in rows:
        prefix = f'| {label} |'
        block, count = re.subn('^' + re.escape(prefix) + r'[^\n]*$', f'{prefix} {value} |', block, flags=re.M)
        if count != 1:
            raise ValueError(f'expected one handoff row for {label}')
    path.write_text(before + start + block + end + after, encoding='utf-8')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--db', default=os.path.join(D, 'db'))
    ap.add_argument('--src', default=os.path.join(D, 'src'))
    ap.add_argument('--out', default=os.path.join(D, 'progress'))
    ap.add_argument('--gaps', type=Path, help='write outstanding L1 pairs, fewest remaining discs and largest functions first')
    ap.add_argument('--handoff', type=Path, help='refresh the progress table without adding a wave')
    ap.add_argument('--readme', type=Path, help='replace the generated progress block in this README')
    ap.add_argument('--require-gameplay', type=int, choices=MILESTONES,
                    help='check whether this gameplay batch is due without writing reports')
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

    applicable = {c: [d for d in T.DISC_ORDER if clusters[c][d] is not None] for c in native}
    missing = {c: [d for d in applicable[c] if verified.get((c, d)) != 'pass'] for c in native}
    ver = [c for c in native if applicable[c] and not missing[c]]
    ledger = Path(a.db) / 'gameplay_batches.tsv'
    completed = []
    if ledger.exists():
        with ledger.open(encoding='utf-8', newline='') as f:
            reader = csv.reader(f, delimiter='\t')
            if next(reader, None) != ['percent', 'evidence_sha256']:
                raise ValueError('invalid gameplay batch ledger header')
            seen = set()
            for pct, digest in reader:
                if not re.fullmatch('[0-9a-f]{64}', digest) or digest in seen:
                    raise ValueError('missing or duplicate gameplay evidence digest')
                seen.add(digest)
                completed.append(int(pct))
    schedule = gameplay_schedule(len(native), total_n, completed)
    if a.require_gameplay:
        print(schedule_text(schedule))
        return 0 if any(m['percent'] == a.require_gameplay and m['status'] == 'due'
                        for m in schedule) else 1
    if a.gaps:
        implementations = {r.cluster: r for r in rows if r.implemented}
        with a.gaps.open('w', encoding='utf-8', newline='') as output:
            writer = csv.writer(output, delimiter='\t', lineterminator='\n')
            writer.writerow(('cluster', 'disc', 'entry', 'missing_discs', 'code_bytes', 'last_l1', 'name', 'source'))
            for c in sorted(native, key=lambda k: (len(missing[k]), -size_of(real[k]), k)):
                for d in missing[c]:
                    writer.writerow((c, d, f'{clusters[c][d]:x}', len(missing[c]), size_of(real[c]),
                                     verified.get((c, d), 'unobserved'), implementations[c].name, implementations[c].src))
    ver_b = sum(size_of(real[c]) for c in ver)
    try:
        batches = proof_batches(a.db)
    except (OSError, ValueError) as e:
        print('progress: ' + str(e), file=sys.stderr)
        return 1
    proof_checks = sum(b['checks_passed'] for b in batches)
    latest = batches[-1] if batches else None

    b1, p1 = bar(168, 'Functions verified on every applicable disc', len(ver), total_n,
                 f'{len(ver):,} / {total_n:,} functions', '#e0a43c')
    b2, p2 = bar(234, 'Code verified on every applicable disc (bytes)', ver_b, total_b,
                 f'{ver_b:,} / {total_b:,} bytes', '#e0a43c')
    b3, p3 = bar(36, 'Decompiled functions (merged)', len(native), total_n,
                 f'{len(native):,} / {total_n:,} · {schedule_text(schedule)}', '#4c9be8')
    b4, p4 = bar(102, 'Native code merged (bytes)', native_b, total_b,
                 f'{native_b:,} / {total_b:,} bytes', '#3fb37f')
    height = 362 if batches else 300
    svg = (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="600" height="{height}" viewBox="0 0 600 {height}">'
        '<style>'
        'text{font-family:-apple-system,"Segoe UI",Helvetica,Arial,sans-serif;fill:#8b949e}'
        '.l{font-size:15px;font-weight:600;fill:#c9d1d9}.r{font-size:15px;font-weight:600;text-anchor:end;fill:#c9d1d9}'
        '.d{font-size:12px}.bg{fill:#30363d}'
        '</style>'
        f'<rect width="600" height="{height}" rx="10" fill="#0d1117"/>'
        + b3 + b4 + b1 + b2 + proof_history(batches, proof_checks) + '</svg>\n'
    )
    report = {
        'functions_total': total_n, 'functions_native': len(native), 'functions_native_pct': round(p3, 2),
        'bytes_total': total_b, 'bytes_native': native_b, 'bytes_native_pct': round(p4, 2),
        'functions_verified_all_discs': len(ver), 'functions_verified_all_discs_pct': round(p1, 2),
        'bytes_verified_all_discs': ver_b,
        'bytes_verified_all_discs_pct': round(p2, 2),
        'gameplay_batches': schedule,
        'directed_proofs': {'batches': len(batches), 'checks_passed': proof_checks, 'latest_batch': latest},
    }
    if a.handoff:
        try:
            update_handoff(a.handoff, report)
        except (OSError, ValueError) as e:
            print('progress: ' + str(e), file=sys.stderr)
            return 1
    out = Path(a.out)
    if a.readme:
        revision = hashlib.sha256(svg.encode('utf-8')).hexdigest()[:16]
        chart_name = f'progress-{revision}.svg'
        try:
            update_readme(a.readme, report, latest, chart_name)
            out.mkdir(parents=True, exist_ok=True)
            (out / chart_name).write_text(svg, encoding='utf-8')
            for chart in out.glob('progress-*.svg'):
                if chart.name != chart_name and re.fullmatch(r'progress-[0-9a-f]{16}\.svg', chart.name):
                    chart.unlink()
        except (OSError, ValueError) as e:
            print('progress: ' + str(e), file=sys.stderr)
            return 1

    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, 'progress.svg'), 'w') as f:
        f.write(svg)
    with open(os.path.join(a.out, 'report.json'), 'w') as f:
        json.dump(report, f, indent=2)
        f.write('\n')
    print(json.dumps(report))
    return 0


if __name__ == '__main__':
    sys.exit(main())
