"""static_report.py <MODULES dir> <out-dir> [--ga2bin <T1 tools dir>]

Static part of the IOP census (all inputs read-only):
  scream-match.tsv/.json  release SCREAM.IRX functions -> SCREAM_D.IRX symbols (scream_match.py)
  scream-commands.tsv     command id -> snd_CMD_* name, debug and release handler addresses, match tier
  stream-commands.tsv     MultiStream message ids -> case label in the 0xc4b8 dispatcher (no names exist)
  irx-modules.tsv         per module: size, exports, imported libraries, RPC servers registered, thread-create sites
The private SCREAM_D type dump is written by mdebug.py (not here)."""
import collections
import json
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from iop import scream_match as sm      # noqa: E402
from iop.irx import Irx                  # noqa: E402
from iop.funcs import Module             # noqa: E402
from iop.rpcsids import scan            # noqa: E402


def callgraph_agreement(rel, dbg, full):
    ok = tot = 0
    for r, (d, tier, sc, rd) in full.items():
        fr, fd = rel.fstart[r], dbg.fstart[d]
        d2r = {v[0]: k for k, v in full.items()}
        cr = {t for k, t in fr.calls if k == 'F' and t in full}
        cd = {d2r[t] for k, t in fd.calls if k == 'F' and t in d2r}
        # inlining makes the release set smaller: count release callees that the debug function also calls
        for t in cr:
            tot += 1
            ok += t in cd
    return ok, tot


def main():
    mods, out = sys.argv[1:3]
    ga = sys.argv[sys.argv.index('--ga2bin') + 1] if '--ga2bin' in sys.argv else None
    os.makedirs(out, exist_ok=True)
    rel, dbg, sd, full, res = sm.run(os.path.join(mods, 'SCREAM.IRX'), os.path.join(mods, 'SCREAM_D.IRX'), out, ga)
    ok, tot = callgraph_agreement(rel, dbg, {r: v for r, v in full.items() if v[1] != 'A'})
    res['callgraph_agreement_nonseed'] = dict(agree=ok, of=tot)
    import statistics
    ratios = collections.defaultdict(list)
    for r_, (d_, tier_, sc_, rd_) in full.items():
        if rel.fstart[r_].size:
            ratios[tier_].append(dbg.fstart[d_].size / rel.fstart[r_].size)
    res['size_ratio_debug_over_release'] = {t: dict(n=len(v), median=round(statistics.median(v), 2),
                                                    p10=round(sorted(v)[len(v) // 10], 2), p90=round(sorted(v)[-max(1, len(v) // 10)], 2))
                                            for t, v in ratios.items()}
    with open(os.path.join(out, 'scream-match.tsv'), 'w') as f:
        f.write('release_addr\tsize\tdebug_addr\tname\ttier\tscore\tround\tseed_source\n')
        for fn in rel.fns:
            r = fn.start
            if r in full:
                d, tier, sc, rd = full[r]
                f.write('%x\t%d\t%x\t%s\t%s\t%.3f\t%d\t%s\n' % (r, fn.size, d, dbg.fstart[d].name, tier, sc, rd, sd.get(r, ('', ''))[1]))
            else:
                f.write('%x\t%d\t\t\tU\t\t\t\n' % (r, fn.size))
        used = {v[0] for v in full.values()}
        f.write('# debug symbols without a release counterpart (inlined, or not matched):\n')
        for fn in dbg.fns:
            if fn.start not in used:
                f.write('#\t%x\t%d\t%s\n' % (fn.start, fn.size, fn.name))
    # commands
    d2r = {v[0]: (r, v[1], v[2]) for r, v in full.items()}
    base_d = dbg.da[0] + 0x3c
    base_r = rel.da[0] + 0x3c
    names = {f.start: f.name for f in dbg.fns}
    with open(os.path.join(out, 'scream-commands.tsv'), 'w') as f:
        f.write('cmd\tname\tdebug_addr\trelease_addr\ttier\trelease_size\n')
        for i in range(71):
            da = dbg.irx.word(base_d + 4 * i)
            ra = rel.irx.word(base_r + 4 * i)
            f.write('%d\t%s\t%x\t%x\t%s\t%d\n' % (i, names.get(da, '?'), da, ra, 'A' if rel.irx.relocs.get(base_r + 4 * i) else '-',
                                                   rel.fn_at(ra).size if rel.fn_at(ra) else 0))
    # multistream
    sirx = Irx(os.path.join(mods, 'STREAM.IRX'))
    smod = Module(sirx, False)
    with open(os.path.join(out, 'stream-commands.tsv'), 'w') as f:
        f.write('msg\tcase_label\n')
        for i in range(117):
            f.write('%d\t%x\n' % (i, sirx.word(0x1c818 + 4 * i)))
    # scream library ordinals imported by STREAM / SCRM_*
    exp_d = [t for t in dbg.irx.tables() if t[0] == 'export'][0][3]
    exp_r = [t for t in rel.irx.tables() if t[0] == 'export'][0][3]
    with open(os.path.join(out, 'scream-exports-used.tsv'), 'w') as f:
        f.write('ordinal\tdebug_name\tdebug_addr\trelease_addr\tstatic_call_sites_in_STREAM\tin_SCRM_ERR\tin_SCRM_MON\n')
        users = {}
        for mn in ('STREAM.IRX', 'SCRM_ERR.IRX', 'SCRM_MON.IRX'):
            irx_, mod_, _ = scan(os.path.join(mods, mn))
            c = collections.Counter()
            for fn in mod_.fns:
                for k, t in fn.calls:
                    if k == 'I' and t[0] == 'scream':
                        c[t[1]] += 1
            users[mn] = c
        for (o, da), (o2, ra) in zip(exp_d, exp_r):
            if da == 0 and ra == 0:
                continue
            tot = sum(users[m].get(o, 0) for m in users)
            f.write('%d\t%s\t%x\t%x\t%d\t%d\t%d\n' % (o, names.get(da, '?'), da, ra, users['STREAM.IRX'].get(o, 0),
                                                         users['SCRM_ERR.IRX'].get(o, 0), users['SCRM_MON.IRX'].get(o, 0)))
    # modules
    with open(os.path.join(out, 'irx-modules.tsv'), 'w') as f:
        f.write('module\tfile_bytes\ttext\tfunctions\texports\timports\trpc_servers\tCreateThread_sites\tStartThread_sites\n')
        for n in sorted(os.listdir(mods)):
            irx, mod, sites = scan(os.path.join(mods, n))
            ct = st = 0
            for fn in mod.fns:
                for k, v in fn.imports:
                    pass
                for k, t in fn.calls:
                    if k == 'I' and t == ('thbase', 4):
                        ct += 1
                    if k == 'I' and t == ('thbase', 6):
                        st += 1
            f.write('%s\t%d\t%d\t%d\t%s\t%s\t%s\t%d\t%d\n' % (
                n, len(irx.b), irx.text_size, len(mod.fns), ','.join(t[1] for t in mod.tables if t[0] == 'export'),
                ','.join(sorted({t[1] for t in mod.tables if t[0] == 'import'})),
                ','.join('0x%08x' % s['sid'] for s in sites if s['sid'] is not None), ct, st))
    json.dump(res, open(os.path.join(out, 'scream-match.json'), 'w'), indent=1, default=lambda o: dict(o))
    print(json.dumps(res, indent=1, default=lambda o: dict(o)))


if __name__ == '__main__':
    main()
