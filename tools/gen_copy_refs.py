"""Bind direct, Wave 9 copy routines to their original disc entries."""
import argparse
import csv
from pathlib import Path
import re

TARGETS = [6078, 6199, 6533, 6566, 6569, 6605, 6232]


def rows(path):
    with path.open() as stream:
        return {r['cluster']: r for r in csv.DictReader(stream, delimiter='\t')}


def generate(db, generated, disc, thunks):
    names = rows(db / 'names.tsv')
    clusters = rows(db / 'clusters.tsv')
    funcs = rows(db / f'functions-{disc}.tsv')
    root = generated / disc
    table = thunks.read_text()
    entries = {int(pc, 16): sym for sym, pc in re.findall(
        r'= (\w+); // 0x([a-fA-F0-9]+)\s*$', (root / 'register_functions.cpp').read_text(), re.M)}
    includes, cases, addresses = [], [], set()
    for number in TARGETS:
        cluster = f'C{number:05}'
        pc = int(clusters[cluster][disc], 16)
        name = names[cluster]['name']
        symbol = entries[pc]
        if int(funcs[cluster]['addr'], 16) != pc or pc in addresses:
            raise ValueError(f'{disc} {cluster} address')
        addresses.add(pc)
        alias = f'copy_ref_{disc.replace("-", "_")}_{cluster}'
        includes.extend([f'#define {symbol} {alias}', f'#include "{symbol}.cpp"'])
        includes.append(f'#undef {symbol}')
        prefix = f'{{"{name}", {number}u, 0x{pc:08x}u, 0u, &::ga2::abi::callin<&{name}, 0u>,'
        if table.count(prefix) != 1:
            raise ValueError(f'{disc} {cluster} direct thunk')
        cases.append(f'    {{{number}, 0x{pc:x}u, &{alias}, &::ga2::abi::callin<&{name}, 0u>}},')
    return '\n'.join([*includes, 'GA2_BEGIN_DISC_NS', 'namespace tests {',
                      'constexpr CopyEntry kCopyEntries[] = {', *cases,
                      '};', '}', 'GA2_END_DISC_NS', ''])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('db', 'generated', 'thunks', 'out'):
        parser.add_argument('--' + key, type=Path, required=True)
    parser.add_argument('--disc', required=True)
    args = parser.parse_args()
    text = generate(args.db, args.generated, args.disc, args.thunks)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(text)
