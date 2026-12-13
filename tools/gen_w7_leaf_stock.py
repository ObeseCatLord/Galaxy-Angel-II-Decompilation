"""Bind Wave 7 leaves that the initial Zettai gameplay scenario did not sample."""
import argparse
import csv
import re
from pathlib import Path


WORD_INSERTS = ()
CLUSTERS = ('C05679', 'C05680', 'C05681', 'C05682', 'C05508', 'C06055', 'C06056', 'C05688')
DEPENDENCIES = ()
ABSENT = {}
CALLS = {
    'C05679': ((0x104, 'C06056'), (0x118, 'C06055'), (0x168, 'C05508')),
    'C05681': ((0x100, 'C06055'), (0x114, 'C06056'), (0x168, 'C05508')),
}
INLINE_SELF_CALLS = {}
TAILS = {'C05680': (0x24, 'C05679'), 'C05682': (0x24, 'C05681')}
LOOP_RESUMES = {'C05679': (0x48, 0x130), 'C05681': (0x48, 0x130), 'C05688': (0x48, 0x90)}

def scheduler_resumes(source):
    switch = re.search(r'switch\s*\(ctx->pc\)\s*\{([^}]+)\}', source)
    return {int(address, 16) for address in
            re.findall(r'case\s+0x([\da-f]+)u\s*:', switch[1], re.I)} if switch else set()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ('db', 'generated', 'thunks', 'out'):
        parser.add_argument('--' + option, required=True, type=Path)
    parser.add_argument('--disc', required=True)
    args = parser.parse_args()
    call_sites = CALLS.copy()
    loop_resumes = LOOP_RESUMES.copy()
    with (args.db / 'clusters.tsv').open() as stream:
        addresses = {row['cluster']: row[args.disc] for row in csv.DictReader(stream, delimiter='\t')
                     if row['cluster'] in (*CLUSTERS, *DEPENDENCIES)}
    with (args.db / 'names.tsv').open() as stream:
        signatures = {row['cluster']: row['signature'] for row in csv.DictReader(stream, delimiter='\t')
                      if row['cluster'] in CLUSTERS and row['src']}
    region = args.generated / args.disc
    registry = {int(pc, 16): name for name, pc in
                re.findall(r'= (\w+); // 0x([\da-f]+)\s*$', (region / 'register_functions.cpp').read_text(), re.M)}
    thunks = args.thunks.read_text()
    includes = []
    entries = []
    continuations = []
    transfers = re.compile(r'^\s*// 0x([\da-f]+): 0x[\da-f]+\s+(jalr?|syscall)\b', re.M)
    for cluster in DEPENDENCIES:
        pc = int(addresses[cluster], 16)
        symbol = registry[pc]
        source = (region / f'{symbol}.cpp').read_text()
        if transfers.search(source):
            raise ValueError(f'{args.disc} {cluster}: stock dependency is no longer a leaf')
        alias = 'w7_leaf_stock_' + symbol
        includes.extend((f'#define {symbol} {alias}', f'#include "{symbol}.cpp"', f'#undef {symbol}'))
        continuations.append(f'    {{0x{pc:x}u, &{alias}}},')
        if cluster in LOOP_RESUMES:
            resumes = scheduler_resumes(source)
            wanted = {pc + offset for offset in LOOP_RESUMES[cluster]}
            if not wanted <= resumes:
                raise ValueError(f'{args.disc} {cluster}: stock dependency continuation changed')
            continuations.extend(f'    {{0x{address:x}u, &{alias}}},' for address in sorted(wanted))
    insert_template = None
    for cluster in CLUSTERS:
        if addresses[cluster] == '-' and args.disc in ABSENT.get(cluster, ()):
            continue
        pc = int(addresses[cluster], 16)
        symbol = registry[pc]
        source = (region / (symbol + '.cpp')).read_text()
        entry = re.search(r'// Address: 0x([\da-f]+) - 0x([\da-f]+)', source)
        if not entry or int(entry[1], 16) != pc:
            raise ValueError(f'{args.disc} {cluster}: expected its own stock entry')
        label_slot = 0
        if cluster in WORD_INSERTS:
            words = {int(address, 16) - pc: int(word, 16) for address, word in
                     re.findall(r'^\s*// 0x([\da-f]+): 0x([\da-f]+)\s', source, re.M)}
            metadata = {0x8c: 0x3c020000, 0x94: 0x8c470000, 0x9c: 0x3c080000,
                        0xa8: 0x25080000, 0x128: 0x3c060000, 0x130: 0x24c60000}
            if len(words) != 92 or any(words.get(offset, 0) & 0xffff0000 != opcode
                                       for offset, opcode in metadata.items()):
                raise ValueError(f'{args.disc} {cluster}: insertion metadata instructions changed')
            body = {offset: word for offset, word in words.items() if offset not in metadata}
            if insert_template is None:
                insert_template = body
            elif body != insert_template:
                raise ValueError(f'{args.disc} {cluster}: insertion body differs from {WORD_INSERTS[0]}')
            label_low = words[0x94] & 0xffff
            label_slot = ((words[0x8c] & 0xffff) << 16) + label_low - (0x10000 if label_low >= 0x8000 else 0)
        calls = [(int(site, 16) - pc, opcode) for site, opcode in transfers.findall(source)]
        inline_sites = INLINE_SELF_CALLS.get(cluster, ())
        for offset in inline_sites:
            block = re.search(rf'// 0x{pc + offset:x}: .*?\n(?P<body>.*?)(?=\nlabel_\w+:)', source, re.S | re.I)
            if not block or f'goto label_{pc:x};' not in block['body']:
                raise ValueError(f'{args.disc} {cluster}: expected an inline self-call at +{offset:#x}')
        if cluster in call_sites:
            expected = call_sites[cluster]
            destinations = re.findall(
                r'dispatchGuestBranch\(rdram, ctx, 0x([\da-f]+)u, 0x[\da-f]+u, 0x[\da-f]+u, '
                r'PS2Runtime::GuestBranchKind::DirectCall, "JAL"\)', source, re.I)
            expected_offsets = sorted([offset for offset, _ in expected] + list(inline_sites))
            if (calls != [(offset, 'jal') for offset in expected_offsets] or
                    [int(value, 16) for value in destinations] != [int(addresses[callee], 16) for _, callee in expected]):
                raise ValueError(f'{args.disc} {cluster}: direct dispatches have changed')
        elif calls:
            raise ValueError(f'{args.disc} {cluster}: stock body is no longer a leaf')
        registration = re.search(
            rf'\{{"([^"]+)", {int(cluster[1:])}u, 0x0*{pc:x}u, \d+u, '
            r'(&::ga2::abi::callin(?:Fast)?<&[^>]+>)', thunks)
        if not registration:
            raise ValueError(f'{args.disc} {cluster}: missing production thunk')
        alias = 'w7_leaf_stock_' + symbol
        if cluster in TAILS:
            offset, destination = TAILS[cluster]
            tail_pc = int(addresses[destination], 16)
            target = registry[tail_pc]
            tail = re.search(r'// 0x([\da-f]+): 0x[\da-f]+\s+j\s+\w+', source, re.I)
            if not tail or int(tail[1], 16) != pc + offset or f'{target}(rdram, ctx, runtime); return;' not in source:
                raise ValueError(f'{args.disc} {cluster}: stock tail has changed')
            includes.append(f'#define {target} w7_leaf_stock_{target}')
        includes.extend((f'#define {symbol} {alias}', f'#include "{symbol}.cpp"', f'#undef {symbol}'))
        if cluster in TAILS:
            includes.append(f'#undef {target}')
        if cluster in call_sites or cluster in loop_resumes:
            resume = {address - pc for address in scheduler_resumes(source)}
            wanted = [offset + 8 for offset, _ in call_sites.get(cluster, ())]
            wanted.extend(offset + 8 for offset in inline_sites)
            wanted.extend(loop_resumes.get(cluster, ()))
            if not set(wanted) <= set(resume):
                raise ValueError(f'{args.disc} {cluster}: missing scheduler continuation in {resume}')
            continuations.extend(f'    {{0x{pc + offset:x}u, &{alias}}},' for offset in sorted(set(wanted)))
        result = signatures[cluster].split('(', 1)[0]
        if result.startswith('gptr<') or result in ('i32', 'u32'):
            width = 'Word'
        elif result in ('i64', 'u64'):
            width = 'Doubleword'
        elif result == 'void':
            width = 'Void'
        else:
            raise ValueError(f'{args.disc} {cluster}: unhandled result type {result}')
        entries.append(f'    {{"{cluster}", 0x{pc:x}u, &{alias}, {registration[2]}, ReturnWidth::{width}, '
                       f'0x{label_slot:x}u}},')

    output = [*includes, 'GA2_BEGIN_DISC_NS',
              'struct StockContinuation { uint32_t pc; PS2Runtime::RecompiledFunction body; };',
              'constexpr StockContinuation kStockContinuations[] = {', *continuations, '};',
              'enum class ReturnWidth { Void, Word, Doubleword };',
              'struct StockLeaf { const char *cluster; uint32_t pc; PS2Runtime::RecompiledFunction stock, native; '
              'ReturnWidth width; uint32_t insertionLabel; };',
              'constexpr StockLeaf kStockLeaves[] = {', *entries, '};', 'GA2_END_DISC_NS', '']
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text('\n'.join(output))


if __name__ == '__main__':
    main()
