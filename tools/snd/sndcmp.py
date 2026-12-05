#!/usr/bin/env python3
"""sndcmp: compare two runs of the sound system (task A7b).

A run is what the reference harness (ga2_snd_harness) or the host sound system (GA2_SND=host, ga2d_snd_play) wrote: an event log (docs/snd/EVENTLOG.md
section 3) and the PCM of the Device (WAV, or raw 48 kHz stereo s16le as the harness writes it). Two runs of the same stream compare at three levels:

  L2 (events)  the RPC calls (sid, fno, payload hash, reply hash), the libsd calls, the sound-RAM DMA blocks, the SPU2 register writes and the voice events
               (key-on / key-off with their pitch, volumes, envelope and start addresses). Time is the output sample (cycle / 768); a time difference is
               reported in samples and in ticks (200 samples), never hidden.
  L3 (audio)   the two PCM streams, after the best alignment within a window of +-N frames: relative RMS error, SNR, peak difference, share of exactly equal
               frames, onset difference, per-second energy ratio.

    sndcmp.py events A.log B.log [--json F]
    sndcmp.py wav    A B [--max-shift N] [--json F]            (A, B: .wav or .s16le)
    sndcmp.py run    A_DIR B_DIR [--json F]                    (a directory holds events.log and pcm.wav or pcm.s16le)
    sndcmp.py tolerance --out tol.json --pair A_DIR B_DIR [--pair ...] [--margin 1.25]
    sndcmp.py check  A_DIR B_DIR --tolerance tol.json         (exit 0: within tolerance, 1: outside, 2: bad input)

The tolerance file is computed from reference pairs: runs of the reference (the real SCREAM.IRX) that legitimately differ only in timing (the game's own run
against the harness's replay of the same stream, or the same stream replayed with another clock offset). Each metric of the tolerance is the worst value
the reference pairs show, times a margin, plus a floor (so that a pair of identical runs, whose own difference is zero, does not demand zero from a
different implementation); see docs/snd/SNDCMP.md for the numbers and what they mean.
"""
import argparse
import json
import os
import re
import sys
import wave

import numpy as np

SAMPLE_CYCLES = 768
TICK_SAMPLES = 200


# ---- event logs ---------------------------------------------------------------------------------------------------------------------------------
class Events:
    def __init__(self, path):
        self.path = path
        self.rpc = []        # (sid, fno, send_hash, reply_hash, nsend, nreply)
        self.rpc_t = []
        self.libsd = []      # (ordinal, a0..a3)  (a4 and sp are not compared: the context differs between the real driver and the host)
        self.libsd_t = []
        self.dma = []        # (core, dir, tsa, words, hash)
        self.dma_t = []
        self.regs = []       # (offset, value)
        self.regs_t = []
        self.voices = {}     # (core, voice) -> list of (sample, on, params)
        self.counts = {}
        with open(path) as f:
            for line in f:
                if not line.strip() or line[0] == '#':
                    continue
                p = line.split()
                k = p[0]
                self.counts[k] = self.counts.get(k, 0) + 1
                cycle = int(p[1])
                if k == 'R':
                    sid = p[4]
                    fno = int(p[5])
                    s = re.match(r'send=(\d+):([0-9a-f]+)', p[6])
                    r = re.match(r'reply=(\d+):([0-9a-f]+)', p[7])
                    words = p[8:]
                    # a loader reply is a bank pointer (an IOP address in the reference, an arena address in the host): only whether it is zero
                    reply = ('nz' if words and int(words[0], 16) else 'z') if sid == '123457' else r.group(2)
                    self.rpc.append((sid, fno, s.group(2), reply, int(s.group(1)), int(r.group(1))))
                    self.rpc_t.append(cycle)
                elif k == 'L':
                    self.libsd.append((int(p[2]),) + tuple(p[3:7]))
                    self.libsd_t.append(cycle)
                elif k == 'D':
                    d = dict(x.split('=') for x in p[4:] if '=' in x)
                    self.dma.append((int(p[2]), p[3], d['tsa'], int(d['words']), d['hash']))
                    self.dma_t.append(cycle)
                elif k == 'S':
                    self.regs.append((int(p[2], 16), int(p[3], 16)))
                    self.regs_t.append(cycle)
                elif k == 'V':
                    sample, core, voice, onoff = int(p[2]), int(p[3]), int(p[4]), p[5]
                    params = tuple(p[6:]) if onoff == 'ON' else ()
                    self.voices.setdefault((core, voice), []).append((sample, onoff == 'ON', params))


def shifts_summary(values):
    if not len(values):
        return {'n': 0, 'max_abs': 0, 'mean_abs': 0.0, 'p99_abs': 0, 'nonzero': 0}
    a = np.abs(np.asarray(values, dtype=np.int64))
    return {'n': int(len(a)), 'max_abs': int(a.max()), 'mean_abs': float(a.mean()), 'p99_abs': int(np.percentile(a, 99)), 'nonzero': int((a != 0).sum())}


def seq_compare(a, b):
    """Index-by-index comparison of two sequences: (equal, differing, first differing index or -1, length difference)."""
    n = min(len(a), len(b))
    diff = [i for i in range(n) if a[i] != b[i]]
    return {'a': len(a), 'b': len(b), 'compared': n, 'differ': len(diff), 'first_diff': diff[0] if diff else -1}


def compare_events(pa, pb):
    A, B = Events(pa), Events(pb)
    rep = {'counts_a': A.counts, 'counts_b': B.counts}
    # RPC: the calls in order; the payload hash must be equal (the same stream), the reply hash is the driver's answer
    rep['rpc'] = seq_compare([(x[0], x[1], x[3]) for x in A.rpc], [(x[0], x[1], x[3]) for x in B.rpc])
    rep['rpc_send'] = seq_compare([x[:3] for x in A.rpc], [x[:3] for x in B.rpc])
    n = min(len(A.rpc), len(B.rpc))
    rep['rpc_time_shift_samples'] = shifts_summary([(A.rpc_t[i] - B.rpc_t[i]) // SAMPLE_CYCLES for i in range(n)])
    def both(x, y, what):
        if x and y:
            return True
        rep.setdefault('skipped', []).append(what + ': ' + ('A' if not x else 'B') + ' has none')
        return False

    # libsd calls (ordinal and first argument: the two writers print a different number of arguments) and DMA blocks
    if both(A.libsd, B.libsd, 'libsd calls'):
        rep['libsd'] = seq_compare([x[:2] for x in A.libsd], [x[:2] for x in B.libsd])
    if both(A.dma, B.dma, 'dma blocks'):
        # the host loads a bank in one transfer where the reference used pieces (DV-102): contiguous writes are merged and compared as (core, direction, tsa, words)
        def coalesce(blocks):
            out = []
            for core, d, tsa, words, h in blocks:
                t = int(tsa, 16)
                end = out[-1][2] + out[-1][3] if out else 0
                # contiguous, or the next piece starts inside the previous one's 64-byte padding (the DMA moves whole 64-byte blocks)
                if out and out[-1][0] == core and out[-1][1] == d and end - 32 <= t <= end:
                    out[-1] = (core, d, out[-1][2], t + words - out[-1][2])
                else:
                    out.append((core, d, t, words))
            return out
        ca2, cb2 = coalesce(A.dma), coalesce(B.dma)
        rep['dma_blocks'] = seq_compare(A.dma, B.dma)
        # the end of a merged transfer is compared to within one 64-byte block (the last piece's padding)
        n2 = min(len(ca2), len(cb2))
        bad = [i for i in range(n2) if ca2[i][:3] != cb2[i][:3] or abs(ca2[i][3] - cb2[i][3]) > 32]
        rep['dma'] = {'a': len(ca2), 'b': len(cb2), 'compared': n2, 'differ': len(bad), 'first_diff': bad[0] if bad else -1}
    # register writes
    if both(A.regs, B.regs, 'register writes'):
        rep['regs'] = seq_compare(A.regs, B.regs)
        ca, cb = {}, {}
        for o, v in A.regs:
            ca[o] = ca.get(o, 0) + 1
        for o, v in B.regs:
            cb[o] = cb.get(o, 0) + 1
        rep['regs_multiset_equal'] = ca == cb
    if not both(A.voices, B.voices, 'voice events'):
        return rep
    # voices: per (core, voice) the event sequence must agree in kind and parameters; time shift per matched event
    keys = sorted(set(A.voices) | set(B.voices))
    shifts, kind_bad, param_bad, count_bad, matched = [], 0, 0, 0, 0
    first_bad = None
    for key in keys:
        va, vb = A.voices.get(key, []), B.voices.get(key, [])
        if len(va) != len(vb):
            count_bad += 1
            if first_bad is None:
                first_bad = 'voice %s: %d events vs %d' % (key, len(va), len(vb))
        for ea, eb in zip(va, vb):
            matched += 1
            if ea[1] != eb[1]:
                kind_bad += 1
                continue
            if ea[2] != eb[2]:
                param_bad += 1
                if first_bad is None:
                    first_bad = 'voice %s at sample %d / %d: %s vs %s' % (key, ea[0], eb[0], ea[2], eb[2])
            shifts.append(ea[0] - eb[0])
    rep['voice_events'] = {'voices': len(keys), 'matched': matched, 'voices_with_different_count': count_bad, 'kind_mismatch': kind_bad,
                           'param_mismatch': param_bad, 'time_shift_samples': shifts_summary(shifts), 'first_problem': first_bad}
    return rep


# ---- PCM ---------------------------------------------------------------------------------------------------------------------------------------
def load_pcm(path):
    if path.endswith('.wav'):
        with wave.open(path, 'rb') as w:
            if w.getnchannels() != 2 or w.getsampwidth() != 2 or w.getframerate() != 48000:
                raise SystemExit('%s: not 48 kHz stereo 16 bit' % path)
            raw = w.readframes(w.getnframes())
            data = np.frombuffer(raw, dtype='<i2')
            # a streamed WAV whose header was not finished (the run was killed): the frames written are used
    else:
        data = np.fromfile(path, dtype='<i2')
    if len(data) % 2:
        data = data[:-1]
    return data.reshape(-1, 2).astype(np.int32)


def best_shift(a, b, max_shift):
    """The lag d (a[i + d] ~ b[i]) with the smallest squared error over the first active stretch. The search is centred on the onset difference of the two
    streams (the first non-zero frames) and covers +-max_shift around it: correlation of two slow, periodic sounds has no sharp peak, the error does."""
    na, nb = np.nonzero((a != 0).any(axis=1))[0], np.nonzero((b != 0).any(axis=1))[0]
    if len(na) == 0 or len(nb) == 0:
        return 0
    centre = int(na[0]) - int(nb[0])
    start = int(nb[0])
    length = min(len(b) - start, 200000)
    y = b[start:start + length, 0].astype(np.float64)
    best, best_d = None, centre
    for d in range(centre - max_shift, centre + max_shift + 1):
        lo = start + d
        if lo < 0 or lo + length > len(a):
            continue
        err = float(((a[lo:lo + length, 0].astype(np.float64) - y) ** 2).sum())
        if best is None or err < best:
            best, best_d = err, d
    return best_d


def errors(a, b, d):
    """Compare a[i + d] with b[i] over the frames both streams have."""
    if d >= 0:
        x, y = a[d:], b
    else:
        x, y = a, b[-d:]
    n = min(len(x), len(y))
    return _stats(x[:n], y[:n])


def _stats(x, y):
    n = len(x)
    x, y = x.astype(np.int64), y.astype(np.int64)
    diff = x - y
    energy = float((x.astype(np.float64) ** 2).sum()) + 1e-9
    err = float((diff.astype(np.float64) ** 2).sum())
    return {'frames': int(n), 'rel_rms': float(np.sqrt(err / energy)), 'snr_db': float(10 * np.log10(energy / (err + 1e-9))) if err > 0 else float('inf'),
            'max_abs_diff': int(np.abs(diff).max()) if n else 0, 'equal_frames_share': float((diff == 0).all(axis=1).mean()) if n else 1.0,
            '_energy': energy, '_err': err}


BLOCK = 24000   # frames of one alignment window (0.5 s)


def windowed(a, b, first_lag, search):
    """Block-wise alignment: every window of b is matched to a at its own lag (searched +-`search` around the previous window's), because the two clocks
    drift (the reference's timer is not an exact 240 Hz, DV-111) and each sound starts at its own offset. Returns the aggregate and the lags used."""
    lag = first_lag
    err = energy = 0.0
    peak = 0
    lags, equal, total = [], 0, 0
    for start in range(0, len(b) - BLOCK + 1, BLOCK):
        y = b[start:start + BLOCK]
        if not (y != 0).any() and not (a[max(0, start + lag):max(0, start + lag) + BLOCK] != 0).any():
            continue
        best, best_d = None, lag
        for d in range(lag - search, lag + search + 1):
            lo = start + d
            if lo < 0 or lo + BLOCK > len(a):
                continue
            e = float(((a[lo:lo + BLOCK, 0].astype(np.float64) - y[:, 0]) ** 2).sum())
            if best is None or e < best:
                best, best_d = e, d
        lo = start + best_d
        if lo < 0 or lo + BLOCK > len(a):
            continue
        st = _stats(a[lo:lo + BLOCK], y)
        err += st['_err']
        energy += st['_energy']
        peak = max(peak, st['max_abs_diff'])
        equal += int(round(st['equal_frames_share'] * BLOCK))
        total += BLOCK
        lags.append((start, best_d))
        lag = best_d
    return {'frames': total, 'rel_rms': float(np.sqrt(err / (energy + 1e-9))), 'max_abs_diff': peak,
            'snr_db': float(10 * np.log10((energy + 1e-9) / (err + 1e-9))) if err > 0 else float('inf'), 'equal_frames_share': equal / total if total else 1.0,
            'windows': len(lags), 'lag_min': min(d for _, d in lags) if lags else 0, 'lag_max': max(d for _, d in lags) if lags else 0}


def compare_pcm(pa, pb, max_shift=TICK_SAMPLES, lead_a=0, lead_b=0):
    """lead_*: frames at the start of a stream that precede the event log's origin (the reference harness's Device exists before its first call: its
    summary.txt gives pcm_frames and replay_cycles; the host's timeline starts at its first call)."""
    a, b = load_pcm(pa)[lead_a:], load_pcm(pb)[lead_b:]
    nza, nzb = np.nonzero((a != 0).any(axis=1))[0], np.nonzero((b != 0).any(axis=1))[0]
    rep = {'frames_a': int(len(a)), 'frames_b': int(len(b)), 'nonzero_a': int(len(nza)), 'nonzero_b': int(len(nzb)),
           'peak_a': int(np.abs(a).max()) if len(a) else 0, 'peak_b': int(np.abs(b).max()) if len(b) else 0,
           'first_nonzero_a': int(nza[0]) if len(nza) else -1, 'first_nonzero_b': int(nzb[0]) if len(nzb) else -1}
    rep['onset_diff_frames'] = rep['first_nonzero_a'] - rep['first_nonzero_b'] if len(nza) and len(nzb) else None
    rep['identical'] = bool(len(a) == len(b) and np.array_equal(a, b))
    if rep['identical'] or not (len(nza) and len(nzb)):
        rep['lag0'] = errors(a, b, 0)
        rep['best_lag'] = 0
        rep['lag_range'] = 0
        rep['aligned'] = rep['lag0']
    else:
        rep['lag0'] = errors(a, b, 0)
        d = best_shift(a, b, max_shift)
        rep['best_lag'] = int(d)
        rep['aligned'] = windowed(a, b, d, TICK_SAMPLES)
        rep['lag_range'] = rep['aligned']['lag_max'] - rep['aligned']['lag_min']
    # energy per second (mono RMS): the largest relative difference of a second's energy
    n = min(len(a), len(b)) // 48000
    if n:
        ea = np.array([np.sqrt((a[i * 48000:(i + 1) * 48000].astype(np.float64) ** 2).mean()) for i in range(n)])
        eb = np.array([np.sqrt((b[i * 48000:(i + 1) * 48000].astype(np.float64) ** 2).mean()) for i in range(n)])
        mask = (ea > 20) | (eb > 20)   # seconds that are audible in either stream (reverb tails of a few units of RMS are not compared)
        rep['energy_ratio_max_dev'] = float(np.abs(np.log2((ea[mask] + 1) / (eb[mask] + 1))).max()) if mask.any() else 0.0
    for k in ('lag0', 'aligned'):
        rep[k] = {x: y for x, y in rep[k].items() if not x.startswith('_')}
    return rep


# ---- directory-level run, tolerance ----------------------------------------------------------------------------------------------------------
def pcm_of(directory):
    for name in ('pcm.wav', 'pcm.s16le'):
        p = os.path.join(directory, name)
        if os.path.exists(p):
            return p
    raise SystemExit('%s: no pcm.wav or pcm.s16le' % directory)


def lead_of(directory):
    """Frames of the PCM before the event log's origin: pcm_frames - replay_cycles / 768 of a harness summary.txt (0 for a host run, which has none)."""
    path = os.path.join(directory, 'summary.txt')
    if not os.path.exists(path):
        return 0
    kv = {}
    for line in open(path):
        p = line.split()
        if len(p) >= 2:
            kv[p[0]] = p[1]
    if 'pcm_frames' in kv and 'replay_cycles' in kv:
        return max(0, int(kv['pcm_frames']) - int(kv['replay_cycles']) // SAMPLE_CYCLES)
    return 0


def remapped_of(directory):
    path = os.path.join(directory, 'summary.txt')
    if os.path.exists(path):
        for line in open(path):
            p = line.split()
            if p and p[0] == 'remapped':
                return int(p[1])
    return 0


def compare_run(da, db):
    ev = compare_events(os.path.join(da, 'events.log'), os.path.join(db, 'events.log')) if os.path.exists(os.path.join(da, 'events.log')) and os.path.exists(os.path.join(db, 'events.log')) else None
    la, lb = lead_of(da), lead_of(db)
    rep = {'a': da, 'b': db, 'events': ev, 'pcm': compare_pcm(pcm_of(da), pcm_of(db), lead_a=la, lead_b=lb), 'lead_frames': [la, lb],
           'remapped_payloads': remapped_of(da) + remapped_of(db)}
    return rep


def metrics(rep):
    """The numbers a tolerance bounds (all non-negative, smaller is closer)."""
    m = {}
    p = rep['pcm']
    m['pcm_aligned_rel_rms'] = p['aligned']['rel_rms']
    m['pcm_aligned_max_abs_diff'] = p['aligned']['max_abs_diff']
    m['pcm_lag_range'] = p.get('lag_range', 0)
    m['pcm_onset_diff_abs'] = abs(p['onset_diff_frames']) if p['onset_diff_frames'] is not None else 0
    m['pcm_energy_ratio_max_dev'] = p.get('energy_ratio_max_dev', 0.0)
    m['pcm_frames_diff_abs'] = abs(p['frames_a'] - p['frames_b'])
    m['pcm_peak_ratio_dev'] = abs(p['peak_a'] - p['peak_b']) / max(1, max(p['peak_a'], p['peak_b']))
    e = rep['events']
    if e:
        if 'voice_events' in e:
            m['voice_count_mismatch'] = e['voice_events']['voices_with_different_count']
            m['voice_kind_mismatch'] = e['voice_events']['kind_mismatch']
            m['voice_param_mismatch'] = e['voice_events']['param_mismatch']
            m['voice_time_shift_max_samples'] = e['voice_events']['time_shift_samples']['max_abs']
        m['rpc_send_differ'] = e['rpc_send']['differ'] + abs(e['rpc_send']['a'] - e['rpc_send']['b'])
        m['rpc_reply_differ'] = e['rpc']['differ'] + abs(e['rpc']['a'] - e['rpc']['b'])
        if 'dma' in e:
            m['dma_differ'] = e['dma']['differ'] + abs(e['dma']['a'] - e['dma']['b'])
    return m


# floors: what a different implementation may differ by even when the reference pairs differ by nothing (the unit is the metric's own)
FLOORS = {'pcm_aligned_rel_rms': 0.002, 'pcm_aligned_max_abs_diff': 8, 'pcm_lag_range': 0, 'pcm_onset_diff_abs': 0, 'pcm_energy_ratio_max_dev': 0.02,
          'pcm_frames_diff_abs': 0, 'pcm_peak_ratio_dev': 0.005, 'voice_count_mismatch': 0, 'voice_kind_mismatch': 0, 'voice_param_mismatch': 0,
          'voice_time_shift_max_samples': 0, 'rpc_send_differ': 0, 'rpc_reply_differ': 0, 'dma_differ': 0}
# a tick is the driver's own latency: a time shift of a whole tick is always allowed, as is a lag of a tick (the two clocks need not share a phase)
TICK_FLOORS = {'voice_time_shift_max_samples': TICK_SAMPLES, 'pcm_lag_range': TICK_SAMPLES, 'pcm_onset_diff_abs': TICK_SAMPLES}


def compute_tolerance(pairs, margin):
    worst = {}
    for da, db in pairs:
        m = metrics(compare_run(da, db))
        for k, v in m.items():
            worst[k] = max(worst.get(k, 0), v)
    tol = {}
    for k, v in worst.items():
        tol[k] = max(v * margin + FLOORS.get(k, 0), TICK_FLOORS.get(k, 0))
    return {'margin': margin, 'pairs': [list(p) for p in pairs], 'reference_worst': worst, 'tolerance': tol}


def check(rep, tol):
    m = metrics(rep)
    bad = {k: (v, tol['tolerance'][k]) for k, v in m.items() if k in tol['tolerance'] and v > tol['tolerance'][k]}
    return m, bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    e = sub.add_parser('events'); e.add_argument('a'); e.add_argument('b'); e.add_argument('--json')
    w = sub.add_parser('wav'); w.add_argument('a'); w.add_argument('b'); w.add_argument('--max-shift', type=int, default=TICK_SAMPLES); w.add_argument('--json')
    r = sub.add_parser('run'); r.add_argument('a'); r.add_argument('b'); r.add_argument('--json')
    t = sub.add_parser('tolerance'); t.add_argument('--out', required=True); t.add_argument('--pair', nargs=2, action='append', required=True, metavar=('A', 'B')); t.add_argument('--margin', type=float, default=1.25)
    c = sub.add_parser('check'); c.add_argument('a'); c.add_argument('b'); c.add_argument('--tolerance', required=True); c.add_argument('--json'); c.add_argument('--report-only', default='', help='comma list of metrics that are reported but do not fail the check')
    args = ap.parse_args()

    def emit(obj, path=None):
        text = json.dumps(obj, indent=2, sort_keys=True, default=lambda x: None if x != x else x)
        print(text)
        if path:
            with open(path, 'w') as f:
                f.write(text + '\n')

    if args.cmd == 'events':
        emit(compare_events(args.a, args.b), args.json)
    elif args.cmd == 'wav':
        emit(compare_pcm(args.a, args.b, args.max_shift), args.json)
    elif args.cmd == 'run':
        emit(compare_run(args.a, args.b), args.json)
    elif args.cmd == 'tolerance':
        tol = compute_tolerance([tuple(p) for p in args.pair], args.margin)
        with open(args.out, 'w') as f:
            json.dump(tol, f, indent=2, sort_keys=True)
            f.write('\n')
        print(json.dumps(tol, indent=2, sort_keys=True))
    elif args.cmd == 'check':
        with open(args.tolerance) as f:
            tol = json.load(f)
        rep = compare_run(args.a, args.b)
        m, bad = check(rep, tol)
        info = set(x for x in args.report_only.split(',') if x)
        if rep.get('remapped_payloads'):
            info.add('rpc_send_differ')   # the offline player rewrote bank pointers and handles in the payloads, so their hashes differ by construction
        informational = {k: bad.pop(k) for k in list(bad) if k in info}
        out = {'report_only': {k: {'value': v[0], 'limit': v[1]} for k, v in informational.items()}, 'metrics': m, 'tolerance': tol['tolerance'], 'outside': {k: {'value': v[0], 'limit': v[1]} for k, v in bad.items()}, 'ok': not bad}
        emit(out, args.json)
        sys.exit(0 if not bad else 1)


if __name__ == '__main__':
    main()
