# Implementation and gameplay verification

The primary bar counts merged native functions with nonzero original size. Shared functions count once.
With 7,380 functions, gameplay batches start at 3,690 (50%), 5,535 (75%) and 7,380 (100%).
The byte meter is independent. The verified meter requires an L1 pass on every applicable disc.

## Between milestones

1. Translate independent groups in parallel. Check call dependencies and generated bindings for all
   applicable discs. Build and run synthetic unit tests and replay available saved inputs offline.
   Resolve known mismatches before merging. Document missing fixtures and untested paths.
2. Merge source, tests and registrations in an isolated integration checkout. Use the private
   coordinator's implementation path for ordinary waves. Keep proof and verification tables unchanged.
   Import previously completed evidence separately after checking its source, runtime and receipts.
3. Regenerate status and progress after each merge. A scheduled batch means continue implementation.
   A due batch means freeze the measured revision and prepare the gameplay suite. Avoid ad hoc live runs.

## At each milestone

Use the private coordinator's milestone wrapper for live runs. It checks the clean master database
with `python3 -IB tools/progress.py --require-gameplay PERCENT` before taking the game lock.
Generate the outstanding pairs with `tools/progress.py --gaps FILE`. Group by disc and scenario,
split callers from callees where instrumentation requires it, and keep gameplay serialized.
Run corrupt controls and check timing and saved-state replay. At 100% include the full regression
suite across all discs, including already verified functions.

Review actual logs, failures and unobserved pairs. Import only valid L1 receipts. Seal the private
batch manifest with source/runtime revisions, selections, results and remaining gaps. Append its
percentage and SHA-256 to `db/gameplay_batches.tsv` once the batch has finished and been reviewed.
Regenerate progress. A batch record advances the schedule only. It grants no verification credit.
Carry uncovered pairs forward and report remaining gaps even after the final regression.

## Header base

`cmake/header_base.txt` names the revision whose `db/names.tsv` rows `ga2gen.h` holds; rows added since go to
`ga2gen_slice.h`, which the build force-includes into newer files only. Older files therefore keep their compiler cache
entries when functions are added, and an integration build compiles only what is new since the base. The coordinator moves
the base forward every few waves: build the current master with `-DGA2D_SLICE_BASE=` (no split: every file sees every
name, which also proves that no new name collides with an older file), run the unit suite on that build, then record the
revision. The implementation gate checks that the two headers together equal the unsplit header.

For a warm integration build, setting `GA2D_BATCH_BASE` to a local revision descended from the slice base
freezes the slice header too. Only newer files need `ga2gen_batch.h`, which includes the slice header.
The default is empty. Use this option only for append-only additions. Keep the base and slice declarations
unchanged, compare the combined declarations with an unsplit generation on every disc, and verify that
the generated registration source differs only in the header it includes. Clear the option before an
unsplit build or when moving the slice base. The same offline and milestone checks apply in either mode.
