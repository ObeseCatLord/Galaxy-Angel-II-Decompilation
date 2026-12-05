# sndcmp: comparing runs of the sound system (task A7b)

`tools/snd/sndcmp.py` (numpy; `python3 -I`). A run is a directory with `events.log` (EVENTLOG.md section 3: written by `ga2_snd_harness` or by the host sound system,
`GA2_SND_LOG` / `ga2d_snd_play --log`, with the same writer) and `pcm.wav` or `pcm.s16le`.

    sndcmp.py events A.log B.log        L2: RPC calls (sid, fno, reply), libsd calls, sound-RAM DMA, register writes, voice events
    sndcmp.py wav    A B                L3: PCM
    sndcmp.py run    A_DIR B_DIR        both
    sndcmp.py tolerance --out T.json --pair A B [--pair ...] [--margin 1.25]
    sndcmp.py check  A_DIR B_DIR --tolerance T.json [--report-only m1,m2]     exit 0 inside, 1 outside

- L2. RPC: the sequence of (sid, fno, reply hash) (a loader reply is a bank pointer: zero / non-zero only); payload hashes are compared separately (they differ by
  construction when the offline player rewrote bank pointers and handles). Voice events (key-on / key-off with pitch, volumes, envelope, start and loop address) are matched
  per voice in order: kind and parameters must be equal, the time difference is reported in samples (a tick is 200 samples). DMA: contiguous or padding-overlapping
  writes are merged (the host loads a bank in one transfer, the reference in pieces: DV-102) and compared as (core, direction, start, length to within 64 bytes).
  A category one log does not have (the A3a/A4 replay tool's logs have R and L lines only) is skipped and said so.
- L3. The harness's Device exists before its first call (its `summary.txt` gives `pcm_frames` and `replay_cycles`; the difference, 977 frames in all recorded runs, is trimmed);
  the host's PCM starts at its first call. The streams are then compared in windows of 0.5 s, each aligned at its own lag (searched +-200 frames around the previous window's): the
  reference's timer is not an exact 240 Hz (DV-111), so the offset of a sound grows with time, and each sound starts at its own offset. Reported: relative RMS error, SNR, peak difference,
  the lags used (their range is the drift), the onset difference, and the worst per-second energy ratio of the audible seconds.

## Tolerances (computed from reference pairs)
The reference pairs are the real SCREAM.IRX against itself with its timing legitimately changed: each recorded stream (zettai title, 9,058 calls; eigou-1 battle, 71,425 calls) replayed
in the harness as recorded and with every call delayed by a deterministic jitter (A: 0-12,000 cycles = 0-15 samples; B: 0-150,000 cycles = under one tick). Two runs of the same
stream are byte-identical, so a tolerance computed from those would be zero; the jitter is what gives the reference a spread. Each tolerance = worst reference value x 1.25 + a floor
(and never below one tick for time quantities). File: `research/native-decomp/snd/runs/tolerance-a6.json` (private root).

| metric | worst of the 4 reference pairs | tolerance |
|---|---|---|
| voice events: count / kind / parameter mismatches | 0 / 0 / 0 | 0 / 0 / 0 |
| voice event time shift, max | 539 samples | 674 samples (3.4 ticks) |
| RPC reply differences (calls) | 54 | 68 |
| DMA differences (merged transfers) | 0 | 0 |
| PCM aligned relative RMS error | 0.288 | 0.362 |
| PCM aligned max abs difference | 39,010 | 48,770 |
| PCM lag range over the run (drift) | 687 frames | 859 frames |
| PCM onset difference | 208 frames | 260 frames |
| PCM frame count difference | 164 | 205 |
| PCM peak ratio deviation | 0.022 | 0.032 |
| worst per-second energy ratio (log2) | 1.90 | 2.40 |

Negative control (`zt2-negctl-a6`): the host's zettai run with one voice key-on removed from the log and one second of the sound halved plus a click in the PCM: `check` fails
(voice count 1, voice kind 13, energy ratio 8.2, peak ratio 0.69 outside); the unperturbed run against itself passes. (The aligned RMS limit of 0.36 is wide because the eigou-1 battle
mixes dozens of overlapping sounds, each at its own offset; it does not catch a halved second of a quiet title scene: the voice and energy metrics do.)

## Results against the reference (host driver, offline player, same recorded streams)
| | zettai title (9,058 calls) | eigou-1 battle (71,425 calls) |
|---|---|---|
| voice events matched / mismatched | 158 / 0 (parameters all equal) | 648 / 0 |
| voice event time shift max | 172 samples | 364 samples |
| RPC reply differences | 0 | 43 (41 SOUNDISSTILLPLAYING, 2 GETVOICEALLOC: tick phase) |
| DMA | equal | equal |
| PCM aligned rel. RMS / SNR | 0.045 / 27 dB | 0.278 / 11 dB |
| lag range | 139 frames | 582 frames |
| `check` | inside | inside |
