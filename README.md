# Galaxy Angel II decompilation

A function-by-function decompilation of the three Galaxy Angel II PlayStation 2 games (*Zettai Ryouiki no Tobira*,
*Mugen Kairou no Kagi* and *Eigou Kaiki no Toki*, five discs in all) into native C++, for the
[Galaxy Angel II PC port](https://github.com/ObeseCatLord/Galaxy-Angel-II-PC).

## Progress

<!-- BEGIN GENERATED PROGRESS -->

**37.25% decompiled** (2,749 of 7,380 functions merged) · 13.86% of code bytes

Gameplay batch scheduled at 50% (3,690 functions, 941 remaining).

**12.91% gameplay verified** (953 functions on every applicable disc) · 5.69% of code bytes verified

**62,966 directed proof checks** across 164 batches

Latest proof batch · Graphics, array and SDK callers under two dispatch schedules (+2,112 checks)

<p align="center"><a href="progress/progress-2233f2160dd22005.svg"><img src="progress/progress-2233f2160dd22005.svg" alt="Decompilation progress" width="600"></a></p>

<!-- END GENERATED PROGRESS -->

Counted over the 7,380 functions of the five discs' game programs (the EE side). Code the discs share counts once:
the three games are built on the same engine, so one native function usually replaces the same code on every disc
it appears on. "Verified" means the function's lockstep check (below) passed on every disc that has it. The meter
and `progress/report.json` are written by `tools/progress.py`.

Directed proof checks track progress between merges. The count covers individual stock comparisons in the
published ledger, including cross-disc cases for the same function. The main bar advances when tested native implementations merge.
Gameplay verification runs in batches at 50%, 75% and 100% implementation coverage.
[Milestone workflow](docs/MILESTONES.md)
[Proof ledger](db/proof_batches.tsv) · [Handoff log](HANDOFF.md)

The sound system (the IOP side) is tracked separately: SCREAM and MultiStream run as host code and are the default
sound path; see `docs/snd/`.

## How it works

The port runs the games through a static recompilation of the original MIPS programs. This project replaces that
recompiled code one function at a time with hand-written C++ (a "strangler" decompilation), so the game stays
playable and testable at every step:

- **Database** (`db/`): every function of the five programs, matched across discs into clusters (`clusters.tsv`),
  with names, signatures and source files (`names.tsv`).
- **Natives** (`src/`, `include/`): the decompiled functions. A generated thunk swaps each one in for the recompiled
  function on every disc it exists on, and can be switched off per function (`GA2_NATIVE`).
- **Lockstep checking** (L1): a run executes each sampled call both ways from the same state and compares every
  register, the memory written and the result. Each batch also runs corrupt controls (a deliberately broken
  native must be caught at once) and an exact-timing trace. Results are recorded in `db/verified.tsv`.
- **Fallbacks**: a native may hand a rare case back to the recompiled original. Every fallback has a reason code,
  can be logged at run time, and is counted in `docs/STATUS.md`. The goal is zero.

`docs/STATUS.md` lists every native function per source file and per disc. The batch write-ups (`docs/N1.md`,
`docs/N4.md`, `docs/N5.md`, ...) describe what each batch covered, how it was verified and what was left out.
`docs/DIVERGENCES.md` lists every place a native knowingly behaves differently from the original, and why.

## Building

This repository holds the decompiled code, the database and the tools. It is built into the PC port's runtime and
checked against the recompiled game, which you generate from your own discs with the port's tools. No game code
or data is included here.

The runtime side this attaches to (the native-function registry, the lockstep harness, the fast-path/decline
support) is on the port's development branch and is not in a public release of the
[Galaxy Angel II PC port](https://github.com/ObeseCatLord/Galaxy-Angel-II-PC) yet, so building this repository is
currently only possible in that development setup. Once it is public:

1. Set up the port and generate the game programs from your discs.
2. Configure the runtime with `-DGA2_EXTRA_CMAKE=<this repo>/cmake/attach.cmake` (clang is recommended).
3. Build. Unit tests: `ga2d_tests` and the `ga2d_snd_*_tests`.

`tools/status.py` and `tools/progress.py` run on their own (Python 3, standard library only).

Analysis tools that read the original programs take the location of your extracted files from `GA2_PRIVATE`.

## Layout

| Path | Contents |
|---|---|
| `src/`, `include/` | decompiled functions, by library (`axl/`, `common/`, `game/`, `libc/`, `sce/`, `snd/`, ...) |
| `db/` | function database, names, cycle counts, verification results |
| `tests/` | unit tests for the natives |
| `tools/` | thunk generator, matcher, status and progress reports, analysis scripts |
| `docs/` | conventions, batch write-ups, divergences, status, sound system design |
| `cmake/` | the hook that attaches the decompilation to the runtime build |

## Contributing

Pick a function from `db/clusters.tsv` that is still recompiled, follow `docs/CONVENTIONS.md`, and include unit
tests plus a lockstep result. Never commit game data, extracted files, disassembly listings of whole programs or
memory dumps.

## Legal

This project contains no game code, data or assets. You need your own copies of the games. Galaxy Angel is a
trademark of its respective owners; this project is not affiliated with them. Licensed under the GNU GPL v3
(`LICENSE`).
