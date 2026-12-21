# Agents working on this decompilation

Re-read this file before each function. The full rules are `docs/CONVENTIONS.md`; this is the short form.
A session that coordinates the work (claims, gates, merges) starts from `HANDOFF.md` instead and rewrites it before it
stops; `docs/WAVES.md` logs every merged wave.

Use the user's Git identity for commits. Omit AI author and co-author credit from commit metadata and messages.

## What you are doing
Replacing one function of the Galaxy Angel II PS2 programs (a cluster `Cnnnnn`, shared by up to five discs) with
hand-written C++ that is **observably equal** to the recompiled original: same return value, same guest-memory
writes, same calls with the same arguments in the same order, same caller-visible registers. For implementation merges follow `docs/MILESTONES.md`. Build, unit-test and replay available
snapshots offline. Only the coordinator runs gameplay lockstep and corrupt controls at 50%, 75% and 100%
of merged functions. Verification remains a separate measurement on every applicable disc.

## Per function
1. Read its dossier (`<dossier dir>/<cluster>.md`): callees and their signatures, callers, similar finished natives
   to copy the style of, the instruction listing (**the truth**) and Ghidra's output (a guide only - often wrong
   about types, signedness, void vs value returns, argument counts, 32 vs 64 bit).
2. Write it in one file per related group under `src/<area>/`, with the `// orig <disc> 0x<addr>, ...; cluster <n>`
   header and a one-line description. Append its row to `db/names.tsv` in your own branch (append only: never edit,
   remove or reorder existing rows; the coordinator merges).
3. Write unit tests (art-free, synthetic guest memory, independent expected values) for every branch you can reach.
4. Build and run the unit tests with the build script you were given. Fix, retry. **At most 5 attempts per
   function**: then stop, add it to your slice's `difficult.tsv` (cluster, reason) and move on.
5. Tag the row's notes `literal` (follows the listing closely) or `cleaned` (restructured for readability, same
   behaviour).

## Never
- Call the recompiled original from a native, add a fallback/decline path, special-case test inputs, or copy
  constants from test snapshots. A native that cannot be written without one of these is reported, not written.
- Translate a function with COP0, a memory/hardware spin loop, or a callee that is not native yet - report it (the claim
  tool should not have given it to you). Two exceptions since 2026-12-21: functions that call each other are translated
  together as one group, and the libkernel leaves (a `syscall` of their own) are translated in slices assigned as
  "kernel leaves", entering the kernel exactly as the original does. An indirect call (`jalr`) is allowed since
  2026-12-18: write it as `ga2::call<Sig>(address, args...)` and test it with a stub in the test function table.
- Invent names, fields or semantics. Unknown fields are `unk_<offset>`; names come from program strings, SDK symbol
  matches, RTTI or the port's hook tables, cited in a comment.
- Edit shared files (other than appending your `db/names.tsv` rows): `db/verified.tsv`, `db/cycles*.tsv`, `docs/STATUS.md`, `cmake/`, `tools/`,
  shared struct headers, test `main.cpp`, gate scripts, fixtures or snapshots. Ask the coordinator.
- Use `bool`/`size_t`/`double` in signatures or structs; tidy, merge or reorder what the original does; use
  `std::sqrt` etc. where the original uses a hardware instruction (use the `ga2::` helpers).
- Run the game, kill processes you did not start, or touch anything outside your worktree and the dossier dir.

## R5900 reminders
- Branch delay slots execute before the branch takes effect (and `beql`-style "likely" branches skip the slot when
  not taken).
- Results in `v0` are 64-bit registers: a 32-bit result is sign-extended (`lw`, `addu`, `sll` sign-extend; `lwu`
  does not). Check `lw`/`lwu`, `lb`/`lbu`, `slt`/`sltu`, `sra`/`srl`, `dsra32`, `movn`/`movz`.
- `mult rd, rs, rt` (3 operands) writes `rd = LO` = low 32 bits of the product, sign-extended.
- `lq`/`sq` ignore the low 4 address bits (16-byte aligned copy).
- FPU: single precision only, no denormals/NaN/inf in the hardware rules - use the `ga2::` float helpers
  (`ga2::cvtWS`, the VU0 macro helpers in `include/ga2/vu0.h`); doubles are soft-float and travel as `u64`.
- Scratchpad (`0x70000000`) and hardware registers only through `ga2::load<T>` / `ga2::store<T>`.
