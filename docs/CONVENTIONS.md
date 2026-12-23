# Conventions

How a function of the game is written in this tree, added, and checked. The mechanism behind it (call-in thunks,
call-out stubs, the registry) is host code (`runtime/ga2_abi.h` in the runtime tree); this file is the contract for the
source here. Nothing in this repository holds game data, generated or recompiled code, or machine-specific paths.

## 1. Rules of translation

1. A native function is **observably equal** to its original: same return value, same writes to guest memory (outside
   the dead stack area below the entry sp), same calls with the same arguments in the same order, on every state the
   differential harness sees. Intentional differences are rows in `DIVERGENCES.md`.
2. Keep the original control flow and widths. `int32_t`, `uint32_t`, `float` and `gptr<T>` as the original has them;
   no `bool` or `size_t` in a structure or a signature. Constants verbatim (a magic number stays a number, with a
   comment when its meaning is known). Do not tidy, merge or reorder what the original does in a different order.
3. Nothing invented: no names, fields or types the evidence does not give. A field nobody has seen used is
   `unk_<offset>`. A name comes from a string in the program, an SDK binding, or an existing port hook table, and is
   cited in the comment.
4. `// UNVERIFIED:` marks a path no test has exercised (a branch the harness never saw taken).
5. Every function starts with the line `// orig <disc> 0x<addr>, <disc> 0x<addr>; cluster <n>` for every disc that
   has it (the generated header has the addresses as `kAddr_<Name>`).
6. Structures: the PS2 layout, `GA2_ASSERT_OFFSET` on every documented offset, `GA2_ASSERT_SIZE`.
   Guest pointers are `ga2::gptr<T>`. Structures are defined in `include/ga2/types/<Name>.h` in namespace
   `ga2::types`; a name that appears in a signature is forward-declared by the generated header.
7. Floats: the code is compiled with `-fno-strict-aliasing -fwrapv -ffp-contract=off -fno-fast-math -fsigned-char`
   (`cmake/attach.cmake`). Use the host helpers the reference uses for `SQRT.S`, `CVT.W.S`, division and VU0 macro
   instructions; do not call `std::sqrt` where the original used the hardware instruction unless the helper says so.
8. Memory: `p->field` reaches RAM only. An address that can be scratchpad (`0x70000000`) or a hardware register goes
   through `ga2::load<T>` / `ga2::store<T>`.
   On Linux the runtime maps the guest address space flat (N2, `runtime/ps2_arena.h`): `p->field` is one add for RAM in any
   view (cached, `0x20000000`, `0x30000000`, kseg0/1) and also reaches the scratchpad, but a scratchpad access through `p->`
   is not an effect the lockstep harness logs: keep `load`/`store` for scratchpad and hardware. Dereferencing a hardware
   address through `gptr` faults (hole in the mapping); on other hosts the same source runs with the old masked translation.

## 2. Names and files

- `db/names.tsv` has one row per function that is named, declared or implemented (columns in `tools/thunkgen.py`).
  `name` is `Class::method` or `function`; the C++ identifier is the name with `::` replaced by `_`
  (`CIdxRead::Find` is `CIdxRead_Find`; a destructor `A::~A` is `A_d_A`).
- `cluster` is the T1 cluster (`db/clusters.tsv`). The per-disc addresses are read from there; never copy them.
- `src` is the file under `src/` that defines the function. One file per function is best: the build decides whether a
  native function needs a call-out per file (see section 4), so a file that mentions a recompiled function makes every
  function in it subject to the fibers rule.
- Each source file includes `"ga2gen.h"` and puts its definitions between `GA2_BEGIN_DISC_NS` and `GA2_END_DISC_NS`.
  The file is compiled once per disc; per-disc differences are `#if GA2_DISC_IS(EIGOU_1)` blocks or
  `GA2_FAMILY_IS(B)` blocks inside it, never copies of the file.

## 3. Signatures

`ret(type name, ...)` with the types `i8 u8 i16 u16 i32 u32 i64 u64 f32 void gptr<T>` (`gptr<const char>`,
`gptr<void>`, `gptr<gptr<T>>`). There is no bool, f64, 128-bit type or structure by value: they have no verified
calling rule, and `thunkgen` rejects them. The rule it implements (measured on the recompiled program):

- integer and pointer arguments in a0-a3, t0-t3 in order; f32 arguments in f12-f19 in order; the two counters are
  independent; further arguments go to the callee's entry sp + 0, one 8-byte slot each, in order (a 32-bit value in
  the low four bytes); results in v0 (sign-extended) or f0.
- Not yet checked against the original: variadic functions, functions that take a 64-bit value in a stack slot after a
  float, and the 4-byte upper half of a stack slot (the callee never reads it in the functions surveyed).

## 4. Adding a function (one row, one file)

1. Find the cluster (`db/clusters.tsv`; `db/functions-<disc>.tsv` for the callers/callees) and the signature.
2. Add the row to `db/names.tsv` with `src` empty to declare it, or with `src` once the file exists.
3. Write `src/<path>.cpp` (section 1).
4. `python3 -I tools/thunkgen.py check` validates the database and lists the call-outs it found.
5. Build with the extra CMake file (below). With `GA2_NATIVE=none` (the default) nothing changes; with
   `GA2_NATIVE=Class::method` that function replaces the recompiled one on every disc that has it.
6. Record the cycles: run the reference once per disc with `GA2_CYCLE_PROFILE=<file>` and import it
   (`thunkgen.py import-cycles --disc <d> <file>`). Until then the function is charged a default.
   Also import the inclusive column (`thunkgen.py import-inclusive --disc <d> <file>`, db/cycles_inclusive.tsv): a native
   runs its native callees without dispatch, so its thunk must charge the original's cycles including its callees (N5).
7. Run the lockstep harness (section 7) on every disc that has the function; `tools/status.py` writes `docs/STATUS.md`.

### Calling other functions

- A named function that is still recompiled is called by writing its identifier: the generated header defines it as a
  call-out stub. A decompiled one is a direct C++ call. When a callee is decompiled later, nothing at the call site
  changes.
- A call through an address (vtable slot, stored function pointer) is `ga2::call<Sig>(address, args...)`: direct when
  the target is native, a call-out when it is not. The signature is the caller's claim.
- Passing the address of a local to recompiled code needs guest memory: `ga2::GuestFrame frame(size);`.
- A call-out stub is a boundary with a re-entry loop (fibers design 2.4, 8.3, decision D1): back-edge checkpoints in
  recompiled code stay an unwind, so when the callee comes back with `ctx->pc` not at the stub's return address the stub
  re-enters by pc through the function table (charging the dispatch cycles each turn, as the dispatcher's base loop does)
  until the return address is reached, and it catches `EeDispatcherTransfer` as a boundary (the handler only records).
  A due scheduler checkpoint (another thread or an event must run) is served through `ga2::abi::g_checkpointService`,
  which the EE fibers provide; without it the stub stops with a fatal message.
- Natives that reach recompiled code (a call-out, an indirect call, or a native that does) run their frame on an EE fiber
  (N7): the registry asks for fibers by itself when such a native is selected (`GA2_EE_FIBERS` unset; `=0` refuses the
  native, `=1` forces them for everything). A due scheduler checkpoint or a blocking call inside the callee parks the whole
  frame (the native's C++ stack included) and the thread's turn comes back to it. The native-call environment (`g_env`) is
  saved and restored with the fiber. A native loop that waits for a device or another thread calls `ga2::abi::spin()` once
  per turn (32 cycles and a checkpoint, the recompiled loop's back edge); it is how `_sceMpegWaitIpuIdle64` waits.
- Indirect calls need no registration and no signature database: `ga2::call<Sig>(address, args...)` is a direct C++ call to
  a native target and a call-out to a recompiled one. A callee that needs its own `gp` is called under
  `ga2::GpScope gp(value);`. The lockstep harness logs the indirect calls the original makes (target, a0-a3/t0-t3, f12-f19
  and stack slots as the callee sees them, the memory it wrote, its result) and serves the native's replay from that log:
  same target, same claimed arguments, same order among the other effects; the callee runs once. A native target that is
  called directly (an installed native with a function pointer) is part of both runs and is not logged.
- Cycles: a native's thunk charges the original's inclusive mean minus the cycles its recompiled callees charged live
  (never below 0), so a call-out is not charged twice; natives called directly charge nothing of their own.
- A direct native-to-native call charges no cycles; the call-in thunk charges the recorded mean for its own function.

### Fast-path natives (N6)

A native may hand a call back to its recompiled original with `ga2::decline("<reason>")` (flag `fastpath` in
names.tsv; thunk `abi::callinFast`). Before it declines it must have changed nothing (no guest write, register,
COP0/VU0 change or charge); device registers it needs for the decision are read with `ga2::peek<T>`, and the original is
handed those values instead of reading the device again. Every function in a file that calls `ga2::decline` is
`fastpath`; no other file may name a fast-path native (callers use side-effect-free predicates and non-declining bodies,
see `include/ga2/axl_packet.h`). Every decline has a reason string: declines are counted per function and reason and
summarised at exit (`GA2_FALLBACK_LOG=1|<file>` logs each one), the lockstep harness checks sampled declines are clean,
and `GA2_NATIVE_FORCE_DECLINE=<name>:<n>[:peek]` forces them as a control. Declines are debt: docs/N6.md lists the
sites, db/declines.tsv the measured counts, STATUS.md the totals.

## 5. Selecting what runs

`GA2_NATIVE` (read when the program loads):

| value | meaning |
|---|---|
| unset, empty, `none` | no native function (the reference) |
| `all` | every native function in the build |
| `+Name,-Name` | add / remove by name; a trailing `*` matches a prefix (`CIdxRead::*`); a first `-Name` means "all except" |
| `@file` | the same tokens from a file, comma or line separated, `#` comments |

An unknown name, a name that has no function on the disc, or a refused native is an error and the program does not
start. `GA2_CYCLE_PROFILE=<file>` (reference builds): the mean cycles each guest function is charged per entry,
callees excluded, written at exit.

## 6. Building

```
GA2_RUNTIME_TREE=<runtime worktree> GA2_RUNTIME_BUILD=<build dir> \
    <port>/tools/configure_runtime.sh -DGA2_EXTRA_CMAKE=<this tree>/cmake/attach.cmake
```

`ps2x_tests` (with `GA2_GS=cpu`) holds the art-free ABI tests; `tools/tests/test_thunkgen.py` the generator's.

## 7. Checking a native function (L1 lockstep, L4 fixtures)

`GA2_DIFF=1` (with `GA2_NATIVE` selecting what to check; reference runs leave both unset): the call-in thunk of a selected
function runs the **recompiled original** on the live state with the guest arena write-tracked (mprotect and a SIGSEGV
handler, installed only in this mode), logs what the original did besides writing RAM (kernel calls, special-address
loads and stores, calls to `opaque` functions), puts the pre-state back, runs the **native** function with that log in
replay-and-compare mode, compares, and leaves the original's result in place. Compared: v0 (32 bit, or 64 bit for an
`i64`/`u64` result) or f0 by the signature (nothing for `void`; v1 is recorded in fixtures, not compared), the callee-saved
registers, every byte written by either run outside the dead stack (`GA2_DIFF_STACK` bytes below the entry sp), and the
effect sequence. A mismatch prints the first difference (function, disc, call count, address with both values, or the
effect that differs), writes a fixture and counts as a failure; the process then ends with status 3 (at exit, or at once
with `GA2_DIFF_FATAL=1`).

| variable | meaning |
|---|---|
| `GA2_DIFF=1` | the harness (off when unset or `0`) |
| `GA2_DIFF_SAMPLE=n` | check every n-th call of each function (default 1: every call) |
| `GA2_DIFF_CORRUPT=<name>` | control: flip one bit of that function's native result (void: of the first byte it wrote) before the compare; the run must fail |
| `GA2_DIFF_DIR=<dir>` | where fixtures go (default `./ga2-diff`; they hold game memory: keep them under the private root) |
| `GA2_DIFF_RECORD=n` | also write fixtures for the first n passing calls of each function |
| `GA2_DIFF_VERIFIED=<file>` | at exit append rows `Cnnnnn disc L1 pass|fail note` (the format of `db/verified.tsv`) |
| `GA2_DIFF_HOLD=0` | do not defer scheduler checkpoints during a sample (see below) |
| `GA2_DIFF_EXACT_CHARGE=1` | exact charge (T6b): every call is checked (`GA2_DIFF_SAMPLE` is forced to 1), the hold is off unless `GA2_DIFF_HOLD=1`, a native function entered from inside a sample runs as its original, and a native run that moves the EE clock is a mismatch (category `cycles`). The guest's time is then the reference's, so a trace with `GA2_NATIVE=all` can be compared with a `none` trace (see section 8) |
| `GA2_DIFF_FATAL=1` | end the process at the first mismatch |

- Mark in `names.tsv` (column `flags`, value `opaque`) every recompiled or host function with an effect outside guest
  memory that the original and the native function both call: kernel and SDK calls, file and sound services. The harness
  does not re-execute it for the native run: it answers from the log (arguments compared, results and guest-memory writes
  replayed). Unmarked recompiled callees are simply executed again by the native run, so they must be repeatable.
  A native function that calls an unmarked function cannot be replayed from a fixture without the game.
- Mark with `replaced` a native that the port replaces at run time with host code (the SIF RPC calls, `sceCdInit`,
  `LoadExecPS2`). A checked call logs the replacement once, as for `opaque`. The native itself starts with
  `if (::ga2::native::replaced(kAddr_X)) return callout(...)`, because a direct C++ call goes around the program table.
- Fibers are off, so while a sample runs the scheduler defers its checkpoints and the IOP's cycle grants (the **checkpoint
  hold**); both fire at the first safe point after it. A diff run is therefore not a timing reference. An original that
  still comes back with `pc` not at its return address (a blocking kernel call, a tail jump) is dropped without restoring
  anything and the function is reported `not-lockstep`; it stays checkable only once EE fibers exist.
- A sample is discarded when the scheduler's context epoch moved (thread switch, interrupt) or another host thread wrote
  to a page the sample had not yet written. (A foreign write to a page the sample already wrote is not noticed.)
- `ga2_fixture_check <fixture>...` (a target of the runtime tree; this tree's per-disc objects are attached to it) runs
  the native function against a fixture without the game and compares with the original's recorded state.

## 8. Exact charge (T6b): timing in a checked run

A native function that is not checked is charged the mean cycles of `db/cycles.tsv` by its call-in thunk: the guest's clock then
runs a little differently from the reference's and a whole-run trace drifts (T6 finding). With `GA2_DIFF=1` the original runs first,
live, on the scheduler, so its cycles are the call's cycles; the native run is replayed on the restored state and must not touch
the clock. `GA2_DIFF_EXACT_CHARGE=1` makes that a guarantee instead of a side effect of the default settings:

- every call is checked (sampling would leave unchecked calls on the mean);
- the checkpoint hold is off but the IOP's share of time is still held for the length of a sample and granted when it ends (the IOP's DMA into EE RAM and its effects must not fall inside a compared window; this is the one remaining timing difference to `none`); a due checkpoint inside the original drops the sample (it is reported `dropped(incomplete)`, the
  original continues exactly as it would without the harness), so interrupts and thread switches happen where the reference
  has them;
- a native function the original's call chain enters (a selected native called by another function's original) runs as its
  original, because the thunk's mean charge would otherwise be added inside the reference run;
- the native run's cycles are measured: a native function that charges (a call-out that was executed again) is a mismatch.

The run is then comparable with a `GA2_NATIVE=none` run of the same build and input: `none` and `all` traces with the same
`GA2_STATE_TRACE_*` settings must be equal (records `I` and `V`; `compare_prefix.py`, `compare_iter.py`). The report prints the
original's mean cycles per function (`exact charge: original cycles ...`), which is also the input `import-cycles` would give.

## 9. L0: isolated replay of snapshots (reach beyond the scenarios)

L1 checks a native function only where a scenario calls it. L0 records the call states during any L1 run and replays them
later, with no scenario, against the recompiled original and the native function. A snapshot is a fixture file (format 3,
section 7) with the pages that the original **and** the native function read or wrote, so one snapshot serves both
runs.

**Capture** (any `GA2_DIFF=1` run; the call must be a checked, completed sample):

| variable | meaning |
|---|---|
| `GA2_DIFF_L0=<dir>` | write snapshots under `<dir>/<disc>/visible\|heldout/<name>_<id>.ga2fx` (game memory: keep it under the private root, never in a worktree) |
| `GA2_DIFF_L0_CAP=n` | snapshots per function and run (default 16); the first n/2 candidates are taken in order |
| `GA2_DIFF_L0_EVERY=k` | after that, every k-th candidate (candidates are the sampled calls, so `GA2_DIFF_SAMPLE` spaces them too) |
| `GA2_DIFF_L0_INDEX=<file>` | at exit append one line per function offered: cluster, disc, name, candidates, new snapshots, duplicates (coverage per run) |

A native function that other natives call is entered through its thunk only from recompiled code, so
`GA2_NATIVE=all` never samples (never captures) it: capture such functions in a run that selects only them
(`GA2_NATIVE=@file`, N6's 19 are in `run/i1/never19.txt`).

The id is a 64-bit hash of the argument registers, the effect log and the pages read outside the stack, so identical inputs
are written once (also across runs: an existing file is a duplicate). **Held-out split:** a snapshot is held out when
`id % 4 == 0` (about a quarter), which is a pure function of its inputs: it does not move when snapshots are added. Held-out
files go into `heldout/`, the rest into `visible/`; `run/i1/l0rebalance.py <root>` afterwards moves the held-out snapshot
with the smallest id of a function that has none visible (a translator must see at least one case). Translators replay `GA2_L0_SET=visible` only; the gate replays `all`.
Capturing re-runs the original and the native function twice with every page inaccessible (to learn what they read), so
it costs time only for the few calls it keeps.
A function whose pages exceed 6 MB is not captured (counted as `too large`).

**Replay** is a mode of the game's own executable (it holds the recompiled originals); the game does not run:
`GA2_L0_REPLAY=<dir> GA2_NATIVE=<what to replay>` and the usual headless run chain (`run/i1/l0replay.sh <tag> <scenario>`
picks the executable of a disc). For each snapshot of an installed native function, in a forked child with a timeout:
the arena is zeroed and the snapshot's pages are loaded; the **original** runs from them against the recorded effect log
(syscalls and `opaque` functions answered from the log; every native it calls runs as its original) and must reproduce the
recorded result and memory, else the snapshot is `INVALID` (counted, never a pass; the recorded post-state was made with
the natives that the call chain entered running live, the replayed original runs them as originals, so an INVALID can be a
difference between a nested native and its original: mugen-2 `Game_BuildRingVertices_f150343ef26ebdcc` leaves vf6.z = 0xbecfad81
(the upper half of t0 at entry) with its natives and 0 with the originals of `Axl_Cos`/`Axl_Sin`: the trig natives did not leave
t0 = vf4 as the original's last `qmfc2` does, so the next trig call folded a stale t0 into vf6 (fixed 9312a29; the snapshot above was
recorded with the old natives and stays INVALID). Recaptured on the fixed build (2026-12-05, mugen-2): `Game_BuildRingVertices` 1
held-out snapshot valid and passing, 3 seed-7 mutants passing, `Axl_Cos`/`Axl_Sin` 16 + 16 snapshots and 32 mutants passing; thin
evidence for the ring function, which the L1 gates also sample); the state is put back and the
**native** function runs against the same log; both are compared by the L1 rules (section 7). The first divergence is
printed with the snapshot id:
`[l0] FAIL zettai Axl_Foo 0123456789abcdef visible: memory at 0x00f1c4d0: original 00, native 01 (before the call 00)`.

| variable | meaning |
|---|---|
| `GA2_L0_SET=visible\|heldout\|all` | which half (default all) |
| `GA2_L0_FUNCS=Name,Cnnnnn,...` | only these functions or clusters |
| `GA2_L0_MAXPER=n` | at most n snapshots per function (smallest ids first) |
| `GA2_L0_MUTATE=n`, `GA2_L0_SEED=s` | n mutated cases per snapshot (below) |
| `GA2_L0_TIMEOUT=s` | per case (default 30) |
| `GA2_L0_VERIFIED=<file>` | append rows `Cnnnnn disc L0 pass\|fail note` (never written to `db/verified.tsv` by the tool) |
| `GA2_DIFF_CORRUPT=<name>` | the control: a bit of that native's result is flipped; the replay must fail |

**Mutation.** A mutant starts from a seeded perturbation of one or two inputs: a scalar argument register (a0-a3 that does
not look like a pointer), a float argument (f12-f15), or a word within 96 bytes after a pointer argument (only inside
pages the snapshot has). The original runs first; if it faults, loops (timeout), calls something the log does not have
or leaves the log unfinished, the mutant is **discarded** and not counted. A value that was inside RAM stays below 32 MB
(the original reaches a pointer such as 0x80000000 or twice a pointer only by masking its address; the natives use a flat
arena and are not required to follow it: the first mutation run found `CIdxRead::GetStrPtrFromKey` segfaulting after `self->section` (the word at self + 8, an unsigned
32-bit index) was set from 0 to 0x80000000: `sections[self->section]` through `gptr[]` is 64-bit host arithmetic, the original wraps
modulo 2^32. A valid reader never has such a section; whether natives must follow the wrap is the coordinator's decision.
Repro on runtime commit c917b0a, before the clamp: seed 7, MAXPER 6, mutant 1 of snapshot `4ba312111bbd71d9`). Otherwise native and original are compared
as above (the effect log must match, so mutants mostly exercise effect-free paths).
