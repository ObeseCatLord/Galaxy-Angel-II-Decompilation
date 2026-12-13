#!/usr/bin/env python3
"""Generate a strict direct stock/native fixture for event-word leaf handlers.

Usage: gen_event_leaf_stock.py --disc DISC --db DB --generated GEN --thunks THUNKS --out OUT

--generated is the root of the generated disc directories (register_functions.cpp plus
FUN_*.cpp); --thunks is that disc's generated ga2gen.cpp.  The emitted include
is consumed by a translation unit that declares StockBinding and StockEvent as
in default_event_stock_proof.cpp.
"""
import argparse
import csv
import re
from pathlib import Path

DISCS = ('zettai', 'mugen-1', 'mugen-2', 'eigou-1', 'eigou-2')
SOURCE = 'common/w_event_word_leaves.cpp'
FUNCTION = re.compile(r'(?m)^int32_t\s+(\w+_C(\d{5}))\(int64_t a0, int64_t a1\)\s*\{')
REGISTRY = re.compile(r'=\s*(\w+)\s*;\s*//\s*0x([0-9a-fA-F]+)\s*$', re.M)
INSN = re.compile(r'//\s*0x([0-9a-fA-F]+):\s*0x([0-9a-fA-F]+)')


def tsv(path):
    with path.open(newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def fail(disc, message):
    raise ValueError(f'{disc}: {message}')


def macros(body, macro, disc):
    m = re.search(r'\b' + macro + r'\(([^()]*)\)', body)
    if not m:
        fail(disc, f'missing {macro} invocation')
    vals = [x.strip() for x in m.group(1).split(',')]
    if len(vals) != 5:
        fail(disc, f'{macro} does not have five disc alternatives')
    try:
        return int(vals[DISCS.index(disc)].rstrip('uU'), 0)
    except ValueError:
        fail(disc, f'non-literal {macro} alternative')


def inspect_stock(disc, entry, region, registered):
    symbol = registered[entry]
    source = (region / f'{symbol}.cpp').read_text()
    listing = [(int(pc,16),int(word,16)) for pc,word in INSN.findall(source)]
    # The generated body omits the final JR delay-slot nop on some builds.
    if listing[-1] == (entry + 28, 0):
        listing.pop()
    if [address for address, _ in listing] != list(range(entry, entry+28, 4)):
        fail(disc, f'{symbol}: unexpected instruction addresses')
    words = [value for _,value in listing]
    if (words[:4] != [0x3402ffff, 0x14a20004, 0x24020001, 0x14820002] or
            words[4] >> 16 != 0x3c02 or words[5] >> 16 != 0xac40 or words[6] != 0x03e00008):
        fail(disc, f'{symbol}: wrong event handler opcode sequence')
    result = (words[4] & 0xffff) << 16
    disp = (words[5] & 0xffff)
    word = result + (disp - 65536 if disp >= 32768 else disp)
    if word % 4 or not 4 <= word < 0x1fffffc:
        fail(disc, f'{symbol}: invalid destination')
    return symbol, word, result


def generate(db, generated, thunks, disc):
    if disc not in DISCS:
        raise ValueError(f'unknown disc {disc!r}')
    source = (db.parent / 'src' / SOURCE).read_text()
    funcs = {}
    matches = list(FUNCTION.finditer(source))
    for i, m in enumerate(matches):
        end = matches[i + 1].start() if i + 1 < len(matches) else len(source)
        funcs['C' + m.group(2)] = (m.group(1), source[m.end():end])
    if len(funcs) != 62:
        fail(disc, f'expected exactly 62 source leaves, parsed {len(funcs)}')

    clusters = {r['cluster']: r for r in tsv(db / 'clusters.tsv')}
    names = {r['cluster']: r for r in tsv(db / 'names.tsv')}
    zero_rows = {}
    for row in names.values():
        if row['src'] == SOURCE:
            if 'zero-cycles' not in row['flags'].split():
                fail(disc, f'{row["cluster"]}: production names.tsv registration lacks zero-cycles')
            zero_rows[row['cluster']] = row
    if set(zero_rows) != set(funcs):
        fail(disc, f'leaf/source mismatch; names={len(zero_rows)} source={len(funcs)}')

    generated = generated / disc
    ranges = {r['addr']:r for r in tsv(db / f'functions-{disc}.tsv')}
    entries = (generated / 'register_functions.cpp').read_text()
    registered = {int(pc, 16): symbol for symbol, pc in REGISTRY.findall(entries)}
    thunk_text = thunks.read_text()
    binding = {}
    events = []
    for cluster in sorted(funcs):
        row = zero_rows[cluster]
        name, body = funcs[cluster]
        if row['name'] != name or row['signature'] != 'i32(i64 a0, i64 a1)':
            fail(disc, f'{cluster}: source/name/signature mismatch')
        c = clusters.get(cluster)
        if c[disc] in ('', '-'):
            continue
        entry = int(c[disc], 16)
        extent = ranges[c[disc]]
        if extent['cluster'] != cluster or int(extent['end'], 16) != entry + 28:
            fail(disc, f'{cluster}: unexpected function extent')
        registration = (f'{{"{name}", {int(cluster[1:])}u, 0x{entry:08x}u, 0u, '
                        f'&::ga2::abi::callin<&{name}, 0u>,')
        if thunk_text.count(registration) != 1:
            fail(disc, f'{cluster}: missing production zero-cycle registration')
        symbol, expected_word, expected_result = inspect_stock(disc, entry, generated, registered)
        base = macros(body, 'GA2_EVENT_BASE', disc)
        disp = macros(body, 'GA2_EVENT_DISP', disc)
        if (base + disp, base) != (expected_word, expected_result):
            fail(disc, f'{cluster}: address or result differs from generated opcodes')
        alias = 'stock_event_leaf_' + symbol
        binding[entry] = (symbol, alias)
        events.append((cluster, entry, expected_word, expected_result, alias, name))

    if len(events) != (33 if disc == 'eigou-1' else 30) or len(events) != len(binding):
        fail(disc, 'unexpected number of distinct entries')
    halt = max(binding) + 28
    if halt in registered:
        fail(disc, f'halt PC collides with original registration {halt:#x}')
    minimum = min(binding)
    size = (halt - minimum) // 4 + 1
    out = []
    for symbol, alias in sorted(set(binding.values())):
        out.append(f'#define {symbol} {alias}')
    for symbol, alias in sorted(set(binding.values())):
        out.append(f'#include "{symbol}.cpp"')
    for symbol, alias in reversed(sorted(set(binding.values()))):
        out.append(f'#undef {symbol}')
    out += [f'#define STOCK_EVENT_TABLE_BASE 0x{minimum:x}u',
            f'#define STOCK_EVENT_TABLE_SIZE {size}u', 'GA2_BEGIN_DISC_NS',
            f'constexpr uint32_t kHalt = 0x{halt:x}u;', 'constexpr StockBinding kBindings[] = {']
    out.extend(f'    {{0x{pc:x}u, &{alias}}},' for pc, (symbol, alias) in sorted(binding.items()))
    out += ['};', 'constexpr StockEvent kEvents[] = {']
    out.extend(f'    {{"{cluster}", 0x{pc:x}u, 0x{word:x}u, 0x{result:x}u, '
               f'&{alias}, &::ga2::abi::callin<&{name}, 0u>}},'
               for cluster, pc, word, result, alias, name in events)
    out += ['};', 'GA2_END_DISC_NS', '']
    return '\n'.join(out)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--disc', required=True, choices=DISCS)
    p.add_argument('--db', required=True, type=Path)
    p.add_argument('--generated', required=True, type=Path)
    p.add_argument('--thunks', required=True, type=Path)
    p.add_argument('--out', required=True, type=Path)
    a = p.parse_args()
    data = generate(a.db, a.generated, a.thunks, a.disc)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    tmp = a.out.with_suffix(a.out.suffix + '.tmp')
    tmp.write_text(data)
    tmp.replace(a.out)


if __name__ == '__main__':
    main()
