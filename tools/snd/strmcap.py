#!/usr/bin/env python3
"""Reader for the MultiStream capture (GA2_STRM_CAPTURE, task A5a; layout in docs/snd/STREAM.md section 9).

  python3 -I tools/snd/strmcap.py summary <file.strm>      counts per kind, message ids, deliveries, libsd/import calls
  python3 -I tools/snd/strmcap.py calls <file.strm> [N]    one line per call (first N)
  python3 -I tools/snd/strmcap.py msgs <file.strm>         the request messages of every call whose first message is not the poll
  python3 -I tools/snd/strmcap.py deliveries <file.strm>   every sceSifSetDma of the module (IOP buffer, EE address, size, hash) and the reverse RPCs around it
"""
import struct
import sys
from collections import Counter

LIBS = ['libsd', 'sysmem', 'cdvdman', 'ioman', 'sifman', 'timrman', 'stdio']


def records(path):
    b = open(path, 'rb').read()
    assert b[:8] == b'GA2STRM1', 'not a strm capture'
    at = 16
    while at + 8 <= len(b):
        kind = b[at]
        size, = struct.unpack_from('<I', b, at + 4)
        if at + 8 + size > len(b):
            break                               # truncated last record (the run was killed)
        yield kind, memoryview(b)[at + 8:at + 8 + size]
        at += 8 + size


def parse_call(p):
    begin, end, frame = struct.unpack_from('<QQQ', p, 0)
    fno, mode, ssz, rsz, base, npre, npost, nlib = struct.unpack_from('<8I', p, 24)
    pre_cycle, post_cycle, rpc_sp, flags = struct.unpack_from('<QQII', p, 56)
    o = 80
    send = bytes(p[o:o + ssz]); o += ssz
    reply = bytes(p[o:o + rsz]); o += rsz

    def runs(n, o):
        out = []
        for _ in range(n):
            a, s = struct.unpack_from('<II', p, o)
            out.append((a, bytes(p[o + 8:o + 8 + s])))
            o += 8 + s
        return out, o
    pre, o = runs(npre, o)
    post, o = runs(npost, o)
    libs = []
    for _ in range(nlib):
        l, o = parse_lib(p, o)
        libs.append(l)
    return dict(pre_cycle=pre_cycle, post_cycle=post_cycle, rpc_sp=rpc_sp, flags=flags, begin=begin, end=end, frame=frame, fno=fno, mode=mode, send=send, reply=reply, base=base, pre=pre, post=post, libs=libs)


def parse_lib(p, o):
    cycle, ordinal, phase, lib = struct.unpack_from('<QHBB', p, o)
    a = struct.unpack_from('<5I', p, o + 12)
    ra, sp, v0 = struct.unpack_from('<3I', p, o + 32)
    n, = struct.unpack_from('<I', p, o + 44)
    return dict(cycle=cycle, ordinal=ordinal, phase=phase, lib=lib, a=a, ra=ra, sp=sp, v0=v0, blob=bytes(p[o + 48:o + 48 + n])), o + 48 + n


def messages(send):
    """[(cmd, [u16 words])] of a request buffer (header 0x48, count)."""
    if len(send) < 4:
        return None
    ver, n = struct.unpack_from('<hh', send, 0)
    if ver != 0x48:
        return None
    out, o = [], 4
    for _ in range(n):
        if o + 4 > len(send):
            return out
        cmd, argc = struct.unpack_from('<hh', send, o)
        o += 4
        out.append((cmd, list(struct.unpack_from('<%dH' % argc, send, o))))
        o += 2 * argc
    return out


def main():
    mode, path = sys.argv[1], sys.argv[2]
    kinds = Counter(); cmds = Counter(); first = Counter(); nm = Counter(); libs = Counter(); dma = []; sif = []
    n = 0
    for kind, p in records(path):
        kinds[kind] += 1
        if kind == 1:
            c = parse_call(p)
            m = messages(c['send'])
            if mode == 'calls' and n < int(sys.argv[3] if len(sys.argv) > 3 else 40):
                print(n, c['frame'], c['begin'], c['end'] - c['begin'], [x[0] for x in (m or [])], 'pre', len(c['pre']), 'post', len(c['post']), 'libs', len(c['libs']))
            if mode == 'msgs' and m and (m[0][0] != 9 or len(m) > 1):
                print(n, c['frame'], m)
            if m:
                nm[len(m)] += 1
                first[m[0][0]] += 1
                for cmd, a in m:
                    cmds[cmd] += 1
            for l in c['libs']:
                libs[(LIBS[l['lib']] if l['lib'] < 7 else '?', l['ordinal'], l['phase'], l['ra'] - c['base'] < 0x1afc0 if c['base'] else None)] += 1
            n += 1
        elif kind == 2:
            cycle, iop, ee, size, attr, h, head = struct.unpack_from('<Q4IQI', p, 0)
            dma.append((cycle, iop, ee, size, attr, h))
        elif kind == 3:
            cycle, client, fn, ssz = struct.unpack_from('<QIII', p, 0)
            sif.append((cycle, client, fn, struct.unpack_from('<%dI' % (ssz // 4), p, 20)))
    if mode == 'deliveries':
        for d in dma:
            print('cycle %d iop 0x%x -> ee 0x%08x size %d attr 0x%x fnv1a64 %016x' % d)
        for sdesc in sif:
            print('reverse rpc cycle %d client 0x%x fno %d words %s' % (sdesc[0], sdesc[1], sdesc[2], ' '.join('%x' % x for x in sdesc[3])))
    if mode == 'summary':
        print('records by kind', dict(kinds)); print('calls', n); print('first message ids', dict(sorted(first.items())))
        print('all message ids', dict(sorted(cmds.items()))); print('messages per call', dict(sorted(nm.items())))
        print('imports in windows (lib, ordinal, phase, from-module)', dict(sorted(libs.items(), key=str)))
        print('deliveries', len(dma), 'bytes', sum(d[3] for d in dma)); print('reverse RPCs', len(sif), Counter(s[3][0] for s in sif).most_common(6))


if __name__ == '__main__':
    main()
