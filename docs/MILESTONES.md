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
