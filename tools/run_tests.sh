#!/bin/bash
# run_tests.sh <ga2d_tests binary> <log file> [seconds]: the full unit suite as five parallel processes, one per disc
# (GA2T_DISC). Joins the five logs in disc order into <log file> and ends it with the same summary line as a single run:
# "ga2d_tests: N checks, M failed". Exit 0 only if every disc ran to its own summary line with 0 failures. GA2T_ONLY is
# passed through. Run it from the runtime source tree, as the single binary is.
set -u
bin=$1; log=$2; limit=${3:-2400}
discs="zettai mugen-1 mugen-2 eigou-1 eigou-2"
pids=()
for d in $discs; do
  GA2T_DISC=$d timeout "$limit" "$bin" > "$log.$d" 2>&1 & pids+=($!)
done
bad=0; checks=0; failed=0; i=0; : > "$log"
for d in $discs; do
  wait "${pids[$i]}"; rc=$?; i=$((i + 1))
  cat "$log.$d" | sed -E 's/^ga2d_tests: ([0-9]+ checks, [0-9]+ failed)$/ga2d_tests['"$d"']: \1/' >> "$log"
  line=$(grep -E '^ga2d_tests: [0-9]+ checks, [0-9]+ failed$' "$log.$d" | tail -1)
  if [ -z "$line" ]; then
    echo "FAIL [$d] no summary line (exit $rc: crash or timeout)" >> "$log"; bad=1; continue
  fi
  set -- $line; checks=$((checks + $2)); failed=$((failed + $4)); [ $rc = 0 ] || bad=1
  rm -f "$log.$d"
done
if [ $bad = 1 ] && [ $failed = 0 ]; then failed=1; fi
echo "ga2d_tests: $checks checks, $failed failed" >> "$log"
tail -1 "$log"
[ $bad = 0 ] && [ $failed = 0 ]
