#!/usr/bin/env python3
"""Bind 13 native event wrappers to their physical generated stock call paths."""
import argparse
import csv
from pathlib import Path
import re

REGISTRY = re.compile(r'= (\w+); // 0x([a-f0-9]+)\s*$', re.M)
INSTRUCTIONS = re.compile(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)')
DIRECT_REF = re.compile(r'\b((?:FUN|entry)_[A-Za-z0-9_]+)\s*\(')
WRAPPER = (0x27BDFFF0, 0x24040001, 0xFFBF0000, None, 0x3405FFFF, 0xDFBF0000, 0x03E00008, 0x27BD0010)
LEAF_PREFIX = (0x3402FFFF, 0x14A20004, 0x24020001, 0x14820002)


def rows(path):
    with path.open(newline='') as stream:
        return list(csv.DictReader(stream, delimiter='\t'))


def s32(value):
    value &= 0xFFFFFFFF
    return value - 0x100000000 if value & 0x80000000 else value


def generate(db, generated, disc):
    region = generated / disc
    clusters = {row['cluster']: row for row in rows(db/'clusters.tsv')}
    names = {row['cluster']: row for row in rows(db/'names.tsv')}
    functions = {row['cluster']: row for row in rows(db/f'functions-{disc}.tsv')}
    by_addr = {int(row['addr'], 16): row for row in functions.values()}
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
            raise ValueError(f'{disc}: missing generated stock binding for {pc:#x}')
        bindings[pc] = symbol
        return {int(address, 16): int(word, 16) for address, word in INSTRUCTIONS.findall(source(symbol))}

    for row in rows(db/'wave/special-event-wrapper-proof.tsv'):
        cluster = row['wrapper']
        native = names.get(cluster)
        if not native or native['signature'] != 'i32()' or not native['src'] or 'selftimed' not in native['flags']:
            raise ValueError(f'{disc} {cluster}: native signature/source/charge declaration is not the audited wrapper')
        entry_text = clusters[cluster][disc]
        if entry_text in ('', '-'):
            continue
        entry = int(entry_text, 16)
        caller = functions[cluster]
        if int(caller['size']) != 32 or int(caller['instrs']) != 8:
            raise ValueError(f'{disc} {cluster}: raw-ELF table is not the 32-byte eight-word wrapper')
        call_addrs = caller['callees'].split(';')
        if len(call_addrs) != 1:
            raise ValueError(f'{disc} {cluster}: expected one direct JAL target, got {caller["callees"]!r}')
        target = int(call_addrs[0], 16)
        callee_row = by_addr.get(target)
        if not callee_row:
            raise ValueError(f'{disc} {cluster}: raw-ELF target {target:#x} has no function row')
        callee = callee_row['cluster']
        leaf_native = names.get(callee)
        if not leaf_native or not leaf_native['src'] or not leaf_native['signature'].startswith('i32('):
            raise ValueError(f'{disc} {cluster}: target {callee} is not an implemented i32 callee')

        wrapper_words = instructions(entry)
        words = tuple(wrapper_words.get(entry + i*4, 0) for i in range(8))
        call_target = ((entry + 0x10) & 0xF0000000) | ((words[3] & 0x03FFFFFF) << 2)
        if (words[3] >> 26 != 3 or call_target != target or
                any(word != exact for word, exact in zip(words, WRAPPER) if exact is not None)):
            raise ValueError(f'{disc} {cluster}: generated JAL/frame/delay-slot/JR words do not match the wrapper')
        continuation = entry + 0x14
        if continuation not in registered:
            raise ValueError(f'{disc} {cluster}: missing stock continuation at {continuation:#x}')
        bindings[continuation] = registered[continuation]

        leaf_words_map = instructions(target)
        leaf_words = tuple(leaf_words_map.get(target + i*4, 0) for i in range(8))
        addresses = sorted(pc for pc in leaf_words_map if target <= pc < target + 0x20)
        if addresses != [target + i*4 for i in range(7)]:
            raise ValueError(f'{disc} {callee}: leaf is not the audited seven-instruction branch-delay sequence')
        if (leaf_words[:4] != LEAF_PREFIX or leaf_words[4] >> 16 != 0x3C02 or
                leaf_words[5] >> 16 != 0xAC40 or leaf_words[6:] != (0x03E00008, 0)):
            raise ValueError(f'{disc} {callee}: audited i32 word-clear leaf opcode sequence differs')
        result = s32((leaf_words[4] & 0xFFFF) << 16)
        displacement = leaf_words[5] & 0xFFFF
        if displacement & 0x8000:
            displacement -= 0x10000
        address = (result + displacement) & 0xFFFFFFFF
        if address % 4 or address + 4 > 0x02000000:
            raise ValueError(f'{disc} {callee}: stock word store {address:#x} is not aligned main RAM')
        cases.append((cluster, entry, target, continuation, address, result,
                      registered[entry], registered[target]))

    if not cases:
        raise ValueError(f'{disc}: no special event stock cases')
    closure = set(bindings.values())
    pending = list(closure)
    while pending:
        for dependency in set(DIRECT_REF.findall(source(pending.pop()))) - closure:
            closure.add(dependency)
            pending.append(dependency)
    aliases = {symbol: 'stock_special_event_' + symbol for symbol in sorted(closure)}
    halt = max(bindings) + 4
    minimum = min(bindings)
    output = [f'#define {symbol} {alias}' for symbol, alias in aliases.items()]
    output.extend(f'#include "{symbol}.cpp"' for symbol in aliases)
    output.extend(f'#undef {symbol}' for symbol in reversed(aliases))
    output.extend([f'#define STOCK_SPECIAL_EVENT_TABLE_BASE 0x{minimum:x}u',
                   f'#define STOCK_SPECIAL_EVENT_TABLE_SIZE {(halt-minimum)//4+1}u',
                   'GA2_BEGIN_DISC_NS', f'constexpr uint32_t kSpecialEventHalt = 0x{halt:x}u;',
                   'struct SpecialEventStockBinding { uint32_t pc; PS2Runtime::RecompiledFunction body; };',
                   'struct SpecialEventStockCase { const char *cluster; uint32_t pc; uint32_t callee; uint32_t continuation; uint32_t word; uint32_t result; PS2Runtime::RecompiledFunction stock; PS2Runtime::RecompiledFunction native; };',
                   'constexpr SpecialEventStockBinding kSpecialEventBindings[] = {'])
    output.extend(f'    {{0x{pc:x}u, &{aliases[symbol]}}},' for pc, symbol in sorted(bindings.items()))
    output.extend(['};', 'constexpr SpecialEventStockCase kSpecialEventCases[] = {'])
    for cluster, entry, target, continuation, address, result, wrapper_symbol, _callee_symbol in cases:
        cpp_name = names[cluster]['name'].replace('::', '_')
        output.append(f'    {{"{cluster}", 0x{entry:x}u, 0x{target:x}u, 0x{continuation:x}u, 0x{address:x}u, 0x{result & 0xFFFFFFFF:x}u,')
        output.append(f'     &{aliases[wrapper_symbol]}, &::ga2::abi::callin<&{cpp_name}, 0u>}},')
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
