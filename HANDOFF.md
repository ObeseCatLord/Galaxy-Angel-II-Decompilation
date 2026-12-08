# Session handoff

Start here, then `AGENTS.md` (translator rules) and `docs/CONVENTIONS.md` (the full rules and the gate). Rewrite this
file at the end of every session and after every merged wave: state, not history. The progress block below and the
wave log (`docs/WAVES.md`) are refreshed by the merge script on every merge; the rest is written by the coordinator.

## Standing instructions (keep this section when rewriting the file)
- **Decomp first (user, 2026-12-04):** finish the decompilation; the PC port will be rewritten from it, so port-side
  features wait.
- **Roles:** one coordinator session (Opus) plans waves, claims slices, audits, gates, merges and makes small reported
  fixes itself. Translators are Sonnet subagents, one slice each. No Astra or other ocx-routed agents.
- **Correctness is decided by the gate, not by review:** five-disc lockstep (L1), isolated replay (L0), corrupt
  controls. No fallbacks, declines or calls back into recompiled code in a native; every decline that exists is
  logged with a reason and counted as debt in `docs/STATUS.md`.
- **No performance work in decomp batches;** game-run time goes to verification.
- **Machine limits:** builds only through `build.sh` (clang + ccache + mold, systemd scope MemoryMax=16G, -j 2..6, one
  build at a time via the build lock); game runs only through `gamerun.sh` (game lock, 6 GB scope), silent and private
  (hidden display, null-sink audio, WAYLAND_DISPLAY unset, scratch memory cards). Never GCC, never an uncapped build,
  never the user's own settings or saves.
- **Build cleanup:** the user timer `ga2-decomp-build-cleanup.timer` runs
  `python3 -I run/coord/prune-build-objects.py --apply` every four hours. It takes the build lock
  without waiting and prunes compiler objects from idle CMake/Ninja trees after 24 hours.
  Run the same helper with `--apply --all-idle` at a pause after stopping the build and gameplay
  jobs. Keep linked binaries for receipt hash checks and replay, and retain source, capture
  manifests, logs and test evidence.
- **Processes:** kill exact PIDs only (no `pkill -f`); no `bash -c` with spliced variables; no sleep loops (wait on a
  PID or a background-task notification).
- **Pipeline scripts** (`gate.sh`, `mkwork.sh`, `build.sh`, `gamerun.sh`, `n5t6run.sh`, ...) are never edited while a
  gate or translator job runs; edits are atomic (temp file + rename) and are followed by `gate.sh seal`.
- **Public repo** (Galaxy-Angel-II-Decompilation): synced by `public/export.sh --push` after each merged wave; it may
  say plainly that the reference is recompiled code; it never names or links private repositories or local paths.
  Commits use the noreply address and end with the Co-Authored-By line of the model that wrote them.

## Progress
<!-- progress:begin -->
| Measure | Value |
|---|---|
| Native functions | 1182 of 7380 (16.02%) |
| Native code bytes | 8.23% |
| Verified on all five discs (L1) | 663 functions, 4.10% of bytes |
| Last merged wave | w6 (t25 and t26 (game handlers)), 2026-12-08 |
<!-- progress:end -->

## State (2026-12-08)
- The decomp goal resumed on December 8. Wave 6 is the latest accepted
  wave at source merge `963164f` and receipt commit `2a0be75`. All five
  endpoints and binary hashes passed. The 50 handlers have 250 L1 rows
  with zero mismatches. Eigou 1 reached 26,000 vsyncs and checked 968
  clusters, including all 50 of the new handlers. Independent Wave 6
  L0 and the remaining Wave 5 L0 replays are running. Wave 7–9
  supervisors continue in dependency order.
  The C05822 proof at `b7ae465` reached setup on all five discs. Its
  synthetic halt address lay outside the generated dense table. The
  fixture and the C05822 CreateSema delay slot are being corrected.
- Wave 5 at `849502b` adds 50 game handlers from t23 and
  t24. All five binary hashes and scenario endpoints passed. Each disc
  covered all 50 handlers, for 250 L1 passing rows with zero mismatches.
  Eigou 1 reached 26,000 vsyncs and checked 918 clusters, including all of
  Wave 5. The merge is `4fda214` and the receipt update is `c6c90be`.
  The independent L0 replay has passed all 50 candidate functions on
  Zettai, Mugen 1 and Mugen 2 with zero failed or invalid snapshots.
  Across those discs, 41 function/disc pairs had held-out passes and 109
  had visible passes only. The two Eigou replays are pending.
- Wave 6 `1313774` and Wave 7 `3a93470` passed their unit suites.
  The previous partial Wave 6 Mugen 2 snapshots remain outside the
  accepted replay manifest. Wave 7's finalizer requires passing
  coverage for every candidate on each disc where it exists.
  The Wave 6–8 finalizers and replays wait on their matching supervisors.
  Wave 7 follows Wave 6 acceptance. Wave 8 `0c0c6d9` integrates 49 functions
  from Luna slices t29 and t30. The link audit found the same two missing symbols across all five discs.
  The pinned revision restores C01583, fixes the C04062 declaration match, and sizes the C01583 fixture
  through the last valid record on each disc. All 762 runtime checks passed after linking. The
  decomp suite crashed in C06827's test because the guest SP was zero. The current revision seeds
  a valid stack. The next run linked and passed 762 runtime tests, then finished all 6,189,144
  decomp checks with 28 failures. C02795's 15 failures came from fixture values laid out as
  integers instead of floats and a missing stream pointer. The fixture is fixed in `ddd1afa`.
  Luna's t30 fixture correction `f79d94d` addresses the other 13 assertions using the stock field
  offsets, signed table index, exact float operations and merge results. Both fixture changes
  passed five-disc syntax checks. Wave 8 v5 then passed all 762 runtime tests, 6,189,144 decomp
  checks and the host sound suite. Capture, finalizer and replay keep the same pin and wait for
  Wave 7 acceptance.
  C01583 `5d980bb` models the
  two copy paths and eight taken checkpoints and binds the original generated routine on each disc.
  Its full-register and memory proof waits for the Wave 8 unit receipt. Wave 9 staging `e017456`
  combines 51 functions from Luna t31/t32/t33. Compile corrections `9eed561`, `38ac75b`
  and `e017456` match the guest pointer and result types to stock and fix fixture declarations.
  All 13 t31/t32/t33 source and fixture files compile in syntax-only mode on each disc.
  The five-disc binary linked at `e017456`. The run reported two WT32 mismatches before
  crashing in C04665's synthetic case. GDB found the guest object argument contained
  low word 0x44010000 instead of the fixture address 0x00010000. `24c3969` corrects the
  address, skipped-loop assertions, C04566's original 0xfffff3ff flag mask and C04571's
  high-word selector expectation. Wave 9 staging `d61aa68` adds C04665's resume
  corrections and a fixture that changes the object and full-width state word
  while the loop is parked. The incremental five-disc unit suite passed all
  6,195,466 checks. The focused Axl suite also passed 1,890 checks across five discs.
- C04665 models its loop checkpoint. C00681 and C04686 are staged in `e456371` with the five-disc
  generated charges audited. The C04684 candidate `1924d08` uses C04686 and covers both dispatch
  checkpoints and the taken backedge. The standalone stock proof `d3b8ebf` binds the actual
  C04684, C04686 and C04589 bodies and runs both versions through the same scheduler. Binding
  generation passed on all five discs and the build is queued. C03313 `962068d` fixes signed ADDIU
  and the two SP lanes. Its
  standalone stock proof `bcf3a4d` binds six generated entries per disc and is queued. Caller
  integration remains in its own Luna worktree. Both routines await unit
  execution. Luna's C00669 `847d1b2` fixes the lookup offset, guest stack lane and dispatch. It is in the timing integration.
  C05121 `cbfe43a` models the MMIO writes and register lanes. Optional proof `30b1567` builds the five
  registered stock bodies and runs the same VIF/GS fixture against each stock/native pair. The
  aggregate binary linked and hit the old Wave 9 fixture crash. The standalone
  run at `a69adb3` exposed a fixture reading VIF1_CYCLE through the MMIO write
  cache. FBRST clears the live VIF state. `ee7acf8` checks the live latch
  before, during, and after reset and is queued for generated comparison.
  Wave 9 timing integration `550d70e` combines C00681, C00669, C04686,
  C04684, C05121, C03313 and the updated C00668 leaf. C00668 preserves both GPR lanes, compares the
  complete 64-bit ID against the sign-extended table word, and publishes the stock branch state
  from seeded guest entry. C03414 is integrated with self-timed JALs and an uncharged inline tail.
  Its fixture asserts the nested C00669 and C03313 checkpoints and now uses the guest thunk.
  Its three-disc generated proof `74b46d6` is queued. C01782 models the LOD selector's signed
  pointer load in the 8-cycle JAL delay slot and preserves C00401's guest scalar/FPU state.
  The optional LOD proof `a87443a` binds five registered entries and passed syntax checks on
  each disc. Its stock/native comparison is queued.
  C06001 models timer read ordering and the overflow reread. Its five-disc standalone proof
  `403ef7c` passed 40 generated comparisons across all five discs, including
  the overflow reread ordering and full GPR values. C06016 models handle validation and the exact
  8-cycle call to the timer reader. Its source and scheduler fixture passed syntax checks on
  all five discs. The narrowed stock proof reached parity in full state and
  call edges at `757fbb2`. Its independent expected result treated the timer
  MODE W1C write as an overflow assertion. Fixture `125892b` expects the
  cleared flag and is queued for all five discs. Luna's C03473/C03474 checkpoint draft `1fa5631` is under resume-state audit.
  C00679's guest entry repair reproduces the signed 64-bit clamp before the low-word multiply.
  The timing build found two fixture references that needed their local declarations.
  The repaired timing sources and C03473/C03474 branch are part of the unified `7dcd082`
  unit candidate. The slot callers use the guest-aware C00679 and live Eigou-1 s3 after checkpoints.
  Both t15 files passed syntax checks on all discs. The full unit build linked. The
  separate stock comparison at `3a2e56f` passed binding and syntax checks on all discs and
  waits for the slot unit job.
  C05549 `500c21f` adds software double-to-integer conversion with the original 8-cycle call
  to C05605, signed saturation and guest frame. C05605 now publishes its stock work registers,
  and C05549 compares final lanes in its four class paths. The generated opcodes and syntax
  checks matched across five discs. The optional proof `fc41cc0` binds 12–13 actual entries
  per disc, passed syntax checks and is queued.
  Follow-up integration `269e738` includes the timer queries C06002/C06013/C06014/C06015/C06017,
  counter leaves C06003/C06007, C01138's float windows, C00613's type-nibble setter, C06188
  camera RTTI, C04259's four table copies, and the C00070 VU0 near ray-sphere intersection.
  All 30 integrated syntax checks for the three new source/fixture groups passed. The unit
  run at `7dcd082` logged three Zettai C01138 failures before a SIGSEGV. The core
  locates the crash in C04259, which continued past its ninth table row. Fix `69c76c8`
  exits on the first untaken edge and tests that the epilogue restores the entry SP.
  All ten C04259 syntax checks passed. Its separate proof `d11b929` links only
  the C04259 slice. Luna's `c56bcc0` binds the parked internal resume PC
  to a trap in the standalone proof, allowing the real fiber checkpoint to
  resume in place. Its five-disc comparison is queued.
  The next combined run moved beyond C04259 and faulted in the C01782 checkpoint
  fixture's KSEG0 read. The fixture used a plain 32 MiB allocation. `3516ea6` uses
  the runtime's mapped RAM aliases. That rerun reached Mugen 1 and faulted in
  C04665's test stack for the same reason. `a0065c5` applies the analogous
  runtime arena fix. Unified rerun `f3ea4b0` also includes the live VIF1
  latch assertion and Luna's C01138 fixture correction `076696b`. All five
  generated float windows round DIV.S before ADD.S/SUB.S, so the affected
  output was one ULP from the direct 2/3 expectation. The t15 fix at
  `7968087` forwards the entire signed index through DADDU to C00679
  before the callee-specific clamp. V8 finished 6,220,474 checks with
  51 failures, all on Eigou 1. The 40 C03180 upper-lane failures came from
  eight fixture assignments per case overwriting the sentinel before
  comparing it. `32beba2` seeds those low lanes without erasing the high
  lanes. V9 cleared all 40 C03180 assertions. Its t15 cursor change
  regressed cleared-object state and was reverted. The preserved v9 log is
  `ga2d_tests-56348c0.log`. Combined v10 `5b36bc2` restored the prior
  loop behavior and finished 6,220,479 checks with 15 Eigou 1 t15 failures,
  including four new walk assertions. The diagnostics show six loop
  observations versus five expected and variable nested getter counts.
  Luna found that the Eigou 1 C03313 JAL at +0x88 had been counted
  as a loop edge. The actual backedge is +0xb4. Combined v11 `e59df4d`
  finished 6,220,479 checks with two failures, both in the three-target
  checkpoint fixture. Each of the first two checkpoint pairs was compared
  to the final vector length. V12 `c86a72c` checks the total and each
  pair separately. The five-disc rerun passed all 6,220,480 decomp
  checks, followed by 767 runtime checks and the sound suite on the same
  pins. The sealed translator scan rejected this coordinator composition
  for its four build/generator files and seven edits to existing names
  rows. Six rows add timing flags. C00668 also widens the ID to i64.
  The targeted coordinator audit against the exact Wave 8 source
  reviewed eight timing/ABI row changes, 402 additions, and the four
  shared build files. It found no new call-outs or receipt edits. The
  sealed Wave 9 capture is queued behind Wave 8 acceptance. The optional
  generated leaf check was then enabled explicitly for v12.
  It passed 1,081 actual generated entry comparisons and 6,224,962
  total checks. C03313's standalone proof `e4665be` passed on all five
  discs after deduplicating shared generated bodies and observing the
  native JAL without parking the fixture. The C04684 proof `cbf570c`
  passed all 25 cases after preserving the stock table base in a1.
  Its production fix is integrated in `403194b`. Correcting the
  old a1 expectation in `07a5c96` restored all 6,224,962 checks.
  That pin also built all five gameplay binaries and passed 767
  runtime checks and the sound suite. Each binary is hash-pinned.
  Separate C01782/C00401 proof `3c83b2d` passed all five discs.
  C06015/C06017 reread the live handle after the nested
  JAL checkpoint. C06003/C06007 publish the original memory-operation PCs. C00070 preserves
  the original in-place normalization and load/store order when output aliases origin.
  The C06013 stock proof at `ec5e167` passed all five discs after
  matching the stock edge and final-dispatch accounting. The C06002
  proof `f9268a3` passed the coordinator's pinned five-disc repeat.
  C06004/C06008 proof `850c46a` passed seven cases on every disc.
  The C06015/C06017 proof `4ce4ebb` is queued with the same corrected
  observation and timer reset logic. Additional stock proof pins for C04259 `ade6376`, C00070 `4a5b278`
  and C06003/C06007 `3bbd766` passed binding and syntax checks across all five discs. All three
  now have queued runtime comparisons. C06002 proof `f9268a3`
  passed on all five discs after recording native edges without parking
  at unregistered syscall PCs and seeding MMIO after scheduler reset.
  The coordinator launched a repeat through the pinned wrapper. C06016 `5243063` seeds
  the timer after the scheduler MMIO reset. C04259 `6f129ff` accounts for
  loop checkpoint observation before dispatch of the resume. The sealed
  generated/native comparison passed on all five discs for both. Timer getter proof `a7468d4` likewise passed five-disc
  binding and syntax checks and is queued. C00613 +0x58 is a separately registered
  getter inside the enclosing analysis range and should be tracked independently of the setter.
  The timed-callees run completed 6,194,081 checks with 20 failures. Luna verified Axl_ReleaseBlockRange
  uses the pointer at entry+0x0c on all five discs and corrected the fixture in `446454b`.
  The rerun and the three dependent compositions use the corrected fixture.
  The Axl runtime namespace correction in `4850d72` also repins the independent stock proof jobs.
- Collision follow-up `025e3d6` adds C03092 on Mugen disc 1 and both Eigou discs.
  It covers a ray-sphere hit, a miss and the mode-5 matrix offset. The C02220 guest entry
  now follows the stock register and cycle state through C00405. All 20 syntax checks
  passed. An isolated runner linked against the built Wave 8 leaf runtime passed 36
  checks on each supported disc. The combined `7dcd082` candidate includes C03180
  for Eigou 1, corrected to load its
  matrix directly and preserve the preceding branch PC at the first call. C00933
  and the C01931 guest-state repair are integrated with zero-cycle registration.
  All 25 syntax checks for those five source and fixture files passed. The optional
  The generated C00070 comparison at `a40b1a8` passed on all five discs.
  The C03092 proof needed its test-support include. The C03180 proof's initial
  scheduler snapshots were missing and an assertion indexed the empty vector.
  The C03092 dense registry fix `df63308` passed the actual generated comparison
  on Mugen 1 and both Eigou discs. C03180 `23152ca` hit an unregistered scheduler
  target at 0x197f00. Its proof at `c6f2dd7` registers fail-fast validation PCs
  so the scheduler can resume a parked native frame and detect any escaped dispatch.
  That comparison reached return in both modes but still diverged at call counts
  and cycles. Fixture `34fcc84` keeps the observation wake on the native
  side only so it does not perturb generated dispatch. It passed the actual
  generated-stock Eigou 1 comparison. C03093 and C03181 still require untranslated callees.
  Next frontier `3bb8a19` includes Luna’s C01740/C01833, C00901/C05864,
  C00750, C06092, and C00762/C00906. The focused C01740/C01833 suite passed 70 checks on five discs
  with the generated JAL link at entry+0x10. The C00750 fixture corrections
  for VF0, live a2, and negative zero passed 4,365 checks on five discs.
  The new nullable member leaf C06092 `a5df6ad` passed 100 focused checks
  across all five discs.
  Luna's C06004/C06008 interrupt wrappers are also in `e329002`. The integration
  preserves the incoming branch PC when the generated JAL delay slot contains NOP,
  including the two conditional EIntr paths. The wrapper source and fixtures passed
  ten syntax checks. The wrapper stock comparison at `ccbbd98` is queued.
  C00750's `99244ec` matches the two normalization steps in the generated body
  and resumes its nested call continuations from the live stack and saved registers.
  Its focused tests passed on all five discs as described above.
- Timer candidate `02af128` adds C05998 alarm insertion and C06005/C06006 counter
  release on the existing C05999 leaf. The prior commit `d88caf4` passed ten syntax
  checks and 570 directed checks on each of the five discs using the pinned Wave 9
  runtime. The checkpoint fixture at `02af128` changes the live list cursor and
  passed 579 directed checks per disc. The original comparison at `52d5255`
  needed guest-entry event scheduling. The repaired proof `80d1947` is queued.
  `54b698a` adds C06027/C06028 alarm release with separate stock behavior when
  the nested counter free fails. The focused suite passed 2,990 checks across five discs.
  The separate stock comparison is repinned at `8afa3b5` with the guest-entry
  checkpoint scheduling correction. That comparison still diverged, including
  different checkpoint counts and guest state, and remains open.
- Newlib heap calls C05644/C05645 are staged at `17e3bba` with source and fixtures
  passing five-disc syntax checks. They reuse the existing GetThreadId, WaitSema,
  and SignalSema implementations. The focused run on scheduler runtime `85f1de0`
  passed all 1,045 checks. A stock comparison with a blocked waiter is in progress.
  The separate EndOfHeap syscall boundary C05766 at `ded8803` passed 385 checks.
  The allocator's remaining sbrk dependency C05801 uses COP0 and is tracked
  separately. Luna's stock-only C05989/C05991/C05992 timer/ERET proof built and
  ran on all five discs. Its only failures were the expected final branch PC for
  EIE-on cases. DI clears EIE before the backedge, and ERET leaves branch_pc at
  entry+0x0c. Fixture correction `e4f1feb` passed all five generated stock
  comparisons. The isolated native pilot `801bee6` adds C05989/C05991/C05992
  and compares full generated/native context, timer state, RAM, and cycles
  on five discs. Source syntax and actual proof bindings passed on all five.
  Its sealed generated/native proof passed on all five discs. C05990 at
  `3052a59` adds the matching COUNT alias. The full-symbol binder distinguishes
  the preceding JR fragment from the actual COUNT entry. All five source and
  proof configurations passed syntax. The sealed COUNT comparison fast-forwarded
  after the first native receipts and passed on all five discs. C05997
  SetNextComp `34d8857` passed its generated/native comparison on all five
  discs, covering seven timer-list cases each. These include inactive and
  empty lists, near and far compare values, and taken backedges. The
  C06011 iStopTimerCounter caller slice is assigned at `f0dbf9d`, with
  SetNextComp, the timer reader, and the unlink leaf staged.
  C05995 StartTimerSystemTime and C05996 StopTimerSystemTime at `7127397`
  passed sealed generated/native comparison on all five discs, covering
  eight start/stop, running/stopped and EIE combinations per disc.
  C05736/C05737/C05741/C05742 are in the Luna syscall worktree.
  C05813/C05814 wrappers at `275ff3a` preserve the full-width cause,
  both EIE paths, original GPR state and the three JAL boundaries.
  Five-disc normalized raw audit confirmed matching wrapper instruction
  shapes and stable call offsets for InitTimer and EndTimer. Luna's
  numeric leaves `d98b06f` are included in wrapper proof `a9ba9ad`,
  which passed all five discs. Inspection of the actual registered
  leaves found that NOP-delay JR preserves branch_pc. Candidate
  `1661cd3` makes that correction and tests the four actual bodies,
  in addition to the wrappers. The sealed proof passed all five discs at
  `1661cd3`. C05994 `3fdcbde` matched the early guards
  across five discs and diverged on the EIE-off shutdown return. All
  five generated bodies branch to the common zero-result move.
  `6f12d43` fixes that continuation and passed the sealed generated
  comparison on all five discs. C05993 InitTimer is
  assigned. The actual generated memset has a registered entry, and
  C06023 at `211f25b` now models 63 scheduler-visible taken backedges
  and passed syntax on all five discs. Its stock proof must bind the
  separately registered resume fragment. C06011 proof `ec874ea` is
  queued with `c498512`, which
  preserves branch_pc at its first NOP-delay JAL.
- C05961 startup semaphore creation is translated at `5e15ca4`.
  `688c6e1` binds the real crt0/CreateSema bodies and compares guest
  frames, both call edges, assigned IDs and scheduler counts. The
  sealed proof passed on all five discs at `688c6e1`. C05965
  FindAddress and C05968 SetSyscall are translated at `edc4598`, with
  all five source syntax checks passing. `5218b6d` binds their actual
  references and checks the emulated syscall map and RAM mirror.
  The C05965/C05968 standalone checks passed on all five discs in the
  C05967 suite. C05967 itself is translated at
  `73a0b68`. The registered generated corpus confirmed six static
  JAL sites and a charged backward edge. The pinned `4c5b9f4`
  proof covers initial equality, either search advancing once, and
  both searches advancing with a taken backedge. It compares full
  call/return context, cycles, frame bytes, installed handlers and
  the table base. Source and proof syntax passed on all five discs.
  The first sealed run matched the four initial-equality call edges,
  48 cycles and the resolved table on all five discs. GDB identified
  the first Zettai snapshot difference in the host alignment padding
  after the last guest field. The proof-only fix `b529778` and its
  five-disc rerun are in `unit-kernel-syscall-init-v2.log`.
  The five-disc address audit is in `kernel-next/C05967-addresses.tsv`.
  C05969 _InitSys also needs InitAlarm, InitThread, InitExecPS2,
  InitTLBFunctions, and C06029 before it closes. C05749 CreateThread
  and C05751's numeric StartThread entry are translated at `b15c0b9`.
  `0721a9d` compares their actual generated entries, null and invalid
  arguments, a successful create/start, and a higher-priority worker
  that preempts the caller at the separately registered JR. Source and
  proof syntax passed on every disc. `7aabbc5` updates the C05812
  Status.IE leaf to publish the generated JR position and result,
  leaving EIE independent. `fa2c69a` passed five-disc proof syntax
  and adds six COP0 cases to the exact thread proof. That sealed suite
  passed all five discs, including the preempting worker and the heap
  lock baseline. The C05827 StartThread caller remains open.
  The registered corpus inventory in `kernel-next/SDK-MULTI-ENTRY-SYSCALLS.tsv`
  identifies 26 clusters, 115 cluster/disc pairs, and 236 additional
  numeric syscall entry addresses, including C05755, C05759 and C05776.
  None is installed in master, Wave 9, or Wave 10. C05755 and C05759
  have both physical entries translated at `28a9105`. The isolated
  `e949b6c` differential binds and checks all four entry addresses
  individually. Its five-disc build resumed. The isolated production
  update `418b36b` emits a separate native thunk per physical entry.
  All ten per-disc secondary addresses matched stock registration.
  Runtime `c419f93` carries the guest address in L1 and L0 receipts,
  and `e7522a7` requires every address before granting an L1 pass.
  An isolated build of those pins and the focused proofs is queued.
  The standalone physical entry gate passed synthetic positive and
  negative capture tests. It rejects repeated anchor entries, wrong
  addresses and binary hash changes. Runtime child `7b63a2d` adds a
  two-address shared-cluster L1 regression and still needs execution.
- Luna staged C05496 `a648d21` with directed bit-pattern and call-timing checks.
  It is syntax-checked. Audit the stock temporary-register effects of
  C05543/C05544/C05545 before integration. Luna's C05496 stock proof
  `16924a1` binds nine generated bodies and reports caller-saved differences.
  It passed syntax on three discs. Its first executable run lacked a
  private dense table. Fixture `7609117` adds the table and native
  edge observer. That build rejected the external table size as a file-scope
  variable bound. `e2d21e5` uses a constexpr bound. Its three executions
  each passed 46 result and root-call assertions. Diagnostic comparisons
  exposed remaining stack, call-register, branch PC and inclusive cycle
  differences. The Mugen 1 iy-zero path costs 2,384 stock versus 112
  native cycles. Luna's `bf7ff8b` sealed three-disc run passed all 146
  scoped assertions on each disc, including complete small-return
  checkpoint, stack and cycle comparisons. Polynomial paths retain
  their guest-state and cycle gaps. C05508 dependency proof is queued.
  C05484/C05489 at `a329bfc` passed 105
  focused value checks across five discs. The atanf and atan2f
  scheduler checkpoints remain subject to a generated comparison.
  C00762/C00906 `c2892f0` passed 1,080 focused checks across five discs.
  The suite covers the C00915 JAL checkpoint and runtime RAM aliases. C05644/C05645's
  blocked-wait proof is at `4e0f701`, with all five generated closures and
  syntax checks passing. Its baseline runtime comparison uses `17e3bba`.
  All five generated C05645 tails call the named SignalSema wrapper inline.
  It sets PC from RA before signaling, preserves v1=-1, and charges no
  extra dispatch. Isolated fix `f4126d8` uses the same runtime primitive.
  The corrected directed run passed all 1,045 checks. The blocked-wait
  baseline confirmed v1=-1 versus 0x42, an owner resume-PC discrepancy,
  and 112 versus 120 cycles on all five discs. The repaired termination
  fixture and tail fix at `5e53bb9` removed the register and resume-PC
  differences. The proof still reports 136 stock versus 128 native cycles
  and rejected both final worker states. The completed `7c56f71` rerun
  detects both workers returning, agrees on the final lock and thread
  state, and isolates the eight-cycle deficit to before the waiter returns
  from its first acquisition. The stock dispatcher charges a virtual pass
  after parking inside that JAL. Candidate `ea394c9` mirrors the pass at
  the original fallthrough PC. The generated/native run then matched
  phase cycles and final cycle count (136) on all five discs. Its worker
  completion guard rejected legitimate dispatcher returns. `9cee0bf`
  checks the exact continuation PC, and the blocked-wait proof passed on
  all five discs at 136 cycles. The next kernel slice `bd485f0` imports
  that heap lock and its syscall dependencies together with seven
  generated-proven timer controls on top of Wave 9. On runtime
  `85f1de0` the exact 15-function composition passed 6,221,935 unit
  checks plus all five generated Timer 2 and blocked heap-lock proofs.
  Its cluster manifest matches the 15 additions and preserves every
  prior Wave 9 metadata row. All five gameplay binaries linked and
  match their saved SHA-256 manifest. The runtime suite passed 770
  tests, and the host sound suite passed. Reclaimed 2.1 GB of
  reproducible compiler objects after the build and rechecked every
  gameplay binary hash. Gameplay acceptance remains pending.
  C05801 sbrk is implemented at `b3e36a4`.
  The focused runner initially rejected three inherited zero-cycle metadata
  rows. `d6ce33d` adds the existing generator support. The rebuilt Zettai
  fixture ran 74 checks and failed three COP0 status assertions. The
  independent generated proof will compare the final EIE state.
  C06090 RTTI initialization `7f0d2e7` passed five-disc syntax on `d25d709`.
  The first Zettai run failed 60 of 436 checks because a 16-byte test
  helper overwrote adjacent 8-byte RTTI objects. Correction `1dce061`
  passed 436 focused checks on each disc. The independent prerequisite
  proof `09b31d0` ran all five discs and found cycle and C06104
  checkpoint discrepancies. `1acf9d6` passed five discs with a forced
  cold checkpoint and corrected the Mugen 2 RTTI address. The C06104
  unforced cold case measured 24 stock versus 40 native cycles at
  `1acf9d6`. The `8ee1d60` single-JAL correction is queued with
  separate forced and unforced cases, using the actual fiber scheduler.
  Its result is required before C06090 integration.
- The integrated 329-leaf candidate `ed6ea5e` passed 1,081 directed stock comparisons across five
  discs, 762 runtime tests, 6,195,805 decomp checks and sound tests. Gameplay capture and L0 replay
  are queued. The Wave 8 and leaf composition `6ccf16d` passed 6,198,163 decomp checks,
  1,081 directed stock comparisons, and the host sound tests.
  Scalar expansion `e957be1` adds 48 scalar and dependency leaves. Its five-disc suite passed
  6,210,246 checks including 1,267 directed stock comparisons. `b132c34` adds eight absolute
  global-memory leaves and 28 C05158 VU0 register test cases per disc. Its five-disc suite passed
  6,210,664 checks and 1,303 directed stock comparisons. `918d172` adds the C05703
  zero-charge tail to C05701, and `96dcdb7` adds 16 straight-line memory natives. The shared
  directed generator now uses thunkgen's C++ name mangling. All 5,266 binding rows resolve to
  declarations across the four candidates and five discs. `5c4079a` adds eight call-closed state,
  animation and list leaves, with 40 independently bound stock entries across five discs.
  `867e4fc` adds four exact-byte equivalent leaf entries and the C02355 timed word clear.
  Its directed suite binds 1,450 entries and compares C02355 with the stock runner at every taken
  checkpoint. The unit jobs are queued in order. The
  focused 5,200-vsync Wave 4 C05158 run passed 2,530 Zettai comparisons and added an L1 coverage row. A sealed manifest
  holds 14 visible and two held-out fixtures for isolated replay.
- Zettai C05811 passed 2,224 completed stock/native comparisons with exact cycle charging and zero
  mismatches. Five calls ended before comparison. The deliberate v0-bit control completed and
  reported 2,224 expected mismatches. The other four disc checks are queued.
  WaitSema/SignalSema scope `bb75004` passed
  769 runtime tests and 6,082,187 decomp checks, including live fiber and once-only effects. Its
  blocking caller C05036 `da93d03` passed 769 runtime tests and 6,082,467 decomp checks. Its real
  fiber regression covers the replacement semaphore ID after a blocked wait. The additional
  semaphore syscalls passed 770 runtime tests and 6,082,437 decomp checks at `8278bab`.
  C05200 `ad8660a` translates cmd_sem_init. Its unit run passed 6,083,617 checks and its Mugen
  disc 2 binary built. The pinned exact-charge gameplay proof is queued.
- SIF SetDma `ea4cbb1` passed 769 runtime tests and 6,082,267 decomp checks including payload and
  the single completion IRQ. Its Mugen disc 2 gameplay comparison is queued. Three call-closed
  natives at `bb78554` compiled. The suite found test expectation errors for a full 64-bit OR and
  LUI plus a signed displacement. Revised `e853140` includes both fixture corrections and two
  more Luna RTTI initializers. The rerun found an unqualified guest pointer type; `4957c6d`
  fixes it. The repinned five-disc suite passed all 6,199,298 checks.
  Luna's C04932 `d50593d` is staged. `55b2b3f` measures actual registered fragments, original ELF
  jump tables and 16 stock scheduler paths per disc. The independent ELF decoder caught four
  packet-prefix address errors that the candidate now fixes. All 80 stock cases passed with
  matching receipts in both fastpass modes. `9a8aa3e` queues the native under the same runner
  for full register, packet, frame and cycle comparison. The linked suite reported 20 fixture
  failures at packet words +36 and +40, four per disc. The sealed stock output confirms the
  fixture offsets were wrong and Luna fixed them in `4edd15d`. The directed comparison also
  found mismatches on 12 paths per disc. Luna's `c233804` models the two missing
  C04624 transfers and restores the mode-5 GPR results. The coordinator's `29016be`
  models the selector-3 LUI and the JR-delay write to v0 at their respective checkpoints.
  The sealed stock/native comparison completed at `29016be` with zero mismatches
  across all 80 directed paths and passed 6,194,743 decomp checks. The timed C05671
  strcmp candidate is still experimental. Standalone
  proof `17411ec` binds its registered original entry and resumes and is queued on all five discs.
  The high-fanout Luna RTTI slice and 31 more matching raw wrappers are integrated at `cd5ef71`.
  Its 36 additions passed all 6,233,498 checks in the five-disc unit suite.
  `051df34` adds the C06669 exception initializer and fresh/already-set fixtures on every disc.
  The exception initializer suite passed 6,234,448 checks on all five discs.
- The coverage audit found sealed snapshots for 55 unresolved function/disc pairs in accepted waves.
  Replay is queued after Wave 5 capture. The completed C05158 focused run reduces the outstanding
  Wave 4 function/disc pairs from 79 to 78.
- The indirect caller C06074 passed its synthetic register-lane checks in `work/c06074-lanes`.
  The clean Zettai probe uses the recompiled callback and reached 5,200
  vsyncs with its one expected cluster checked and zero mismatches. The semaphore
  stock baseline reached 5,200 vsyncs and its binary hash matches.
  The C06074 control has a separate branch, built successfully, and requires
  a mismatch naming C06075 and C06076 as the original and perturbed targets.
- The coordinator logs, exact candidate pins and supervisor scripts are under
  `run/work/resume-pilot-dossiers`. Keep fixture captures private and report L0 separately from L1.

## Workflow of a wave (what the coordinator runs)
Scripts: `R` = `<private root>/research/native-decomp/run`, coordinator helpers in `R/coord/`.
1. `R/coord/wave_setup.sh t19:game t20:game t21:common t22:unknown` - claims 25 "ran" clusters per slice
   (`worklist.py claim <slice> 25 --owner <o> --ran-only`), creates the five-disc worktrees (`mkwork.sh`) and the
   dossiers (`dossier.py`). Top up a short slice with a second claim of another owner.
2. One Sonnet translator per slice, prompt = "read `R/BRIEF-translator.md`, then the worktree's `AGENTS.md`", the
   slice's clusters/dossiers, and the coordinator notes (unique names and kData_ names, 64-bit argument widths,
   jump tables read on every disc, build only via `build.sh <slice> ga2d_tests`, shell hygiene, commit trailer).
3. Review each report; run `R/coord/audit_fn.py <slice decomp tree>` (per-function per-disc numbers: every CHECK row
   is read by hand - usually a per-disc base plus a fixed offset or a loop count) and `R/coord/jtab.py` for jump
   tables. Send real problems back to the translator.
4. Integration tree `wN` (`mkwork.sh wN native-wN native "<five discs>"`), merge all slice branches (names.tsv conflicts
   are unions), check duplicate names/clusters and `tools/thunkgen.py check`, write `work/wN/clusters.txt`.
5. Gate: `gate.sh scan wN` (check its exit code; do not pipe it into `tail`), `gate.sh unit wN`, `gate.sh l1 wN`,
   `gate.sh summary wN`. Any mismatch: fix on the slice branch, re-merge, rerun all five scenarios.
6. `R/coord/merge_slice.sh wN <natives>` - merges the integration branch into master, adds its L1 rows, regenerates
   STATUS/progress, refreshes the progress block above and appends to `docs/WAVES.md`. Confirm `git diff decomp-wN`
   over src/include/tests/names.tsv is empty. Then `worklist.py release` each slice, remove the worktrees and
   branches, `public/export.sh --push`.
Corrupt control after runtime changes: `gate.sh corrupt <work> <native NAME, not cluster id> <scenario>` must report
mismatches (e.g. `Game_AddressOf5C54` on m2A: 80).

## Lessons that cost a gate (check these first)
- Per-disc struct offsets and immediates with identical code shape (wave 1's only L1 failures). Dossiers list every
  differing number; `audit_fn.py` finds the ones a native lacks.
- Whole-register argument tests (`beqz`/`slti`/`beq` on a0..a3 without narrowing) need i64/u64 parameters.
- Caller-visible side effects: a native must leave t0, vf registers and Q as the original does (trig `qmfc2 t0`,
  `_sceVu0ecossin` lui t0).
- Name collisions between slices (`Common_SetWord4`): grep names.tsv and data headers before naming.
- `GA2_NATIVE`/corrupt controls take the native's name; a cluster id makes the runtime refuse to start.

## Open items
1. **Call-out pilot (next structural step):** most remaining code has a `jalr` in or below it. Allow `ga2::call` in
   one pilot slice: gate scan allow-list for `ga2::call`, a `cycles_inclusive` row per call-out native, a corrupt
   control with a wrong call-out target in a real L1, STATUS counting call-outs as debt, worklist rule option.
   Candidates: the MPEG family unblocked by C05302 (`run/i2/NOTES.md`), single-target jalr sites from
   `jalr-targets.tsv`.
2. Make `coord/audit_fn.py` part of `gate.sh scan` as an advisory section; run unit tests under the game lock.
3. Natives never sampled by L1 rely on L0: 60 clusters have no snapshot (`run/i1/nosnap.txt`); `merge_verified.py`
   still hardcodes L1 (L0 rows are kept in `run/i1/results/`); held-out snapshots must be sealed with
   `run/i1/l0manifest.sh` after a recapture.
4. Skipped clusters (`db/wave/*.difficult.tsv`): fast-path callees (C00028, C00148, C04783, C04786, C04689), stale
   stack reads (C04643), spin loops (C04591), COP0 (C05810, C05812).
5. Unverified-by-construction areas: hidden delay slots in dossier listings are assumed nops (L1 would show
   otherwise); DMA-register natives have no unit tests, only L1.

## Next steps

Waves 6–9 are scheduled in accepted-wave order from the existing source
and runtime pins. The replay resumes validate existing receipts before
skipping those discs. The Wave 9 replay waits for its completed capture
and private snapshot manifest. Recheck the retained logs before
restarting the syscall initializer, four thread entries and C06074
wrong-target proofs.
The private coverage audit tracks L1 and L0 separately by cluster and disc.
It confirms all 250 Wave 5 L1 pairs and enumerates the 1,466 required
Wave 9 candidate pairs for the eventual capture and replay receipts.

- C05801 `609c6aa` passed the sealed generated comparison on all five
  discs after `b22d03b` corrected the saved EIE mask.
- C06104 `53e15fc` passed the forced and ordinary cold paths and the
  warm path on all five discs at 40, 24 and 16 EE cycles respectively.
- C05508 `c0910d1` passed 359 scoped assertions in each of Mugen 1,
  Eigou 1 and Eigou 2. The C05496 polynomial dependency closure remains open.
- Wave 11 `bf8c5c2` composes six functions over Wave 10. It brings
  together the CRT startup semaphore and syscall table leaves with
  C05801 sbrk and its EndOfHeap and errno dependencies. All five
  discs passed the generated blocked-wait, startup semaphore,
  syscall table and sbrk comparisons at runtime `85f1de0`.
  The combined unit suite passed 6,222,305 checks.
  All five gameplay binaries match the SHA-256 manifest after build
  cleanup. The runtime suite passed 770 tests and the host sound suite
  passed. Gameplay acceptance remains open.
- The profiled SDK candidate `b6502a0` composes C04431/C04433/C04435
  and repairs the registered memclr dependency C05131. Its source,
  directed tests and expanded private generated proof passed syntax
  on all five discs. The directed memclr and multistream
  comparisons passed on all five discs. Code-only composition
  `0743e47` adds the stock-verified scalar predicates and their
  fixture to that base. It passed thunk generation and still
  needs a combined gameplay gate.
- The isolated DMA/IPU tree at `e288b8a` adds C05133 sceDmaReset
  (`5603ae5`) and C05341 sceIpuInit (`485b474`). Raw instruction
  counts and all differing operands were checked across five discs.
  The stock fixtures bind three DMA continuations and all eight IPU
  read checkpoints. They compare DMA register state, the environment
  and stack, IPU state and complete guest return contexts. C05134
  also has four distinct validation-return cases and a success case.
  All five source and generated proof syntax checks passed. Both Luna
  guest-entry dependencies are integrated. C05134 `c4cd9e7` preserves
  the five pre-validation reads and distinct return slots. C05340
  `631faac` is integrated with `aeb442d`, which preserves MMIO PCs
  and applies self-timing only to the moved helper.
- The default event wrapper family adds 159 profiled wrappers
  (`c8fafac`) and binds all 636 physical entries and return
  continuations to generated stock (`de216b2`). The selected callees
  share the audited one-word store shape and an i32 return. Each
  fixture compares the stock and native result, neighboring words,
  stack frame, full CPU context and cycles, with and without a forced
  preemption at the JAL. Both source and proof pass syntax on all five
  discs. The combined `76b13d3` device and event suite waits for the
  profiled SDK supervisor before allocating a single capped build.
  It stages 161 new functions over the profiled SDK base and updates
  one timing row. Runtime and gameplay acceptance remain open.

- The DMA reset C05133 and environment C05134 proofs passed on all five
  discs. The first combined device run exposed an extra eight cycles in
  the C05340 tail call to EIntr. At `2a28332` with runtime `85f1de0`,
  C05341 IPU init passes on all five discs, including forced checkpoints.
  All 1,272 comparisons for 159 default event wrappers also pass after
  correcting the fixture's synthetic guest stack pointer.
- C05247 MPEG initializer candidate `5042933` combines the corrected IPU
  fixture with epoch-aware nested calls. The generated stock comparison
  passed on all five discs at runtime `85f1de0`, with three COP0 states
  and two forced checkpoint locations per disc. The linked proof binaries
  and receipts remain available after compiler object cleanup. The 13
  special event wrappers at `1397888` passed all 130 comparisons on
  the same runtime. The fixture now sign-extends the stock store offsets.
  All 65 decoded addresses were checked against the generated stores.
  Linked binaries and both sets of receipts remain after object cleanup.
  Wave 11 candidate `ac15ac6` stages those 13 wrappers on the same
  native callees. All 65 bindings and five-disc syntax passed. Its
  revalidation runs under `ga2-decomp-special-event-wave11-stock`.
  The five-disc C05827 StartThread comparison for `9016b45` reached
  the same successful nonpreempting case on every disc and confirmed
  equal 56 EE cycles. It failed on t0, which stock fills with the
  sign-extended last saved context word. The C05749, C05751, C05812,
  C05755 and C05759 subproofs in the same binaries passed. A separate
  C05827 correction is in progress for the guest frame, t0, dispatch
  timing and return paths.

- C01725 and C03633 have a staged source translation at `1c56b10`
  with the C03279 signed-word test they need. New stock comparisons at
  `468357f` cover three physical discs and compare complete guest
  registers, stack words and cycle counts, including forced checkpoint
  and conditional-return cases. Source syntax passed all five disc
  configurations and the fixtures passed syntax on all three affected
  discs. The initial binaries linked, but the first comparison exposed
  a noncanonical test stack pointer. Debugging confirmed that the raw
  stock stack adjustment sign-extends its pointer and the native
  call-in preserves the supplied EE ABI stack pointer. `0533914`
  seeds a valid pointer and retains upper packed-register checks.
  The retry passed the generated comparison on Mugen 1, Eigou 1 and
  Eigou 2, covering every physical entry of C01725 and C03633.
- The source-only thread caller branch `417e4f3` covers C05366, C00483
  and C00942. Code and thunk syntax passed all five discs. Inclusive
  timing and the C05366 negative-thread-ID path still need runtime
  verification. InitThread `0ff573c` preserves the stock positive-ID
  return of -1, adds the raw frame and delay slots and passes syntax
  on all five discs. Fixture `232b9eb` covers that return, injected
  CreateSema failure, real thread-ID exhaustion and successful preemption
  by the new kernel-top thread.
  C04409 is under separate ABI review.

- The original 80-byte guarded derived RTTI shape matched 64
  unclaimed functions across 307 physical entries. The
  `cd5ef71` RTTI base supplies 24 parent initializers plus C05573
  for 59 of those functions. Child `b9c4232` translates their 282
  entries with the original cold-path JALs, warm guard and guest
  frame. Source and generated registration passed syntax on all
  five discs. Exact `f4c5ace` binds all 282 stock entries and stages
  1,692 comparisons across warm/cold guards and three checkpoint
  locations. The initial run passed 1,410 of the 1,692 comparisons.
  In all 282 failures a checkpoint within the parent left the
  native path eight cycles short. `d59a4b3` restores the separate
  dispatcher return across that boundary. The pinned retry with runtime
  `7338761` passed all 1,692 comparisons. Wave 11 integration
  `729a30e` stages the 59 wrappers, 24 parents, and C05573 over
  `bf8c5c2`. All 282 stock bindings, the thunk check, and five-disc
  syntax passed. Revalidation at runtime `85f1de0` is queued under
  `ga2-decomp-rtti-wave11-stock`.
- The separate exception RTTI candidate `74b51db` adds the existing
  C06669 parent and C06656, C06659 and C06671. All 15 new physical
  bindings passed the generated audit and five-disc syntax checks.
  Its 1,782 comparisons are queued at runtime `7338761`.
  C06597 uses C06188. C06505 uses C06427, whose actual 80-byte body
  has JAL continuations at +0x24 and +0x3c. The separately registered
  +0x3c symbol is the second return, and the old 364-byte extent includes
  other registered entries. C06427 work proceeds with C06188 in an
  isolated candidate.

- Runtime `762dc74` admits StartThread (0x22) to the native-owned
  scheduler continuation path. A regression test distinguishes
  returning through the suspended native call from re-entering the
  generated JR fragment. Decomp `854ef69` makes C05751 use that path
  and keeps its fiber requirement out of the unrelated thread syscall
  entries. Syntax and registration checks passed on all five discs.
  The runtime regression passed and the suite recorded 771 passes
  with zero failures. `559fc86` combines the C05827 review source
  with those pins and preserves packed lanes, ordered guest
  effects and the dispatcher return. Its five-disc wrapper comparison
  passed, including in the initial C05822 composition `b7ae465`
  at runtime `762dc74`. The C05822 fixture stopped before executing
  its first case because synthetic PC 0x007a0b00 was outside the dense
  table. Static review also found the CreateSema JAL delay slot must
  set r18 (s2) with the signed-low-adjusted LUI base. The source
  currently sets r19 and truncates the high half on three discs.

1. Verify the independent Wave 5 L0 replay against the accepted L1 merge.
2. Track Wave 6 through Wave 8 acceptance and the queued Wave 9 gameplay capture.
3. Complete the C06074 and scheduler gameplay controls before promoting those pilots.

## Continuation prompt
"Continue the Galaxy Angel II decompilation as coordinator. Read `HANDOFF.md` (standing instructions, state, workflow,
open items), `AGENTS.md` and `docs/CONVENTIONS.md`. Finish any wave in flight (gate, merge with
`coord/merge_slice.sh`, clean up, export), then plan the next wave: claim slices, launch Sonnet translators with the
brief, audit their work, gate the integration tree and merge. Rewrite HANDOFF.md before you stop."
