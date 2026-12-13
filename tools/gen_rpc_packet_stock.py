"""Bind both RPC packet allocators and the wrapper's registered continuation."""
import argparse
import csv
import re
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('db', 'generated', 'out'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--disc', required=True)
    args = parser.parse_args()
    region = args.generated / args.disc
    with (args.db / 'clusters.tsv').open() as stream:
        rows = {row['cluster']: row[args.disc] for row in csv.DictReader(stream, delimiter='\t')}
    leaf, caller = (int(rows[key], 16) for key in ('C05865', 'C05866'))
    entries = (leaf, caller, caller + 0x24)
    registry = {int(pc, 16): body for body, pc in
                re.findall(r'= (\w+); // 0x([a-f0-9]+)\s*$', (region/'register_functions.cpp').read_text(), re.M)}
    bodies = {registry[entry]: 'stock_rpc_' + registry[entry] for entry in entries}
    caller_source = (region / (registry[caller] + '.cpp')).read_text()
    match = re.search(rf'// 0x{caller + 0x1c:x}: 0x([0-9a-f]+)\s+jal\b', caller_source)
    if not match or (int(match[1], 16) & 0x3ffffff) << 2 != leaf:
        raise ValueError(f'{args.disc}: unexpected packet allocator JAL')
    out = [f'#define {symbol} {alias}' for symbol, alias in bodies.items()]
    out += [f'#include "{symbol}.cpp"' for symbol in bodies]
    out += [f'#undef {symbol}' for symbol in bodies]
    out += ['GA2_BEGIN_DISC_NS', 'constexpr StockBinding kRpcPacketBindings[] = {']
    out += [f'    {{0x{pc:x}u, &{bodies[registry[pc]]}}},' for pc in entries]
    out += ['};', 'GA2_END_DISC_NS', '']
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text('\n'.join(out))


if __name__ == '__main__':
    main()
