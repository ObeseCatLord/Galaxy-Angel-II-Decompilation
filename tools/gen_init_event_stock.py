#!/usr/bin/env python3
"""Bind the registered event wrappers and their callees and check the fixed instruction shapes."""
import argparse
import csv
from pathlib import Path
import re

REGISTRY = re.compile(r'= (\w+); // 0x([a-f0-9]+)\s*$', re.M)
INSTRUCTIONS = re.compile(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)')
DIRECT_REF = re.compile(r'\b((?:FUN|entry)_[A-Za-z0-9_]+)\s*\(')
WRAPPER = (0x27BDFFF0, 0x24040001, 0xFFBF0000, None, 0x3405FFFF, 0xDFBF0000, 0x03E00008, 0x27BD0010)


def rows(path):
    with path.open(newline='') as stream:
        return list(csv.DictReader(stream, delimiter='\t'))


def generate(db, generated, disc):
    region = generated / disc
    clusters = {row['cluster']: row for row in rows(db/'clusters.tsv')}
    names = {row['cluster']: row['name'] for row in rows(db/'names.tsv')}
    registered = {int(pc, 16): symbol for symbol, pc in REGISTRY.findall((region/'register_functions.cpp').read_text())}
    files = {}
    bindings = {}
    cases = []

    def source(symbol):
        if symbol not in files:
            files[symbol] = (region/f'{symbol}.cpp').read_text()
        return files[symbol]

    def instructions(pc):
        symbol = registered.get(pc)
        if not symbol:
            raise ValueError(f'{disc}: missing stock binding for {pc:#x}')
        bindings[pc] = symbol
        return {int(address, 16): int(word, 16) for address, word in INSTRUCTIONS.findall(source(symbol))}

    for pair in rows(db/'wave/init-event-wrappers.tsv'):
        cluster, callee = pair['wrapper'], pair['callee']
        anchor = clusters[cluster][disc]
        if anchor in ('', '-'):
            continue
        entry = int(anchor, 16)
        target = int(clusters[callee][disc], 16)
        wrapper = instructions(entry)
        words = tuple(wrapper.get(entry + i*4, 0) for i in range(8))
        call_target = ((entry + 0x10) & 0xf0000000) | ((words[3] & 0x03ffffff) << 2)
        if (words[3] >> 26 != 3 or call_target != target or
                any(word != exact for word, exact in zip(words, WRAPPER) if exact is not None)):
            raise ValueError(f'{disc} {cluster}: wrapper instructions or call target changed')
        continuation = entry + 0x14
        if continuation not in registered:
            raise ValueError(f'{disc} {cluster}: missing continuation at {continuation:#x}')
        bindings[continuation] = registered[continuation]
        leaf = instructions(target)
        def at(offset):
            return leaf[target + offset]

        def data(hi, lo):
            upper, lower = at(hi), at(lo)
            if upper >> 16 != 0x3c02 or lower >> 16 not in (0xac40, 0x2442):
                raise ValueError(f'{disc} {callee}: invalid LUI and signed low pair')
            return ((upper & 0xffff) << 16) + ((lower & 0xffff) ^ 0x8000) - 0x8000

        if at(0) != 0x3402ffff or at(4) >> 16 != 0x14a2:
            raise ValueError(f'{disc} {callee}: invalid event predicate')
        if callee in ('C01257', 'C01685'):
            if at(8) != 0x24030001 or at(0xc) >> 16 != 0x1483 or at(0x18) >> 16 != 0xac40:
                raise ValueError(f'{disc} {callee}: invalid block predicate')
            address = data(0x10, 0x18)
            if callee == 'C01257':
                result = data(0x30, 0x34)
            else:
                result = data(0x38, 0x40)
        elif callee == 'C02028':
            if at(8) != 0x24020001 or at(0xc) != 0x14820003 or at(0xe8) >> 16 != 0x3c02:
                raise ValueError(f'{disc} {callee}: invalid float setup')
            address = data(0x14, 0x18)
            result = (at(0xe8) & 0xffff) << 16
        else:
            words = tuple(at(i*4) for i in range(7))
            if (words[:4] != (0x3402ffff, 0x14a20004, 0x24020001, 0x14820002) or
                    words[5] >> 16 != 0xac40 or words[6] != 0x03e00008):
                raise ValueError(f'{disc} {callee}: stock leaf instructions differ')
            result = (words[4] & 0xffff) << 16
            address = data(0x10, 0x14)
        if address % 4 or not 4 <= address <= 0x1fffff8:
            raise ValueError(f'{disc} {callee}: invalid RAM word')
        cases.append((cluster, entry, address, result))

    if len(cases) != 21 or len({c[1] for c in cases}) != 21:
        raise ValueError(f'{disc}: expected 21 unique event initializers')
    closure = set(bindings.values())
    pending = list(closure)
    while pending:
        for dependency in set(DIRECT_REF.findall(source(pending.pop()))) - closure:
            closure.add(dependency)
            pending.append(dependency)
    aliases = {symbol: 'stock_init_event_' + symbol for symbol in sorted(closure)}
    halt = max(bindings) + 4
    while halt in registered:
        halt += 4
    minimum = min(bindings)
    output = [f'#define {symbol} {alias}' for symbol, alias in aliases.items()]
    output.extend(f'#include "{symbol}.cpp"' for symbol in aliases)
    output.extend(f'#undef {symbol}' for symbol in reversed(aliases))
    output.extend([f'#define STOCK_EVENT_TABLE_BASE 0x{minimum:x}u',
                   f'#define STOCK_EVENT_TABLE_SIZE {(halt-minimum)//4+1}u',
                   'GA2_BEGIN_DISC_NS', f'constexpr uint32_t kHalt = 0x{halt:x}u;',
                   'constexpr StockBinding kBindings[] = {'])
    output.extend(f'    {{0x{pc:x}u, &{aliases[symbol]}}},' for pc, symbol in sorted(bindings.items()))
    output.extend(['};', 'constexpr StockEvent kEvents[] = {'])
    for cluster, entry, address, result in cases:
        output.append(f'    {{"{cluster}", 0x{entry:x}u, 0x{address:x}u, 0x{result:x}u,'
                      f' &{aliases[bindings[entry]]}, &::ga2::abi::callin<&{names[cluster]}, 0u>}},')
    output.extend(['};', 'GA2_END_DISC_NS', ''])
    return '\n'.join(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--db', required=True, type=Path)
    parser.add_argument('--generated', required=True, type=Path)
    parser.add_argument('--disc', required=True)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    output = generate(args.db, args.generated, args.disc)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if not args.out.exists() or args.out.read_text() != output:
        temporary = args.out.with_suffix('.tmp')
        temporary.write_text(output)
        temporary.replace(args.out)


if __name__ == '__main__':
    main()
