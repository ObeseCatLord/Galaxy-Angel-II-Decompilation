#!/bin/bash
# Standalone build of the host sound code (src/snd without the A6 host-system files that need the runtime's SndSystem) and one test program from tests/snd,
# linked to the runtime tree's software SPU2 (libga2_spu_device_core.a).   tools/snd/build_snd.sh <out-dir> <test name> [<test name> ...]
#   env: GA2_RT=<runtime worktree> (required), GA2_RT_BUILD=<its build dir> (for the device library)
# Output: <out-dir>/ga2d_snd_<test name>. Objects are cached in <out-dir>/obj (by mtime; headers: any newer header rebuilds everything), 12 jobs.
set -e
D=$(cd "$(dirname "$0")/../.." && pwd)
OUT=$1; shift
RT=${GA2_RT:?set GA2_RT to the runtime worktree}
RTB=${GA2_RT_BUILD:?set GA2_RT_BUILD to its build dir}
mkdir -p "$OUT/obj"
FLAGS="-std=c++20 -O2 -g -fno-strict-aliasing -fwrapv -ffp-contract=off -fno-fast-math -fsigned-char -Wall -I$D/include -I$RT/ps2xIOP/spu2core/include"
LIBSRCS=$(find "$D/src/snd" -name '*.cpp' ! -name 'snd_host*.cpp' ! -name 'stream_plug.cpp' | sort)
newest_header=$(find "$D/include" \( -name '*.h' -o -name '*.inc' \) -printf '%T@\n' | sort -n | tail -1)
compile() {   # src obj
  local f=$1 o=$2
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ "$(stat -c %Y.0 "$o" | cut -d. -f1)" -lt "${newest_header%.*}" ]; then
    echo "g++ $FLAGS -c $f -o $o"
  fi
}
cmds=""
for f in $LIBSRCS; do
  o=$OUT/obj/$(echo "${f#$D/src/snd/}" | tr / _ | sed 's/\.cpp$/.o/')
  c=$(compile "$f" "$o") && [ -n "$c" ] && cmds="$cmds$c"$'\n'
done
for t in "$@"; do
  f=$D/tests/snd/$t.cpp
  o=$OUT/obj/test_$t.o
  c=$(compile "$f" "$o") && [ -n "$c" ] && cmds="$cmds$c"$'\n'
done
if [ -n "$cmds" ]; then
  printf '%s' "$cmds" | xargs -P 12 -I{} sh -c '{}' || { echo "compile failed" >&2; exit 1; }
fi
LIBOBJS=$(for f in $LIBSRCS; do echo "$OUT/obj/$(echo "${f#$D/src/snd/}" | tr / _ | sed 's/\.cpp$/.o/')"; done)
for t in "$@"; do
  g++ $OUT/obj/test_$t.o $LIBOBJS "$RTB/ps2xIOP/spu2core/libga2_spu_device_core.a" -o "$OUT/ga2d_snd_$t"
  echo "built $OUT/ga2d_snd_$t"
done
