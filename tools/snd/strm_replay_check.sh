#!/bin/bash
# A5a check: replay a MultiStream capture (GA2_STRM_CAPTURE) through the host message layer and compare it with what the real STREAM.IRX did.
#   tools/snd/strm_replay_check.sh <ga2d_snd_strm_replay> <STREAM.IRX> <capture.strm or capture.strm.zst> <out.txt>
# Exit status: the tool's (0 identical on every compared call, 1 differences, 2 bad input). The output (RESULT lines per check, the per-id table and the
# list of messages not translated) goes to <out.txt> and to the terminal.
status=0
case "$3" in
  *.zst) zstd -dc "$3" | timeout 1800 "$1" --capture /dev/stdin --module "$2" --max-diffs 30 > "$4" 2>&1 || status=$? ;;
  *)     timeout 1800 "$1" --capture "$3" --module "$2" --max-diffs 30 > "$4" 2>&1 || status=$? ;;
esac
cat "$4"
exit $status
