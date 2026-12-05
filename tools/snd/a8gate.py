#!/usr/bin/env python3
"""a8gate: one disc's row of the A8 parity gate.   a8gate.py <work dir> <disc> <emu run> <host tag> [<emu tag>]
Runs the checks of a8cmp.py / a8env.py / a8pcm.py on <disc>-emu-<emu tag>-1 against <disc>-host-<tag>-1..3 and prints one line per check, then GATE PASS / FAIL.
Pass: three identical host runs (wav, state trace, SCREAM capture, event log), the same scene sequence (scene lengths within 5 vsyncs), the same content commands (every SCREAM command
but the polls, the arguments but the bank pointers and sound handles), the poll counts within 5 %, no silent/audible gap seconds and the total PCM energy within 10 %, the memory card equal."""
import os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
import a8cmp  # noqa: E402

work, disc, emu_tag, host_tag = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
a8 = os.path.join(work, 'a8')
emu = '%s-emu-%s-1' % (disc, emu_tag)
hosts = ['%s-host-%s-%d' % (disc, host_tag, i) for i in (1, 2, 3)]
ok = True
def say(name, good, detail=''):
    global ok
    ok &= bool(good)
    print('%-22s %s %s' % (name, 'ok  ' if good else 'FAIL', detail))
import io, contextlib
buf = io.StringIO()
with contextlib.redirect_stdout(buf):
    same = a8cmp.ident(a8, hosts)
say('three-run identity', same, buf.getvalue().strip().splitlines()[-1] if not same else '(wav, trace, capture, event log, rpc trace)')
buf = io.StringIO()
with contextlib.redirect_stdout(buf):
    sc = a8cmp.scenes(a8, emu, hosts[0])
lines = buf.getvalue().splitlines()
say('RPC counts per scene', sc, '; '.join(l.strip() for l in lines if 'DIFF' in l)[:300])
ra, _ = a8cmp.vsync_map(os.path.join(a8, emu + '.trace'))
rb, _ = a8cmp.vsync_map(os.path.join(a8, hosts[0] + '.trace'))
seq = [r[0] for r in ra] == [r[0] for r in rb]
sk = seq and all(abs(x[1] - y[1]) <= 5 and abs(x[2] - y[2]) <= 5 for x, y in zip(ra, rb))
say('scene sequence', sk, 'emu %s | host %s' % (' '.join('%d[%d-%d]' % tuple(r) for r in ra), ' '.join('%d[%d-%d]' % tuple(r) for r in rb)))
x, y = a8cmp.content_sequence(a8, emu), a8cmp.content_sequence(a8, hosts[0])
say('content commands', a8cmp.first_diff(x, y) == -1, '%d / %d' % (len(x), len(y)))
r = subprocess.run([sys.executable, '-I', os.path.join(here, 'a8env.py'), os.path.join(a8, emu + '.wav'), os.path.join(a8, hosts[0] + '.wav')], capture_output=True, text=True)
say('PCM envelope', r.returncode == 0, r.stdout.strip())
ce, ch = os.path.join(work, 'scratch', 'card-' + emu), os.path.join(work, 'scratch', 'card-' + hosts[0])
buf = io.StringIO()
with contextlib.redirect_stdout(buf):
    sv = a8cmp.saves(ce, ch)
say('memory card', sv, buf.getvalue().strip().splitlines()[0] if buf.getvalue().strip() else '')
print('GATE', 'PASS' if ok else 'FAIL', disc)
sys.exit(0 if ok else 1)
