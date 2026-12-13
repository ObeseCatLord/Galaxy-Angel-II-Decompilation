"""Bind original geometry entries, their callees and all registered continuations."""
import argparse
import csv
import re
from pathlib import Path

TARGETS = ('C01767', 'C02337', 'C02338')
DEPENDENCIES = ('C01771', 'C01772', 'C01738')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ('db', 'generated', 'thunks', 'out'):
        parser.add_argument('--' + flag, required=True, type=Path)
    parser.add_argument('--disc', required=True)
    args = parser.parse_args()
    region = args.generated / args.disc
    with (args.db / f'functions-{args.disc}.tsv').open(newline='') as f:
        rows = [r for r in csv.DictReader(f, delimiter='\t') if r['cluster'] in TARGETS + DEPENDENCIES]
    spans = {r['cluster']: (int(r['addr'], 16), int(r['end'], 16)) for r in rows}
    if len(rows) != len(spans) or set(spans) != set(TARGETS + DEPENDENCIES):
        raise ValueError(f'{args.disc}: incomplete or ambiguous geometry inventory')
    registry = (region / 'register_functions.cpp').read_text()
    table = {int(pc, 16): sym for sym, pc in re.findall(r'= (\w+); // 0x([\da-fA-F]+)\s*$', registry, re.M)
             if any(a <= int(pc, 16) < b for a,b in spans.values())}
    for cluster, (start, _) in spans.items():
        if start not in table:
            raise ValueError(f'{args.disc}: missing {cluster}')
    symbols = sorted(set(table.values()))
    for sym in symbols:
        body = (region / (sym + '.cpp')).read_text()
        calls = {int(x, 16) for x in re.findall(r'dispatchGuestBranch\(rdram, ctx, 0x([0-9a-fA-F]+)u', body)}
        if calls - table.keys() or re.search(r'// 0x\w+: 0x\w+\s+(?:jalr|syscall)\b', body):
            raise ValueError(f'{args.disc}: unbound transfer in {sym}: {calls - table.keys()}')
    lines = [f'#define {s} geometry_stock_{s}' for s in symbols]
    lines.extend(f'#include "{s}.cpp"' for s in symbols)
    lines.extend(f'#undef {s}' for s in symbols)
    lines += ['GA2_BEGIN_DISC_NS',
              'struct Binding { uint32_t pc; PS2Runtime::RecompiledFunction fn; };',
              'constexpr Binding kBindings[] = {']
    lines.extend(f'    {{0x{pc:x}u, &geometry_stock_{sym}}},' for pc, sym in sorted(table.items()))
    lines += ['};', 'struct GeometryEntry { const char *cluster; uint32_t pc; PS2Runtime::RecompiledFunction native; };',
              'constexpr GeometryEntry kGeometry[] = {']
    thunks = args.thunks.read_text()
    for cluster in TARGETS:
        pc = spans[cluster][0]
        thunk, = re.findall(rf'\{{"[^"]+_{cluster}", {int(cluster[1:])}u, 0x0*{pc:x}u, \d+u, '
                            rf'(&::ga2::abi::callin<&\w+_{cluster}, \d+u>)', thunks)
        lines.append(f'    {{"{cluster}", 0x{pc:x}u, {thunk}}},')
    lines += ['};', 'GA2_END_DISC_NS', '']
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text('\n'.join(lines))


if __name__ == '__main__':
    main()
