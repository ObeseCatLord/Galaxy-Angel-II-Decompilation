#!/bin/bash
# A3b check: run a recorded (or synthetic) SCREAM RPC stream through the real SCREAM.IRX in the reference harness with the full trace (--bank-log, --state-log,
# --a4b-trace, --a3b-regions), then through the host driver with its own sound engine (ga2d_snd_replay --a4b ... --a3b ...), and print the comparison
# (docs/snd/EVENTLOG.md sections 8 and 9). Exit status: the comparison's.
#
#   tools/snd/a3b_check.sh <ga2_snd_harness> <MODULES dir> <stream.sndrpc> <out dir> <ga2d_snd_replay> [harness options...]
#
# The harness runs with no display and no audio device (the IOP emulator alone). Outputs in <out dir>: the harness's files (events.log, a4b.trace, a4b-state.bin,
# a3b-regions.bin, banks.bin, state.bin ...), replay.txt and host/. pcm.s16le is not needed by the comparison: delete it to save disk.
set -e
H=$1; M=$2; S=$3; W=$4; C=$5
shift 5
mkdir -p "$W/host"
timeout 3000 "$H" --modules "$M" --stream "$S" --out "$W" --bank-log --state-log --a4b-trace --a3b-regions "$@" > "$W/harness.log" 2>&1
status=0
"$C" --stream "$S" --events "$W/events.log" --libsd-data "$W/libsd-data.bin" --banks "$W/banks.bin" --state "$W/state.bin" \
     --a4b "$W/a4b.trace" --a4b-state "$W/a4b-state.bin" --a3b "$W/a3b-regions.bin" --out "$W/host" > "$W/replay.txt" || status=$?
cat "$W/replay.txt"
exit $status
