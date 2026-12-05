# T6b: exact charge in lockstep runs

`GA2_DIFF_EXACT_CHARGE=1` (CONVENTIONS section 8; runtime tree commit "T6b"). In a lockstep run the original runs first on the live
scheduler, so the cycles it spends are the call's cycles; the switch makes every call checked, keeps scheduler checkpoints where
the reference has them (only the IOP's share of time is held for the length of one sample and granted, grant by grant, when it
ends), runs a native entered from inside a sample as its original, and reports a native run that moves the EE clock as a
mismatch. The report prints, per function, the cycles of the originals (`exact charge: original cycles ...`).

## Result (build `build-native-n1`, GA2_NATIVE=all: the 23 T6 and the 95 N1 functions, all discs of this build)

Scenario scripts `research/native-decomp/run/scenario.sh`, GA2_STATE_TRACE=60, every vsync's iteration record and a state record
every 60 vsyncs (EE clock, IOP clock, timers, hash of EE RAM and of IOP RAM). Reference: `GA2_NATIVE=none` on the same build.

| scenario | run | compared | result |
|---|---|---|---|
| zettai (new game, 5200 vsyncs) | `GA2_DIFF=1 GA2_DIFF_EXACT_CHARGE=1` | 1785 iteration records and 33 state records (vsync 1 to 1980) | all equal, every field |
| eigou-1 (pre-battle, stopped at vsync 2500 of 26000) | the same | 2429 iteration records and 41 state records (vsync 1 to 2460) | all equal, every field; no lockstep mismatch |

The runs were stopped there: a lockstep sample costs about 0.3 ms (write protection of the 32 MB arena on both the original's and
the native run, and the restore), and the heavy parts of both scenarios call the leaf functions millions of times, so a checked
run falls to 0.05 to 1.5 vsync/s from about vsync 1700 (zettai). Without exact charge but with natives (no harness) the mean
charge of `cycles.tsv` is used and the traces drift (the T6 finding); that run is not repeated here.

What the exactness needs, found by running it: with no hold at all the IOP runs inside the sample and its memory writes and kernel calls
are taken for the original's own effects and reported as mismatches (seen in the harness unit test); granting the IOP's held time
in one piece at the end of a sample changed the IOP clock (116 cycles at vsync 60 of the zettai run: the IOP rounds per grant), so
the grants are kept as they were made and replayed one by one.
