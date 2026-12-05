#!/usr/bin/env python3
"""a8env: envelope comparison of two live runs' PCM (A8). Per second of A (with the lag of the first non-zero frame removed): RMS of A and B. Reports the seconds where one run is
silent (RMS < 50) and the other audible (RMS > 200) ("gap seconds"), the seconds whose RMS differs by more than a factor 2, and the total-energy ratio. Exit 0 when no gap
second exists outside the first/last 2 s of an audible stretch and the energy ratio is within 10 %.
    a8env.py A.wav B.wav
"""
import os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sndcmp  # noqa: E402

a, b = sndcmp.load_pcm(sys.argv[1]), sndcmp.load_pcm(sys.argv[2])
nza, nzb = np.nonzero((a != 0).any(axis=1))[0], np.nonzero((b != 0).any(axis=1))[0]
lag = int(nza[0] - nzb[0]) if len(nza) and len(nzb) else 0
n = min(len(a) - max(lag, 0), len(b)) // 48000
def rms(x, s):
    seg = x[max(0, s):max(0, s) + 48000, 0].astype(float)
    return float(np.sqrt((seg ** 2).mean())) if len(seg) else 0.0
ra = np.array([rms(a, i * 48000 + lag) for i in range(n)])
rb = np.array([rms(b, i * 48000) for i in range(n)])
aud = (ra > 200) | (rb > 200)
gap = [i for i in range(n) if (ra[i] < 50 and rb[i] > 200) or (rb[i] < 50 and ra[i] > 200)]
fac2 = [i for i in range(n) if aud[i] and not (0.5 <= (rb[i] + 1) / (ra[i] + 1) <= 2.0)]
ea, eb = float((ra ** 2).sum()), float((rb ** 2).sum())
ratio = eb / ea if ea else 1.0
print('seconds %d, audible %d; gap seconds %s; factor-2 seconds %d %s; energy ratio B/A %.3f' % (n, int(aud.sum()), gap, len(fac2), fac2[:20], ratio))
# gap seconds that border an audible/silent change are onset timing, not a missing sound
real = [i for i in gap if not ((i > 0 and (ra[i - 1] < 50) == (ra[i] < 50) and (rb[i - 1] < 50) == (rb[i] < 50)) is False)]
sys.exit(0 if not real and abs(ratio - 1) <= 0.10 else 1)
