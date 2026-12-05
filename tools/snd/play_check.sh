#!/bin/bash
# usage: play_check.sh <ga2d_snd_play> <stream.sndrpc> <work dir> [runs, default 3]
# Runs the offline host player N times (separate processes) on one stream and compares the SHA-256 of pcm.wav and events.log. Exit 0: identical.
set -e
P=$1; S=$2; W=$3; N=${4:-3}
mkdir -p "$W"
for i in $(seq 1 "$N"); do
    rm -rf "$W/run$i"
    GA2_GS=cpu timeout 1800 "$P" --stream "$S" --out "$W/run$i" --log > "$W/run$i.out" 2>&1
done
status=0
for f in pcm.wav events.log; do
    ref=$(sha256sum "$W/run1/$f" | cut -d' ' -f1)
    for i in $(seq 2 "$N"); do
        got=$(sha256sum "$W/run$i/$f" | cut -d' ' -f1)
        [ "$ref" != "$got" ] && { echo "DIFFERS: $f run1 vs run$i"; status=1; }
    done
    echo "$f $ref"
done
[ $status = 0 ] && echo "identical over $N runs"
exit $status
