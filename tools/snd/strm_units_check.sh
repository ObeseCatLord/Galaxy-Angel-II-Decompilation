#!/bin/bash
# A5b check: replay a MultiStream unit capture (GA2_STRM_CAPTURE_UNITS=1: the streamer thread's passes, the CD and SPU callbacks, the RPC calls) through the host engine and compare it
# with what the real STREAM.IRX did.
#   tools/snd/strm_units_check.sh <ga2d_snd_strm_units_replay> <STREAM.IRX> <disc image.iso> <capture.strm or capture.strm.zst> <out.txt>
# Exit status: the tool's (0 identical on every compared unit, 1 differences, 2 bad input). The output (RESULT lines per check, the differences) goes to <out.txt> and to the terminal.
status=0
case "$4" in
  *.zst) zstd -dc --long=27 "$4" > "$5.strm.tmp" && timeout 3600 "$1" --capture "$5.strm.tmp" --module "$2" --disc "$3" --max-diffs 40 > "$5" 2>&1 || status=$?; rm -f "$5.strm.tmp" ;;
  *)     timeout 3600 "$1" --capture "$4" --module "$2" --disc "$3" --max-diffs 40 > "$5" 2>&1 || status=$? ;;
esac
cat "$5"
exit $status
