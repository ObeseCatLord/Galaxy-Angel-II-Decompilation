#!/bin/bash
# usage: determinism.sh <ga2_snd_harness> <modules dir> <stream.sndrpc> <work dir> [runs, default 3]
# Runs the harness N times (separate processes: the SPU2 device is process-global) on one stream and compares the
# SHA-256 of events.log, pcm.s16le, libsd-data.bin and summary.txt. Exit 0: all runs identical.
set -e
H=$1; M=$2; S=$3; W=$4; N=${5:-3}
mkdir -p "$W"
for i in $(seq 1 "$N"); do
    rm -rf "$W/run$i"; mkdir -p "$W/run$i"
    timeout 1800 "$H" --modules "$M" --stream "$S" --out "$W/run$i" > "$W/run$i.log" 2>&1
done
status=0
for f in events.log pcm.s16le libsd-data.bin summary.txt; do
    ref=$(sha256sum "$W/run1/$f" | cut -d' ' -f1)
    for i in $(seq 2 "$N"); do
        got=$(sha256sum "$W/run$i/$f" | cut -d' ' -f1)
        if [ "$ref" != "$got" ]; then echo "DIFFERS: $f run1 vs run$i"; status=1; fi
    done
    echo "$f $ref"
done
[ $status = 0 ] && echo "identical over $N runs"
exit $status
