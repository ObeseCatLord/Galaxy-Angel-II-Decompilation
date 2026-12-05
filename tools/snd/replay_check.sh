#!/bin/bash
# A2/A3a check: replay a recorded (or synthetic) SCREAM RPC stream through the real SCREAM.IRX in the reference harness (with --bank-log and
# --state-log), then run the same stream through the host driver and compare call by call (ga2d_snd_replay), and finally compare the two event logs'
# R lines (sid, fno, hash of the send, hash of the reply) outside the loader's.
#
#   tools/snd/replay_check.sh <ga2_snd_harness> <MODULES dir> <stream.sndrpc> <out dir> <ga2d_snd_replay> [harness options...]
#
# The harness runs with no display and no audio device (the IOP emulator alone). Everything goes to <out dir>: events.log, libsd-data.bin, pcm.s16le,
# summary.txt, banks.bin, state.bin (the harness), replay.txt (the comparison's output), oracle.R and host.R (the R lines compared: sid, fno, send hash, reply
# hash) and host/ (the host's events.log, banks.bin, summary.txt). Also compares the number of "SCREAM Error" lines of the whole run (the harness's scream_errors
# against the host's error count). Exit status: the comparison's (1 when the R-line files or the error counts differ).
set -e
H=$1; M=$2; S=$3; W=$4; C=$5
shift 5
mkdir -p "$W/host"
timeout 1800 "$H" --modules "$M" --stream "$S" --out "$W" --bank-log --state-log "$@" > "$W/harness.log" 2>&1
status=0
"$C" --stream "$S" --events "$W/events.log" --libsd-data "$W/libsd-data.bin" --banks "$W/banks.bin" --state "$W/state.bin" --out "$W/host" > "$W/replay.txt" || status=$?
cat "$W/replay.txt"
# the loader's replies are bank pointers (IOP addresses in one, arena addresses in the other): left out
grep '^R ' "$W/events.log" | awk '$5 != "123457" { print $5, $6, $7, $8 }' > "$W/oracle.R"
grep '^R ' "$W/host/events.log" | awk '$5 != "123457" { print $5, $6, $7, $8 }' > "$W/host.R"
if cmp -s "$W/oracle.R" "$W/host.R"; then
    echo "event logs: $(wc -l < "$W/oracle.R") R lines (sid, fno, send hash, reply hash) identical"
else
    echo "event logs: R lines differ (see $W/oracle.R and $W/host.R)"
    status=1
fi
oracleErrors=$(awk '$1 == "scream_errors" { print $2 }' "$W/summary.txt")
hostErrors=$(awk '/^host errors reported:/ { print $4 }' "$W/replay.txt")
if [ "$oracleErrors" = "$hostErrors" ]; then
    echo "driver errors: $hostErrors lines on both sides"
else
    echo "driver errors: the real driver $oracleErrors, host $hostErrors"
    status=1
fi
exit $status
