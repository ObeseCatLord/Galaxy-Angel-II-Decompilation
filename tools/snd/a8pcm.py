#!/usr/bin/env python3
"""a8pcm: PCM comparison of two live runs (A8). Per 1 s window of B, the best-matching lag in A (FFT cross-correlation, +-6000 frames around a coarse global lag),
the normalised correlation at that lag and the RMS ratio. Sounds start at their own offset in each run (ticks, passes, vsync phase), so the waveform is compared
window by window; a window is "audible" when either side has RMS > 50.

    a8pcm.py A.wav B.wav [--json out]      prints the summary; exit 0 when every audible window has corr >= 0.95 and an RMS ratio within 25 %
"""
import json
import sys
import os

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sndcmp  # noqa: E402

WIN = 48000
SEARCH = 6000


def window_match(a, b, start, lag0):
    y = b[start:start + WIN, 0].astype(np.float64)
    lo = max(0, start + lag0 - SEARCH)
    hi = min(len(a), start + lag0 + WIN + SEARCH)
    x = a[lo:hi, 0].astype(np.float64)
    if len(x) < WIN or not y.any():
        return None
    n = 1
    while n < len(x) + len(y):
        n *= 2
    c = np.fft.irfft(np.fft.rfft(x, n) * np.conj(np.fft.rfft(y, n)), n)[:len(x) - WIN + 1]
    # normalise by the energy of x under each lag
    cs = np.concatenate(([0.0], np.cumsum(x * x)))
    ex = cs[WIN:WIN + len(c)] - cs[:len(c)]
    ey = float((y * y).sum())
    corr = c / np.sqrt(np.maximum(ex * ey, 1e-9))
    k = int(np.argmax(corr))
    lag = lo + k - start
    xs = a[lo + k:lo + k + WIN, 0].astype(np.float64)
    return lag, float(corr[k]), float(np.sqrt((xs * xs).mean())), float(np.sqrt((y * y).mean()))


def main():
    pa, pb = sys.argv[1], sys.argv[2]
    a, b = sndcmp.load_pcm(pa), sndcmp.load_pcm(pb)
    nza, nzb = np.nonzero((a != 0).any(axis=1))[0], np.nonzero((b != 0).any(axis=1))[0]
    lag = int(nza[0] - nzb[0]) if len(nza) and len(nzb) else 0
    rows, bad = [], 0
    for s in range(0, len(b) - WIN + 1, WIN):
        ea = float(np.sqrt((a[max(0, s + lag):max(0, s + lag) + WIN, 0].astype(float) ** 2).mean())) if s + lag < len(a) else 0.0
        eb = float(np.sqrt((b[s:s + WIN, 0].astype(float) ** 2).mean()))
        if ea < 50 and eb < 50:
            continue
        m = window_match(a, b, s, lag)
        if m is None:
            rows.append((s // WIN, None, 0.0, ea, eb)); bad += 1; continue
        l, c, ra, rb = m
        lag = l
        ratio = rb / max(ra, 1e-9)
        ok = c >= 0.95 and abs(ratio - 1) <= 0.25
        bad += not ok
        rows.append((s // WIN, l, c, ra, rb))
    corr = [r[2] for r in rows]
    print('windows audible %d, failing %d; corr min %.4f median %.4f; lag range %s' % (len(rows), bad, min(corr) if corr else 0, float(np.median(corr)) if corr else 0,
          (min(r[1] for r in rows if r[1] is not None), max(r[1] for r in rows if r[1] is not None)) if rows else None))
    for r in rows:
        if r[1] is None or r[2] < 0.95:
            print('  second %d: lag %s corr %.3f rms A %.0f B %.0f' % (r[0], r[1], r[2], r[3], r[4]))
    if len(sys.argv) > 4 and sys.argv[3] == '--json':
        json.dump(rows, open(sys.argv[4], 'w'))
    return 0 if bad == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
