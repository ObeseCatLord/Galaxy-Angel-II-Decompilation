#!/usr/bin/env python3
"""Ghidra headless export pipeline (task N3).

Holds no game data. Reads D/db (T1/T2 tables), works on COPIES of the private Ghidra projects and writes
decompiler output under the private root. Needs GA2_PRIVATE (or --private) = the private root P, which holds
ghidra/<disc>.gpr + .rep (originals, never touched), and writes
  P/research/native-decomp/ghidra-work/<disc>/     working project copy, plans, logs, reports
  P/research/native-decomp/ghidra-export/<disc>/   exported C per estimated source file
  P/research/native-decomp/ghidra-export/best/     every cluster once, from its best disc
  P/research/native-decomp/ghidra-export/variants/ diffs of differing bodies across discs
  P/research/native-decomp/ghidra-export/index.md  per-file counts

  python3 -I ga2_ghidra.py run zettai            # copy, plan, apply, export, post for one disc
  python3 -I ga2_ghidra.py run --all --jobs 2    # all five discs, at most 2 headless runs at once
  python3 -I ga2_ghidra.py <stage> ...           # copy | plan | apply | export | post | verify
"""
import argparse, collections, concurrent.futures, csv, difflib, hashlib, os, re, shutil, subprocess, sys, time

DISCS = ['zettai', 'mugen-1', 'mugen-2', 'eigou-1', 'eigou-2']
HERE = os.path.dirname(os.path.realpath(__file__))
D = os.path.realpath(os.path.join(HERE, '..', '..'))
GHIDRA = os.environ.get('GHIDRA_HOME', '/opt/ghidra')
CHUNK = 60          # target maximum functions per estimated file inside an unattributed gap
HDR_RE = re.compile(r'\.(h|hpp|hh|inl)$')


# ---------------------------------------------------------------- paths
class Paths:
    def __init__(self, private):
        self.P = os.path.realpath(private)
        self.N = os.path.join(self.P, 'research', 'native-decomp')
        self.orig = os.path.join(self.P, 'ghidra')
        self.work = os.path.join(self.N, 'ghidra-work')
        self.exp = os.path.join(self.N, 'ghidra-export')

    def wdir(self, disc): return os.path.join(self.work, disc)
    def plan(self, disc, name): return os.path.join(self.work, disc, 'plan', name)
    def logs(self, disc): return os.path.join(self.work, disc, 'logs')
    def src(self, disc): return os.path.join(self.exp, disc, 'src')


def log(msg):
    print(time.strftime('%H:%M:%S'), msg, flush=True)


def tsv(path):
    with open(path, newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


# ---------------------------------------------------------------- database
class DB:
    def __init__(self):
        db = os.path.join(D, 'db')
        self.fn = {}
        for d in DISCS:
            rows = tsv(os.path.join(db, 'functions-%s.tsv' % d))
            for r in rows:
                r['a'] = int(r['addr'], 16)
                r['sz'] = int(r['size'] or 0)
            rows.sort(key=lambda r: r['a'])
            self.fn[d] = rows
        self.byaddr = {d: {r['a']: r for r in self.fn[d]} for d in DISCS}
        self.clusters = {r['cluster']: r for r in tsv(os.path.join(db, 'clusters.tsv'))}
        self.classes = tsv(os.path.join(db, 'classes.tsv'))
        self.vtables = tsv(os.path.join(db, 'vtables.tsv'))
        self._best()

    def _best(self):
        """best disc per cluster: the disc of the largest group of equal normalised bodies (norm1), ties by disc order."""
        self.best, self.variant, self.vgroups = {}, {}, {}
        for cid, c in self.clusters.items():
            have = {}
            for d in DISCS:
                a = c.get(d, '')
                if a and a != '-':
                    r = self.byaddr[d].get(int(a, 16))
                    if r: have[d] = r
            groups = collections.OrderedDict()
            for d in DISCS:
                if d in have:
                    groups.setdefault(have[d]['norm1'], []).append(d)
            glist = sorted(groups.values(), key=lambda g: (-len(g), DISCS.index(g[0])))
            self.vgroups[cid] = glist
            for i, g in enumerate(glist):
                for d in g: self.variant[(cid, d)] = i
            self.best[cid] = glist[0][0] if glist else None


def good_name(n):
    if not n: return False
    parts = split_scope(n)
    for p in parts:
        if not re.match(r'^[A-Za-z_~][A-Za-z0-9_<>,~*&:\-]*$', p): return False
    return parts[-1] not in ('FALSE', 'TRUE', 'NULL') and len(parts[-1]) >= 2


def split_scope(s):
    out, depth, start, i = [], 0, 0, 0
    while i < len(s):
        c = s[i]
        if c == '<': depth += 1
        elif c == '>': depth -= 1
        elif depth == 0 and s.startswith('::', i):
            out.append(s[start:i]); start = i + 2; i += 1
        i += 1
    out.append(s[start:])
    return out


def cname(cid):
    return 'c' + cid[1:]


def clean_path(p):
    p = re.sub(r'(\.\./)+', '', p).strip('/')
    return re.sub(r'[^A-Za-z0-9_./+-]', '_', p)


def stem(p):
    return re.sub(r'\.[A-Za-z]+$', '', os.path.basename(p))


# ---------------------------------------------------------------- estimated source files
def anchors(r):
    out = [clean_path(s) for s in r['srcfiles'].split(';') if s and not HDR_RE.search(s)]
    return out


def assign_files(rows):
    """rows sorted by address -> list of (relpath_without_suffix, kind) per row. Link order puts a source file's
    functions contiguously, so anchored functions (a source-name string in their body) bound a file; functions
    between two anchors of the same file belong to it; the rest are gaps, cut at owner changes and at CHUNK."""
    n = len(rows)
    lab = [None] * n
    kind = [None] * n
    prev = None
    anc = []
    for i, r in enumerate(rows):
        c = anchors(r)
        if not c: continue
        f = prev if prev in c else c[0]
        anc.append((i, f))
        prev = f
    for (i, f), (j, g) in zip(anc, anc[1:]):
        if f == g:
            for k in range(i, j + 1):
                lab[k] = f; kind[k] = 'anchored'
    for i, f in anc:
        lab[i] = f; kind[i] = 'anchored'
    # gaps; an 'unknown' owner between two functions of the same known owner takes that owner
    own = [r['owner'] or 'unknown' for r in rows]
    eo = list(own)
    last = None
    nxt = [None] * n
    cur = None
    for k in range(n - 1, -1, -1):
        if own[k] != 'unknown': cur = own[k]
        nxt[k] = cur
    for k in range(n):
        if own[k] != 'unknown': last = own[k]
        elif last is not None and last == nxt[k]: eo[k] = last
    seq = collections.Counter()
    i = 0
    while i < n:
        if lab[i] is not None:
            i += 1; continue
        j = i
        while j < n and lab[j] is None: j += 1
        before = next((lab[k] for k in range(i - 1, -1, -1) if lab[k] is not None), None)
        after = next((lab[k] for k in range(j, n) if lab[k] is not None), None)
        # runs of equal owner inside the gap, then chunks
        k = i
        while k < j:
            m = k
            while m < j and eo[m] == eo[k]: m += 1
            owner = eo[k]
            cnt = m - k
            parts = max(1, -(-cnt // CHUNK))
            size = -(-cnt // parts)
            for p in range(parts):
                key = (before, after, owner)
                seq[key] += 1
                name = 'gap/%s/%s_to_%s_%02d' % (owner, stem(before) if before else 'start',
                                                 stem(after) if after else 'end', seq[key])
                for q in range(k + p * size, min(m, k + (p + 1) * size)):
                    lab[q] = name; kind[q] = 'gap'
            k = m
        i = j
    return [(lab[k] + '.dec.c', kind[k]) for k in range(n)]


# ---------------------------------------------------------------- planning
def cluster_header(db, cid, disc, r, rel, kind, best, scope_note):
    c = db.clusters.get(cid, {})
    lines = []
    nm = r['name'] or c.get('name_hint', '')
    nsrc = r['name_src'] or c.get('name_src', '')
    ndisc = c.get('ndiscs', '?')
    lines.append(' * %s  %s  owner=%s (%s)  file=%s [%s]' % (cname(cid), cid, r['owner'] or 'unknown',
                                                           r['owner_src'] or '-', rel.replace('.dec.c', ''), kind))
    lines.append(' * name: %s' % ('%s (src=%s)' % (nm, nsrc) if nm else 'none (cluster id only)'))
    if r['inl_names']: lines.append(' * inlined names seen: %s' % r['inl_names'])
    if r['srcfiles']: lines.append(' * source-name strings: %s' % r['srcfiles'])
    addrs = ' '.join('%s=%s' % (d, ('%08x' % int(c[d], 16)) if c.get(d) and c[d] != '-' else '-') for d in DISCS)
    lines.append(' * discs (%s/5): %s' % (ndisc, addrs))
    bd = db.best.get(cid)
    gl = db.vgroups.get(cid, [])
    if len(gl) <= 1:
        var = 'identical after address masking on all discs that have it'
    else:
        var = 'DIFFERS: ' + ' | '.join('+'.join(g) for g in gl)
    lines.append(' * best disc: %s; bodies: %s' % (bd, var))
    lines.append(' * this disc: %s @0x%08x size=%s instrs=%s match=%s score=%s starts=%s%s' % (
        disc, r['a'], r['size'], r['instrs'], r['match'], r['score'], r['starts'], ('  ' + scope_note) if scope_note else ''))
    return '/* ' + '=' * 70 + '\n' + '\n'.join(lines) + '\n */'


def apply_comment(db, cid, disc, r, rel, kind):
    c = db.clusters.get(cid, {})
    ad = ' '.join('%s=%s' % (d, c[d]) for d in DISCS if c.get(d) and c[d] != '-')
    return 'ga2 %s owner=%s file=%s [%s] discs %s/5: %s' % (cid, r['owner'] or 'unknown', rel.replace('.dec.c', ''),
                                                       kind, c.get('ndiscs', '?'), ad)


def desired_name(db, r):
    cid = r['cluster']
    c = db.clusters.get(cid, {})
    nm = r['name'] or c.get('name_hint', '')
    if r['name_src'] == 'ghidra-name' and r['name']:
        return r['name']
    if good_name(nm): return nm
    return cname(cid)


def types_rows(db, disc):
    by_class = {}
    for v in db.vtables:
        if v['delta'] != '0' or v[disc] in ('', '-'): continue
        by_class[v['class']] = max(by_class.get(v['class'], 0), int(v['slot']))
    disp = {c['class']: c['display'] for c in db.classes}

    def dt(x): return re.sub(r'[^A-Za-z0-9_]', '_', x.replace('::', '__'))
    have = {c['class'] for c in db.classes if c[disc + '.vtable'] not in ('', '-')}
    rows = []
    for c in db.classes:
        vt = c[disc + '.vtable']
        ti = c[disc + '.typeinfo']
        if ti in ('', '-'): continue
        vptr = vt.split(';')[0] if vt not in ('', '-') else '-'
        base = '-'
        bl = [b for b in c['bases'].split(';') if b]
        if bl and bl[0] in have and bl[0] in disp and vptr != '-':
            base = dt(disp[bl[0]])
        rows.append((dt(c['display']), c['display'], base, vptr, by_class.get(c['class'], 0),
                     'bases=%s owner=%s status=%s' % (c['bases'] or '-', c['owner'] or '-', c['status'][:20])))
    return rows


def make_plan(db, disc, pa, scope):
    rows = db.fn[disc]
    files = assign_files(rows)
    os.makedirs(os.path.dirname(pa.plan(disc, 'x')), exist_ok=True)
    apply_rows, plan_rows, meta = [], [], []
    for r, (rel, kind) in zip(rows, files):
        cid = r['cluster']
        nm = desired_name(db, r)
        apply_rows.append((r['a'], nm, apply_comment(db, cid, disc, r, rel, kind)))
        best = db.best.get(cid)
        var = db.variant.get((cid, disc))
        bvar = db.variant.get((cid, best)) if best else None
        exp = 1
        note = ''
        if r['sz'] == 0:
            exp = 0; note = 'zero-size start (no body)'
        elif scope == 'cluster' and best and disc != best and var == bvar:
            exp = 0; note = 'same body as best disc'
        hdr = cluster_header(db, cid, disc, r, rel, kind, best, note)
        plan_rows.append((r['a'], 'src/' + rel, exp, hdr))
        c = db.clusters.get(cid, {})
        meta.append((r['a'], cid, c.get('ndiscs', ''), rel, kind, r['owner'] or 'unknown', int(best == disc),
                     exp, var if var is not None else '', note))
    # export order: file, then address
    plan_rows.sort(key=lambda t: (t[1], t[0]))
    with open(pa.plan(disc, 'apply.tsv'), 'w') as f:
        for a, nm, cm in sorted(apply_rows):
            f.write('%x\t%s\t%s\n' % (a, nm, cm.replace('\n', '\\n').replace('\t', ' ')))
    with open(pa.plan(disc, 'export-plan.tsv'), 'w') as f:
        for a, rel, exp, hdr in plan_rows:
            f.write('%x\t%s\t%d\t%s\n' % (a, rel, exp, hdr.replace('\n', '\\n').replace('\t', ' ')))
    with open(pa.plan(disc, 'meta.tsv'), 'w') as f:
        f.write('addr\tcluster\tndiscs\trel\tkind\towner\tis_best\texport\tvariant\tnote\n')
        for m in meta:
            f.write('%x\t%s\n' % (m[0], '\t'.join(str(x) for x in m[1:])))
    with open(pa.plan(disc, 'types.tsv'), 'w') as f:
        for t in types_rows(db, disc):
            f.write('\t'.join(str(x) for x in t) + '\n')
    nfile = len({m[3] for m in meta})
    log('plan %s: %d functions, %d files, %d to export, %d classes' % (
        disc, len(rows), nfile, sum(1 for m in meta if m[7]), len(types_rows(db, disc))))


# ---------------------------------------------------------------- Ghidra runs
def sha_tree(root):
    out = {}
    for dp, dn, fn in os.walk(root):
        for f in fn:
            p = os.path.join(dp, f)
            h = hashlib.sha256()
            with open(p, 'rb') as fh:
                for b in iter(lambda: fh.read(1 << 20), b''): h.update(b)
            out[os.path.relpath(p, root)] = h.hexdigest()
    return out


def write_sha(pa, name):
    cur = sha_tree(pa.orig)
    path = os.path.join(pa.work, name)
    with open(path, 'w') as f:
        for k in sorted(cur): f.write('%s  %s\n' % (cur[k], k))
    return cur


def stage_verify(pa):
    base = os.path.join(pa.work, 'originals-before.sha256')
    if not os.path.exists(base):
        log('no baseline yet'); return 1
    old = {}
    for line in open(base):
        h, k = line.rstrip('\n').split('  ', 1); old[k] = h
    cur = sha_tree(pa.orig)
    bad = [k for k in set(old) | set(cur) if old.get(k) != cur.get(k)]
    write_sha(pa, 'originals-after.sha256')
    log('originals: %d files checked, %d differ from the baseline taken before the first copy' % (len(cur), len(bad)))
    for k in sorted(bad): log('  CHANGED ' + k)
    return 1 if bad else 0


def stage_copy(pa, disc):
    os.makedirs(pa.work, exist_ok=True)
    if not os.path.exists(os.path.join(pa.work, 'originals-before.sha256')):
        write_sha(pa, 'originals-before.sha256')
    w = pa.wdir(disc)
    assert os.path.realpath(w).startswith(os.path.realpath(pa.work) + os.sep)
    for sub in ('%s.rep' % disc, '%s.gpr' % disc):
        p = os.path.join(w, sub)
        if os.path.isdir(p): shutil.rmtree(p)
        elif os.path.exists(p): os.remove(p)
    os.makedirs(w, exist_ok=True)
    shutil.copytree(os.path.join(pa.orig, disc + '.rep'), os.path.join(w, disc + '.rep'))
    shutil.copyfile(os.path.join(pa.orig, disc + '.gpr'), os.path.join(w, disc + '.gpr'))
    log('copy %s: working project at %s' % (disc, w))


def headless(pa, disc, extra, logname, readonly, mem):
    os.makedirs(pa.logs(disc), exist_ok=True)
    cmd = [os.path.join(GHIDRA, 'support', 'analyzeHeadless'), pa.wdir(disc), disc, '-process', '-noanalysis']
    if readonly: cmd.append('-readOnly')
    cmd += ['-scriptPath', HERE]
    cmd += extra
    env = dict(os.environ, GHIDRA_HEADLESS_MAXMEM=mem)
    lp = os.path.join(pa.logs(disc), logname)
    t0 = time.time()
    with open(lp, 'w') as lf:
        rc = subprocess.run(cmd, stdout=lf, stderr=subprocess.STDOUT, env=env, stdin=subprocess.DEVNULL).returncode
    txt = open(lp, errors='replace').read()
    summ = [l.split('> ', 1)[-1] for l in txt.splitlines() if 'summary' in l and 'Ga2' in l]
    log('%s %s: rc=%d %.0fs %s' % (disc, logname, rc, time.time() - t0, ' | '.join(summ)))
    if rc != 0 or 'ERROR' in txt and not summ:
        log('  see %s' % lp)
    return rc, txt


def stage_apply(pa, disc, mem):
    rep = os.path.join(pa.wdir(disc), 'reports')
    os.makedirs(rep, exist_ok=True)
    extra = ['-postScript', 'Ga2Apply.java', pa.plan(disc, 'apply.tsv'), os.path.join(rep, 'apply-report.tsv'),
             '-postScript', 'Ga2Types.java', pa.plan(disc, 'types.tsv'), os.path.join(rep, 'types-report.tsv')]
    return headless(pa, disc, extra, 'apply.log', False, mem)


def stage_export(pa, disc, threads, timeout, mem):
    out = os.path.join(pa.exp, disc)
    if os.path.isdir(out):
        assert os.path.realpath(out).startswith(os.path.realpath(pa.exp) + os.sep)
        shutil.rmtree(out)
    os.makedirs(out)
    extra = ['-postScript', 'Ga2Export.java', pa.plan(disc, 'export-plan.tsv'), os.path.join(pa.exp, disc),
             str(threads), str(timeout), os.path.join(out, 'export-index.tsv')]
    return headless(pa, disc, extra, 'export.log', True, mem)


# ---------------------------------------------------------------- post: best view, variants, index
FUNC_RE = re.compile(r'^//@@FUNC ([0-9a-f]{8})$', re.M)


def parse_export(pa, disc):
    """addr -> (header, body, status) read back from the exported files."""
    res = {}
    root = pa.src(disc)
    for dp, dn, fns in os.walk(root):
        for fn in sorted(fns):
            p = os.path.join(dp, fn)
            t = open(p, encoding='utf-8', errors='replace').read()
            ms = list(FUNC_RE.finditer(t))
            starts = []
            for m in ms:
                h = t.rfind('/* ' + '=' * 70, 0, m.start())
                starts.append(h)
            for i, m in enumerate(ms):
                end = starts[i + 1] if i + 1 < len(ms) else len(t)
                hdr = t[starts[i]:m.start()].rstrip('\n')
                body = t[m.end() + 1:end].rstrip('\n')
                fail = body.startswith('//@@FAIL')
                res[int(m.group(1), 16)] = (hdr, body, 'fail' if fail else 'ok', os.path.relpath(p, root))
    return res


NORM = [(re.compile(r'0x[0-9a-fA-F]{5,}'), '0xADDR'),
        (re.compile(r'\b[A-Za-z_][A-Za-z0-9_]*?_[0-9a-f]{6,8}\b'), 'X_ADDR'),
        (re.compile(r'\b(?:[iu]Ram|[a-z]Ram)[0-9a-f]{6,8}\b'), 'RAM_ADDR'),
        (re.compile(r'/\*.*?\*/'), '')]


def normalise(body):
    body = '\n'.join(l for l in body.split('\n') if not l.startswith('//@@'))
    for rx, rep in NORM: body = rx.sub(rep, body)
    return [l.rstrip() for l in body.split('\n') if l.strip()]


def stage_post(pa, db, discs):
    t0 = time.time()
    data = {}
    for d in discs:
        if os.path.isdir(pa.src(d)):
            data[d] = parse_export(pa, d)
    meta = {}
    for d in data:
        meta[d] = {}
        for r in tsv(pa.plan(d, 'meta.tsv')):
            meta[d][int(r['addr'], 16)] = r
    # per disc index
    idx_lines = ['disc\tfile\tkind\towner\tfunctions\tclusters\tclusters_5disc\tok\tfail']
    summary = {}
    for d in data:
        files = collections.OrderedDict()
        for a, m in sorted(meta[d].items()):
            if m['export'] != '1': continue
            f = files.setdefault(m['rel'], {'kind': m['kind'], 'owner': collections.Counter(), 'n': 0, 'cl': set(), 'cl5': set(),
                                           'ok': 0, 'fail': 0})
            f['n'] += 1; f['cl'].add(m['cluster']); f['owner'][m['owner']] += 1
            if m['ndiscs'] == '5': f['cl5'].add(m['cluster'])
            st = data[d].get(a, (0, 0, 'missing'))[2]
            if st == 'ok': f['ok'] += 1
            else: f['fail'] += 1
        for rel, f in files.items():
            idx_lines.append('\t'.join([d, 'src/' + rel, f['kind'], f['owner'].most_common(1)[0][0], str(f['n']), str(len(f['cl'])),
                                        str(len(f['cl5'])), str(f['ok']), str(f['fail'])]))
        summary[d] = (len(files), sum(f['n'] for f in files.values()), sum(f['ok'] for f in files.values()),
                      len({c for f in files.values() for c in f['cl5']}))
    # best view and variants
    bestdir = os.path.join(pa.exp, 'best')
    vardir = os.path.join(pa.exp, 'variants')
    for p in (bestdir, vardir):
        if os.path.isdir(p): shutil.rmtree(p)
        os.makedirs(p)
    cl_info = {}  # cluster -> per disc addr
    for d in data:
        for a, m in meta[d].items():
            cl_info.setdefault(m['cluster'], {})[d] = a
    best_files = collections.defaultdict(list)
    var_files = collections.defaultdict(list)
    vstats = collections.Counter()
    for cid, per in cl_info.items():
        ok = [d for d in DISCS if d in per and data[d].get(per[d], (0, 0, ''))[2] == 'ok']
        if not ok:
            vstats['no-ok-disc'] += 1
            continue
        want = db.best.get(cid)
        bd = want if want in ok else ok[0]
        bm = meta[bd][per[bd]]
        bhdr, bbody, _, _ = data[bd][per[bd]]
        note = '' if bd == want else '\n// NOTE: best disc %s not available/failed; taken from %s' % (want, bd)
        best_files[bm['rel']].append((per[bd], bhdr + '\n//@@FUNC %08x (%s)%s\n%s\n' % (per[bd], bd, note, bbody)))
        if bm['ndiscs'] == '5': vstats['5disc'] += 1
        # variants: compare normalised decompiled text of every other exported disc against the best one
        bn = normalise(bbody)
        groups = [[bd]]
        reps = [bn]
        for d in ok:
            if d == bd: continue
            n = normalise(data[d][per[d]][1])
            for gi, rep in enumerate(reps):
                if n == rep:
                    groups[gi].append(d); break
            else:
                groups.append([d]); reps.append(n)
        vstats['clusters'] += 1
        if len(groups) > 1:
            vstats['differ'] += 1
            lines = ['## %s %s  best=%s  groups: %s' % (cname(cid), cid, bd, ' | '.join('+'.join(g) for g in groups))]
            for gi in range(1, len(groups)):
                dd = difflib.unified_diff(reps[0], reps[gi], '%s@%08x' % (bd, per[bd]), '%s@%08x' % (groups[gi][0], per[groups[gi][0]]), lineterm='', n=1)
                dl = list(dd)
                lines.append('# %s vs %s: %d changed lines' % (bd, '+'.join(groups[gi]), sum(1 for x in dl if x[:1] in '+-' and x[:3] not in ('+++', '---'))))
                lines += dl[:120]
                if len(dl) > 120: lines.append('... (%d more diff lines)' % (len(dl) - 120))
            var_files[bm['rel']].append((per[bd], '\n'.join(lines) + '\n\n'))
    for rel, items in best_files.items():
        p = os.path.join(bestdir, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', encoding='utf-8') as f:
            for a, t in sorted(items): f.write(t + '\n')
    for rel, items in var_files.items():
        p = os.path.join(vardir, rel.replace('.dec.c', '.diff.txt'))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', encoding='utf-8') as f:
            for a, t in sorted(items): f.write(t)
    with open(os.path.join(pa.exp, 'index.tsv'), 'w') as f:
        f.write('\n'.join(idx_lines) + '\n')
    # best-view index
    with open(os.path.join(bestdir, 'index.tsv'), 'w') as f:
        f.write('file\tclusters\tvariants_differ\n')
        for rel in sorted(best_files):
            f.write('src/%s\t%d\t%d\n' % (rel, len(best_files[rel]), len(var_files.get(rel, []))))
    with open(os.path.join(pa.exp, 'index.md'), 'w') as f:
        f.write('# Ghidra export index\n\nGenerated by ga2_ghidra.py (stage post). Private: raw decompiler output.\n\n')
        f.write('| disc | files | functions exported | decompiled ok | distinct 5-disc clusters |\n|---|---|---|---|---|\n')
        for d, s in summary.items(): f.write('| %s | %d | %d | %d | %d |\n' % ((d,) + s))
        f.write('\nNot exported, by reason (planned but skipped, or decompile failure):\n\n')
        for d in data:
            skip = collections.Counter(m['note'] for m in meta[d].values() if m['export'] != '1')
            bad = collections.Counter()
            for a, m in meta[d].items():
                if m['export'] == '1' and data[d].get(a, (0, 0, 'missing'))[2] != 'ok':
                    bad[data[d].get(a, ('', '//@@FAIL missing', ''))[1][8:60]] += 1
            f.write('- %s: %s\n' % (d, '; '.join('%s: %d' % kv for kv in list(skip.items()) + list(bad.items())) or 'none'))
        nd = sum(1 for c in db.clusters.values() if len(db.vgroups.get(c['cluster'], [])) > 1)
        f.write('\nT1 hash view: %d clusters have bodies that differ after address masking (norm1) between the discs that have them.\n' % nd)
        f.write('\nbest view: %d clusters in %d files (%d are 5-disc clusters); clusters whose decompiled bodies differ across the exported discs: %d of %d compared.\n\n' % (
            sum(len(v) for v in best_files.values()), len(best_files), vstats['5disc'], vstats['differ'], vstats['clusters']))
        f.write('Per-file counts: `index.tsv` (all discs) and `best/index.tsv`. Differences: `variants/`.\n')
    log('post: %s; best view %d files, %d clusters (%d with differing bodies), %.0fs' % (
        ', '.join('%s %d/%d ok' % (d, s[2], s[1]) for d, s in summary.items()), len(best_files),
        sum(len(v) for v in best_files.values()), vstats['differ'], time.time() - t0))


# ---------------------------------------------------------------- driver
def disc_pipeline(pa, disc, stages, a):
    t0 = time.time()
    rc = 0
    if 'copy' in stages: stage_copy(pa, disc)
    if 'apply' in stages:
        rc, txt = stage_apply(pa, disc, a.mem)
        if rc: return rc
    if 'export' in stages:
        rc, txt = stage_export(pa, disc, a.threads, a.timeout, a.mem)
    log('%s pipeline done in %.0fs' % (disc, time.time() - t0))
    return rc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('stage', choices=['run', 'copy', 'plan', 'apply', 'export', 'post', 'verify'])
    ap.add_argument('discs', nargs='*')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--private', default=os.environ.get('GA2_PRIVATE'))
    ap.add_argument('--scope', choices=['all', 'cluster'], default='all',
                    help='all: every function of the disc; cluster: best disc of each cluster plus differing variants')
    ap.add_argument('--threads', type=int, default=4)
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--timeout', type=int, default=90)
    ap.add_argument('--mem', default='3G')
    a = ap.parse_args()
    if not a.private:
        sys.exit('set GA2_PRIVATE (private root) or pass --private')
    pa = Paths(a.private)
    if a.stage == 'verify': sys.exit(stage_verify(pa))
    discs = DISCS if a.all or not a.discs else a.discs
    for d in discs:
        if d not in DISCS: sys.exit('unknown disc ' + d)
    a.jobs = max(1, min(2, a.jobs))   # house rule: at most two headless runs at once
    stages = {'run': ['copy', 'plan', 'apply', 'export', 'post']}.get(a.stage, [a.stage])
    t0 = time.time()
    db = DB()
    if 'plan' in stages:
        for d in discs: make_plan(db, d, pa, a.scope)
    todo = [s for s in stages if s in ('copy', 'apply', 'export')]
    if 'copy' in todo and not os.path.exists(os.path.join(pa.work, 'originals-before.sha256')):
        os.makedirs(pa.work, exist_ok=True)
        write_sha(pa, 'originals-before.sha256')
    rcs = []
    if todo:
        with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
            rcs = list(ex.map(lambda d: disc_pipeline(pa, d, todo, a), discs))
    if 'post' in stages:
        stage_post(pa, db, DISCS if os.path.isdir(os.path.join(pa.exp, DISCS[0])) or a.all else discs)
    if a.stage == 'run':
        stage_verify(pa)
    log('done in %.0fs' % (time.time() - t0))
    sys.exit(1 if any(rcs) else 0)


if __name__ == '__main__':
    main()
