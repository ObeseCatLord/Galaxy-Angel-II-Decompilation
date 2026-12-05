#!/bin/bash
# Standalone build of the MultiStream host code and its replay tools without the runtime tree (no CMake, no SPU device): the stream sources, the IOP arena and one test
# program.   tools/snd/build_strm_replay.sh <out-dir> [replay|replay5b|tests]    -> <out-dir>/ga2d_snd_strm_<what>
# Flags as the project's (cmake/attach.cmake): C++20, -fno-strict-aliasing -fwrapv -ffp-contract=off. Objects are cached in <out-dir>/obj (make-style by mtime), 8 jobs.
set -e
D=$(cd "$(dirname "$0")/../.." && pwd)
OUT=$1; WHAT=${2:-replay5b}
mkdir -p "$OUT/obj"
FLAGS="-std=c++20 -O1 -g -fno-strict-aliasing -fwrapv -ffp-contract=off -Wall -I$D/include"
case $WHAT in
  replay) MAIN=$D/tests/snd/strm_replay.cpp ;;
  replay5b) MAIN=$D/tests/snd/strm_units_replay.cpp ;;
  tests) MAIN=$D/tests/snd/strm_tests.cpp ;;
  enginetests) MAIN=$D/tests/snd/strm_engine_tests.cpp ;;
esac
SRCS="$D/src/snd/scream/iop_arena.cpp $(ls $D/src/snd/stream/*.cpp)"
OBJS=""
pids=""
for f in $SRCS $MAIN; do
  o=$OUT/obj/$(basename "$f" .cpp).o
  OBJS="$OBJS $o"
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ -n "$(find "$D/include" -newer "$o" -name '*.h' -print -quit)" ] || [ -n "$(find "$D/include" -newer "$o" -name '*.inc' -print -quit)" ]; then
    g++ $FLAGS -c "$f" -o "$o" &
    pids="$pids $!"
    while [ "$(jobs -rp | wc -l)" -ge 8 ]; do wait -n || true; done
  fi
done
fail=0
for p in $pids; do wait $p || fail=1; done
[ $fail = 0 ] || { echo "compile failed" >&2; exit 1; }
g++ $OBJS -o "$OUT/ga2d_snd_strm_$WHAT"
echo "built $OUT/ga2d_snd_strm_$WHAT"
