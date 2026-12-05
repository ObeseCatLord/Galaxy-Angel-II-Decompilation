#!/usr/bin/env python3
"""Marks the lines of src/snd/stream/*.cpp that the recorded runs never executed (task A5a, conventions rule 4).

    clang++ -fprofile-instr-generate -fcoverage-mapping ... tests/snd/strm_replay.cpp src/snd/stream/*.cpp src/snd/scream/iop_arena.cpp -o replay
    LLVM_PROFILE_FILE=a.profraw ./replay --capture ... ; llvm-profdata merge -o all.profdata *.profraw
    llvm-cov show ./replay -instr-profile=all.profdata src/snd/stream/*.cpp -show-line-counts > show.txt
    python3 -I tools/snd/mark_unverified.py show.txt src/snd/stream [--write]

Without --write only the report is printed. A marker `// UNVERIFIED: not executed by the recorded runs` is appended to the first line of every run of
unexecuted code lines (blank lines, braces and comments do not count); a line that already has a marker is left alone. Also writes the per-file counts."""
import re
import sys
from collections import defaultdict

show, directory = sys.argv[1], sys.argv[2]
write = '--write' in sys.argv
cur = None
zero = defaultdict(set)
code = {}
for line in open(show, errors='replace'):
    m = re.match(r'^(/.*\.cpp):$', line.rstrip('\n'))
    if m:
        cur = m.group(1)
        continue
    m = re.match(r'^\s*(\d+)\|\s*([0-9.]+[kMG]?)?\|(.*)$', line.rstrip('\n'))
    if m and cur:
        n, cnt, text = int(m.group(1)), m.group(2), m.group(3)
        code[(cur, n)] = text
        if cnt == '0':
            zero[cur].add(n)
total = 0
MARK = __import__('os').environ.get('MARK_TEXT', ' // UNVERIFIED: not executed by the recorded runs')
for f, lines in sorted(zero.items()):
    src = open(f).read().split('\n')
    marks = []
    prev = None
    for n in sorted(lines):
        t = src[n - 1].strip()
        if not t or t in ('{', '}', '};', 'else', '{}') or t.startswith('//') or t.startswith('#define') or t.startswith('case ') and t.endswith(':') and False:
            continue
        if prev is None or n != prev + 1:
            marks.append(n)
        prev = n
    for n in marks:
        if 'UNVERIFIED' in src[n - 1]:
            continue
        total += 1
        if write:
            src[n - 1] = src[n - 1].rstrip() + MARK
    print('%-12s %4d unexecuted lines, %3d runs marked' % (f.split('/')[-1], len(lines), len(marks)))
    if write:
        open(f, 'w').write('\n'.join(src))
print('markers added:', total if write else 0)
