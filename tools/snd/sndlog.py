#!/usr/bin/env python3
"""sndlog: read a sound event log written by ga2_snd_harness (format: docs/snd/EVENTLOG.md).

    python3 -I tools/snd/sndlog.py summary <events.log>
    python3 -I tools/snd/sndlog.py calls   <events.log> [--ordinal N] [--max N]   # libsd calls with the SPU writes/DMA inside
    python3 -I tools/snd/sndlog.py voices  <events.log> [--max N]                 # key-on/off and parameter events
"""
import sys
from collections import Counter, defaultdict

ORD = {4: 'Init', 5: 'SetParam', 6: 'GetParam', 7: 'SetSwitch', 8: 'GetSwitch', 9: 'SetAddr', 10: 'GetAddr',
       11: 'SetCoreAttr', 12: 'GetCoreAttr', 13: 'Note2Pitch', 14: 'Pitch2Note', 15: 'ProcBatch', 16: 'ProcBatchEx',
       17: 'VoiceTrans', 18: 'BlockTrans', 19: 'VoiceTransStatus', 20: 'BlockTransStatus', 21: 'SetTransCallback',
       22: 'SetIRQCallback', 23: 'SetEffectAttr', 24: 'GetEffectAttr', 25: 'ClearEffectWorkArea',
       26: 'SetTransIntrHandler', 27: 'SetSpu2IntrHandler', 28: 'GetTransIntrHandlerArgument',
       29: 'GetSpu2IntrHandlerArgument', 30: 'StopTrans'}


class Rec:
    __slots__ = ('kind', 'cycle', 'f', 'raw')

    def __init__(self, line):
        self.raw = line
        p = line.split()
        self.kind, self.cycle, self.f = p[0], int(p[1]), p[2:]


def read(path):
    out = []
    for line in open(path):
        if line.startswith('#') or not line.strip():
            continue
        out.append(Rec(line.rstrip('\n')))
    return out


def summary(path):
    recs = read(path)
    c = Counter(r.kind for r in recs)
    print('records:', dict(sorted(c.items())))
    o = Counter(int(r.f[0]) for r in recs if r.kind == 'L')
    print('libsd calls:', ', '.join('%d %s x%d' % (k, ORD.get(k, '?'), v) for k, v in sorted(o.items())))
    print('last cycle:', recs[-1].cycle if recs else 0)


def calls(path, only, limit):
    """Groups S/D records between an L and its Y of the same sp (innermost open call)."""
    recs = read(path)
    open_calls, shown, overlap = [], 0, 0
    for r in recs:
        if r.kind == 'L':
            sp = r.f[6]
            open_calls.append({'ord': int(r.f[0]), 'args': r.f[1:6], 'sp': sp, 'cycle': r.cycle, 'ev': [], 'extra': r.f[7:]})
            if len(open_calls) > 1:
                overlap += 1
        elif r.kind in 'SDQ' and open_calls:
            open_calls[-1]['ev'].append(r)
        elif r.kind == 'Y':
            sp = r.f[2]
            for i in range(len(open_calls) - 1, -1, -1):
                if open_calls[i]['sp'] == sp:
                    c = open_calls.pop(i)
                    if only is None or c['ord'] == only:
                        shown += 1
                        if shown <= limit:
                            print('%d %s(%s) @%d -> %s %s' % (c['ord'], ORD.get(c['ord'], '?'), ' '.join(c['args']), c['cycle'], r.f[1], ' '.join(c['extra'])))
                            for e in c['ev']:
                                print('    %s %s' % (e.kind, ' '.join(e.f)))
                    break
    print('calls shown %d, overlapping brackets seen %d' % (min(shown, limit), overlap))


def voices(path, limit):
    n = 0
    for r in read(path):
        if r.kind in 'VP':
            n += 1
            if n <= limit:
                print(r.raw)
    print('voice records', n)


if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) < 2:
        print(__doc__)
        sys.exit(2)
    def opt(name, default):
        return int(a[a.index(name) + 1]) if name in a else default
    if a[0] == 'summary':
        summary(a[1])
    elif a[0] == 'calls':
        calls(a[1], opt('--ordinal', None), opt('--max', 50))
    elif a[0] == 'voices':
        voices(a[1], opt('--max', 50))
    else:
        print(__doc__)
        sys.exit(2)
