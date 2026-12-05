#!/usr/bin/env python3
"""Reader for the A5b unit records of a MultiStream capture (GA2_STRM_CAPTURE_UNITS=1, task A5b; layout in docs/snd/STREAM.md section 9).

  python3 -I tools/snd/strmunits.py summary <file.strm>     counts per kind and event type, passes, callbacks, nesting, imports per library
  python3 -I tools/snd/strmunits.py hist <file.strm>        the function-entry histogram (kind 9, last record)
  python3 -I tools/snd/strmunits.py unit <file.strm> N      the Nth pass in full (events, imports, deliveries)

Kinds added by A5b: 7 EVT (u64 cycle, u32 seq, u32 type, u32 a, u32 nruns, runs), 8 IMP (a lib record: phase 0/1 libsd call/return, phase 2 a host import),
9 HIST (u32 n, {u32 image offset, u64 count}), 10 REPLY (u64 cycle, u32 receive, u32 size, bytes). EVT types: 1 pass begin, 2 pass end, 3 callback begin (a = image
offset 0x4dec CD callback or 0x16028 SPU transfer callback), 4 callback end, 6 / 7 RPC dispatcher pre / post point (a = call ordinal).
"""
import struct
import sys
from collections import Counter

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from strmcap import records, parse_lib, parse_call, LIBS  # noqa: E402

EVT = {1: 'PASS_BEGIN', 2: 'PASS_END', 3: 'CB_BEGIN', 4: 'CB_END', 6: 'RPC_PRE', 7: 'RPC_POST'}
LIBN = LIBS + ['thbase', 'thsemap', 'sifcmd']


def parse_evt(p):
    cycle, seq, typ, a, n = struct.unpack_from('<QIIII', p, 0)
    o = 24
    runs = []
    for _ in range(n):
        addr, size = struct.unpack_from('<II', p, o)
        runs.append((addr, bytes(p[o + 8:o + 8 + size])))
        o += 8 + size
    return dict(cycle=cycle, seq=seq, type=typ, a=a, runs=runs)


def main():
    mode, path = sys.argv[1], sys.argv[2]
    kinds = Counter(); evt = Counter(); imps = Counter(); dma = 0; rpc = 0; rep = 0
    ctx = []  # nesting
    passes = []; cur = None; nested = Counter(); cbs = Counter(); runbytes = 0; maxrun = 0
    pass_imports = []
    hist = None
    base = 0
    for kind, p in records(path):
        kinds[kind] += 1
        if kind == 5:
            base, = struct.unpack_from('<I', p, 0)
        elif kind == 7:
            e = parse_evt(p)
            evt[EVT.get(e['type'], e['type'])] += 1
            nb = sum(len(r[1]) for r in e['runs']); runbytes += nb; maxrun = max(maxrun, nb)
            t = e['type']
            if t == 1:
                cur = dict(begin=e['cycle'], ev=[], imps=[], dma=[], rpc=[], nested=[])
                passes.append(cur)
            elif t == 2 and cur is not None:
                cur['end'] = e['cycle']; cur = None
            elif cur is not None:
                cur['ev'].append((EVT.get(t, t), e['a']))
                if t in (3, 6): nested[(EVT.get(t), hex(e['a']))] += 1
            if t == 3: cbs[hex(e['a'])] += 1
        elif kind == 8:
            l, _ = parse_lib(p, 0)
            imps[(LIBN[l['lib']] if l['lib'] < len(LIBN) else '?', l['ordinal'], l['phase'])] += 1
            if cur is not None: cur['imps'].append(l)
        elif kind == 2:
            dma += 1
            if cur is not None: cur['dma'].append(struct.unpack_from('<Q4IQ', p, 0))
        elif kind == 3:
            rpc += 1
            if cur is not None: cur['rpc'].append(bytes(p[:]))
        elif kind == 10: rep += 1
        elif kind == 9:
            n, = struct.unpack_from('<I', p, 0)
            hist = [struct.unpack_from('<IQ', p, 4 + 12 * i) for i in range(n)]
    if mode == 'summary':
        print('records by kind', dict(sorted(kinds.items())))
        print('events', dict(evt)); print('callbacks begun', dict(cbs))
        print('passes', len(passes), 'with a nested callback/RPC:', sum(1 for x in passes if x['ev']), dict(nested))
        print('pass length (cycles) max', max((x.get('end', x['begin']) - x['begin']) for x in passes) if passes else 0)
        print('event diff bytes total', runbytes, 'largest', maxrun)
        print('unit imports (lib, ordinal, phase)', dict(sorted(imps.items(), key=str)))
        print('deliveries', dma, 'reverse rpc', rpc, 'replies', rep)
    elif mode == 'hist':
        for off, n in sorted(hist or []):
            print('%x %d' % (off, n))
    elif mode == 'unit':
        u = passes[int(sys.argv[3])]
        print(u['begin'], u.get('end'), u['ev'])
        for l in u['imps']:
            print(LIBN[l['lib']] if l['lib'] < len(LIBN) else '?', l['ordinal'], 'ph', l['phase'], ' '.join('%x' % x for x in l['a']), 'v0=%x' % l['v0'], 'ra=%x' % (l['ra'] - base))
        print('dma', u['dma'], 'rpc', len(u['rpc']))


if __name__ == '__main__':
    main()
