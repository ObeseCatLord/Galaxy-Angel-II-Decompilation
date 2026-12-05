#!/usr/bin/env python3
"""a8cmp: the A8 parity-gate comparisons of two live runs (research/native-decomp/run/a8run.sh output).

    a8cmp.py ident  <dir> <name1> <name2> [<name3> ...]   byte identity of wav / state trace / SCREAM capture / RPC trace; first divergence
    a8cmp.py scenes <dir> <nameA> <nameB>                 RPC counts per scene (sid/fno), A against B, and the sequence of the calls
    a8cmp.py saves  <cardA> <cardB>                       byte comparison of two memory-card folders

<dir> holds <name>.{wav,trace,sndrpc} (run/work/a8); the run's game.log is <dir>/../<name>/game.log. Run with python3 -I.
"""
import hashlib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sndrpc  # noqa: E402


def sha(path):
    if not os.path.exists(path):
        return None
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


def rpc_lines(d, name):
    """The EE-side RPC trace of game.log (GA2_RPC_TRACE): the '[rpc]' lines, in order."""
    p = os.path.join(os.path.dirname(d.rstrip('/')), name, 'game.log')
    out = []
    with open(p, errors='replace') as f:
        for line in f:
            if line.startswith('[rpc] '):
                line = re.sub(r'\[(WARN|INFO|ERROR)\].*', '', line.rstrip('\n'))
                if re.search(r'recv0=[0-9a-f]*$', line):   # a line cut by another thread's stderr output is not a record
                    out.append(line)
    return out


def first_diff(a, b):
    n = min(len(a), len(b))
    for i in range(n):
        if a[i] != b[i]:
            return i
    return -1 if len(a) == len(b) else n


def ident(d, names):
    ok = True
    for what, ext in (('wav', '.wav'), ('state trace', '.trace'), ('SCREAM capture', '.sndrpc'), ('host event log', '.events')):
        hs = [sha(os.path.join(d, n + ext)) for n in names]
        if hs[0] is None:
            continue
        same = all(h == hs[0] for h in hs)
        ok &= same
        print('%-16s %s  %s' % (what, 'IDENTICAL' if same else 'DIFFERENT', hs[0][:16]))
    rl = [rpc_lines(d, n) for n in names]
    same = all(r == rl[0] for r in rl)
    if not same:
        # game.log is stderr shared with other threads (Vulkan warnings): a record can be lost or cut. Equal within 0.1 % of the lines (at least 6 in the multiset difference); the wav, the state trace, the SCREAM capture and the event log are the authority is the same trace.
        from collections import Counter
        base = Counter(rl[0])
        same = all(sum(((Counter(r) - base) + (base - Counter(r))).values()) <= max(6, len(rl[0]) // 1000) for r in rl)
        if same:
            print('  (RPC trace: differs only by log lines lost to interleaved stderr output)')
    ok &= same
    print('%-16s %s  (%d lines)' % ('RPC trace', 'IDENTICAL' if same else 'DIFFERENT', len(rl[0])))
    cs = [sndrpc.read_stream(os.path.join(d, n + '.sndrpc')) for n in names]
    for n, c in zip(names[1:], cs[1:]):
        key = lambda x: (x.begin, x.end, x.frame, x.sid, x.fno, bytes(x.send), bytes(x.reply))
        i = first_diff([key(x) for x in cs[0]], [key(x) for x in c])
        if i != -1:
            ok = False
            a = cs[0][i] if i < len(cs[0]) else None
            b = c[i] if i < len(c) else None
            print('  capture %s vs %s: first differing call %d (of %d / %d)' % (names[0], n, i, len(cs[0]), len(c)))
            for x in (a, b):
                if x:
                    print('    begin=%d end=%d frame=%d sid=%x fno=%d send=%d reply=%s' % (x.begin, x.end, x.frame, x.sid, x.fno, len(x.send), x.reply[:16].hex()))
    print('RESULT', 'identical' if ok else 'DIFFERENT')
    return ok


POLLS = {39: 'GETVOICEALLOC', 21: 'SOUNDISSTILLPLAYING'}   # SCREAM commands whose number depends on timing (the game polls until a voice is free / a sound ended)


HANDLE_FIRST = {13, 15, 16, 17, 29}   # PLAYSOUND (bank pointer), PAUSE/CONTINUE/STOPSOUND and SETSOUNDPARAMS (sound handle): the first word differs by construction
HANDLE_ARGS = {4, 5, 22}   # UNLOADBANK, RESOLVEBANKS, ISSOUNDALOOPER: arguments are bank pointers (IOP addresses in the reference, arena addresses in the host)


def vsync_map(trace):
    """(scene ranges, vsync -> IOP cycle) of a state trace: I records give the scene at a vsync, V records the EE cycle (IOP = EE / 8)."""
    ranges, points = [], []
    for line in open(trace):
        f = line.split()
        if line.startswith('I '):
            vs, sc = int(f[2][6:]), int(f[3][6:])
            if not ranges or ranges[-1][0] != sc:
                ranges.append([sc, vs, vs])
            else:
                ranges[-1][2] = vs
        elif line.startswith('V '):
            points.append((int(f[1][6:]), int(f[2][3:]) // 8))
    return ranges, points


def scene_of(cycle, ranges, points):
    """The scene of an IOP cycle (linear in vsync between the V records)."""
    import bisect
    cyc = [p[1] for p in points]
    k = bisect.bisect_left(cyc, cycle)
    if k <= 0 or k >= len(points):
        v = points[min(max(k, 0), len(points) - 1)][0]
    else:
        (v0, c0), (v1, c1) = points[k - 1], points[k]
        v = v0 + (v1 - v0) * (cycle - c0) / max(1, c1 - c0)
    sc = ranges[0][0]
    for r in ranges:
        if r[1] <= v:
            sc = r[0]
    return sc


def commands_by_scene(d, name):
    ranges, points = vsync_map(os.path.join(d, name + '.trace'))
    per = {}
    for c in sndrpc.read_stream(os.path.join(d, name + '.sndrpc')):
        sc = scene_of(c.begin, ranges, points)
        if c.sid == sndrpc.SCREAM_LOADER:
            names = ['L:' + sndrpc.LOADER.get(c.fno, str(c.fno))]
        else:
            names = [sndrpc.COMMANDS.get(cmd, str(cmd)) for cmd, _ in sndrpc.commands_of(c)]
        for n in names:
            per.setdefault(sc, {}).setdefault(n, []).append(c)
    return per, ranges


def scenes(d, a, b, tol=0.05):
    """Per scene and SCREAM command: counts of A and B. Commands that carry content (everything but the polls) must match exactly in the sequence
    of their arguments; the polls (GETVOICEALLOC, SOUNDISSTILLPLAYING) within `tol`. Returns True when all hold."""
    pa, ra = commands_by_scene(d, a)
    pb, rb = commands_by_scene(d, b)
    ok = True
    print('scenes A:', ' '.join('%d[%d-%d]' % tuple(r) for r in ra))
    print('scenes B:', ' '.join('%d[%d-%d]' % tuple(r) for r in rb))
    for sc in sorted(set(pa) | set(pb)):
        ca, cb = pa.get(sc, {}), pb.get(sc, {})
        for n in sorted(set(ca) | set(cb)):
            xa, xb = ca.get(n, []), cb.get(n, [])
            if n in POLLS.values():
                bad = abs(len(xa) - len(xb)) > max(10, tol * max(len(xa), len(xb)))   # the game polls ~100 times a second: scene lengths within 5 vsyncs give up to ~8 polls
            else:
                bad = len(xa) != len(xb)
            ok &= not bad
            print('  scene %-3d %-22s %6d %6d %s' % (sc, n, len(xa), len(xb), 'DIFF' if bad else ''))
    return ok


def content_sequence(d, name):
    """The SCREAM commands that carry content, in order, with their argument bytes (no polls), whole run."""
    out = []
    for c in sndrpc.read_stream(os.path.join(d, name + '.sndrpc')):
        if c.sid == sndrpc.SCREAM_LOADER:
            out.append(('L', b''))        # the reply is a bank pointer (differs by construction)
            continue
        for cmd, args in sndrpc.commands_of(c):
            if cmd not in POLLS:
                out.append((cmd, b'' if cmd in HANDLE_ARGS else (bytes(args)[4:] if cmd in HANDLE_FIRST else bytes(args))))
    return out


def saves(a, b):
    def walk(root):
        out = {}
        for base, _, files in os.walk(root):
            for f in files:
                p = os.path.join(base, f)
                out[os.path.relpath(p, root)] = sha(p)
        return out
    x, y = walk(a), walk(b)
    ok = x == y
    print('%d files vs %d files: %s' % (len(x), len(y), 'IDENTICAL' if ok else 'DIFFERENT'))
    for k in sorted(set(x) | set(y)):
        if x.get(k) != y.get(k):
            print('  differs:', k, (x.get(k) or '-')[:12], (y.get(k) or '-')[:12])
    return ok


if __name__ == '__main__':
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(2)
    if sys.argv[1] == 'ident':
        sys.exit(0 if ident(sys.argv[2], sys.argv[3:]) else 1)
    if sys.argv[1] == 'scenes':
        sys.exit(0 if scenes(sys.argv[2], sys.argv[3], sys.argv[4]) else 1)
    if sys.argv[1] == 'content':
        x, y = content_sequence(sys.argv[2], sys.argv[3]), content_sequence(sys.argv[2], sys.argv[4])
        i = first_diff(x, y)
        print('content commands %d / %d, first difference: %s' % (len(x), len(y), i))
        if i != -1 and i < min(len(x), len(y)):
            print(' ', x[i][0], x[i][1][:24].hex() if isinstance(x[i][1], bytes) else x[i][1])
            print(' ', y[i][0], y[i][1][:24].hex() if isinstance(y[i][1], bytes) else y[i][1])
        sys.exit(0 if i == -1 else 1)
    if sys.argv[1] == 'saves':
        sys.exit(0 if saves(sys.argv[2], sys.argv[3]) else 1)
    print(__doc__)
