#!/usr/bin/env python3
"""Bind the stock derived RTTI bodies and their exact parent continuations."""

import argparse
import csv
from pathlib import Path
import re

REGISTRATION = re.compile(r'= (\w+); // 0x([a-f0-9]+)\s*$', re.M)
INSTRUCTION = re.compile(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)')
WRAPPER = re.compile(r'^GA2_DERIVED_RTTI\((\w+), (\w+), (\w+)\)$', re.M)
DATA = re.compile(r'^GA2_DERIVED_RTTI\((\w+), (0x[\da-f]+)u, (0x[\da-f]+)u, (0x[\da-f]+)u\)$', re.M)


def tsv(path, key):
    with path.open(newline='') as stream:
        return {row[key]: row for row in csv.DictReader(stream, delimiter='\t')}


def address(lui, addiu):
    low = (addiu & 0xffff) - (0x10000 if addiu & 0x8000 else 0)
    return ((lui & 0xffff) << 16) + low


def jal(pc, word):
    if word >> 26 != 3:
        raise ValueError(f'expected JAL at {pc:#x}, got {word:#x}')
    return ((pc + 4) & 0xf0000000) | ((word & 0x03ffffff) << 2)


def generate(db, generated, disc):
    region = generated / disc
    source_folder = db.parent / 'src/common'
    clusters = tsv(db / 'clusters.tsv', 'cluster')
    names = tsv(db / 'names.tsv', 'name')
    registered = {int(pc, 16): symbol for symbol, pc in REGISTRATION.findall(
        (region / 'register_functions.cpp').read_text())}
    wrappers = WRAPPER.findall((source_folder / 'w_derived_rtti_wrappers.inc').read_text())
    marker = disc.upper().replace('-', '_')
    tables = (source_folder / 'w_derived_rtti_addresses.inc').read_text()
    per_disc = re.search(rf'^#(?:if|elif) GA2_DISC_IS\({marker}\)\n([^#]+)', tables, re.M)
    if per_disc is None:
        raise ValueError(f'{disc}: missing per-disc native table')
    data = {key: tuple(int(word, 16) for word in words)
            for key, *words in DATA.findall(per_disc[1])}
    sources, instructions, bindings = {}, {}, {}

    def bind(pc):
        symbol = registered.get(pc)
        if not symbol:
            raise ValueError(f'{disc}: missing stock binding at {pc:#x}')
        bindings[pc] = symbol
        if symbol not in instructions:
            source = region / (symbol + '.cpp')
            sources[symbol] = source
            instructions[symbol] = {int(pc, 16): int(word, 16)
                                    for pc, word in INSTRUCTION.findall(source.read_text())}
        return instructions[symbol]

    def cluster_address(cid):
        return int(clusters[cid][disc], 16)

    wrapper_data = {wrapper: key for wrapper, _parent, key in wrappers}

    si_ctor = cluster_address('C05573')
    user_ctor = cluster_address('C05574')
    bind(si_ctor)
    bind(user_ctor)
    camera = names['__tf7CCamera_C06188']
    camera_entry = cluster_address(camera['cluster'])
    camera_words = bind(camera_entry)
    bind(camera_entry + 0x2c)
    if jal(camera_entry + 0x24, camera_words[camera_entry + 0x24]) != user_ctor:
        raise ValueError(f'{disc} C06188: stock user-type-info target differs from native closure')
    camera_obj = address(camera_words[camera_entry + 4], camera_words[camera_entry + 0xc])
    camera_name = address(camera_words[camera_entry + 0x20], camera_words[camera_entry + 0x28])

    output_cases = []
    used = set()
    for wrapper, parent, key in wrappers:
        cid = names[wrapper]['cluster']
        if clusters[cid][disc] in ('', '-'):
            continue
        entry = cluster_address(cid)
        parent_entry = cluster_address(names[parent]['cluster'])
        words = bind(entry)
        bind(entry + 0x24)
        bind(entry + 0x3c)
        parent_words = bind(parent_entry)
        if jal(entry + 0x1c, words[entry + 0x1c]) != parent_entry or \
           jal(entry + 0x34, words[entry + 0x34]) != si_ctor:
            raise ValueError(f'{disc} {cid}: stock call targets differ from the native closure')
        obj = address(words[entry + 4], words[entry + 0xc])
        name = address(words[entry + 0x24], words[entry + 0x2c])
        parent_obj = address(words[entry + 0x28], words[entry + 0x30])
        parent_own_obj = address(parent_words[parent_entry + 4], parent_words[parent_entry + 0xc])
        parent_name = 0
        grandparent_obj = 0
        grandparent_name = 0
        if parent == 'Common_DerivedTypeInfo_C06427':
            bind(parent_entry + 0x24)
            bind(parent_entry + 0x3c)
            if (jal(parent_entry + 0x1c, parent_words[parent_entry + 0x1c]) != camera_entry or
                jal(parent_entry + 0x34, parent_words[parent_entry + 0x34]) != si_ctor):
                raise ValueError(f'{disc} {cid}: C06427 parent call targets differ from the native closure')
            parent_name = address(parent_words[parent_entry + 0x24], parent_words[parent_entry + 0x2c])
            grandparent_obj = address(parent_words[parent_entry + 0x28], parent_words[parent_entry + 0x30])
            grandparent_name = camera_name
            if data.get('dataC06427') != (parent_own_obj, parent_name, grandparent_obj):
                raise ValueError(f'{disc} {cid}: C06427 data differs from generated stock operands')
        else:
            bind(parent_entry + 0x2c)
            if jal(parent_entry + 0x24, parent_words[parent_entry + 0x24]) != user_ctor:
                raise ValueError(f'{disc} {cid}: stock parent constructor differs from the native closure')
            if parent == '__tf7CCamera_C06188':
                parent_name = camera_name
            elif parent in wrapper_data:
                parent_data = data[wrapper_data[parent]]
                parent_name = parent_data[1]
                grandparent_obj = parent_data[2]
        if data.get(key) != (obj, name, parent_obj) or parent_own_obj != parent_obj:
            raise ValueError(f'{disc} {cid}: stock object and name data disagree with native bindings')
        if abs(obj - parent_obj) < 24 or any(not 4 <= ptr <= 0x1fffff0 for ptr in (obj, parent_obj)):
            raise ValueError(f'{disc} {cid}: stock data windows overlap or leave RAM')
        if grandparent_obj and (abs(obj - grandparent_obj) < 24 or
                                abs(parent_obj - grandparent_obj) < 24 or
                                not 4 <= grandparent_obj <= 0x1fffff0):
            raise ValueError(f'{disc} {cid}: nested RTTI data windows overlap or leave RAM')
        used.add(key)
        output_cases.append((cid, entry, obj, name, parent_obj, parent_name,
                             grandparent_obj, grandparent_name, wrapper))

    output_cases.append(('C06188', camera_entry, camera_obj, camera_name, 0, 0, 0, 0,
                         '__tf7CCamera_C06188'))

    if not output_cases or used != data.keys():
        raise ValueError(f'{disc}: unmatched stock case or native data row')
    aliases = {symbol: 'stock_derived_rtti_' + symbol for symbol in sorted(sources)}
    halt = max(bindings) + 4
    base = min(bindings)
    output = [f'#define {symbol} {alias}' for symbol, alias in aliases.items()]
    output.extend(f'#include "{path.name}"' for path in sorted(sources.values()))
    output.extend(f'#undef {symbol}' for symbol in reversed(aliases))
    output.extend([f'#define STOCK_RTTI_TABLE_BASE 0x{base:x}u',
                   f'#define STOCK_RTTI_TABLE_SIZE {(halt - base) // 4 + 1}u',
                   'GA2_BEGIN_DISC_NS',
                   f'constexpr uint32_t kHalt = 0x{halt:x}u;',
                   'constexpr StockBinding kBindings[] = {'])
    output.extend(f'    {{0x{pc:x}u, &{aliases[symbol]}}},' for pc, symbol in sorted(bindings.items()))
    output.extend(['};', 'constexpr StockCase kCases[] = {'])
    for cid, entry, obj, name, parent_obj, parent_name, grandparent_obj, grandparent_name, wrapper in output_cases:
        output.append(f'    {{"{cid}", 0x{entry:x}u, 0x{obj:x}u, 0x{name:x}u, 0x{parent_obj:x}u, '
                      f'0x{parent_name:x}u, 0x{grandparent_obj:x}u, 0x{grandparent_name:x}u,'
                      f' &{aliases[bindings[entry]]}, &::ga2::abi::callin<&{wrapper}, 0u>}},')
    return '\n'.join([*output, '};', 'GA2_END_DISC_NS', ''])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('db', 'generated', 'out'):
        parser.add_argument('--' + name, required=True, type=Path)
    parser.add_argument('--disc', required=True)
    args = parser.parse_args()
    contents = generate(args.db, args.generated, args.disc)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if not args.out.exists() or args.out.read_text() != contents:
        temporary = args.out.with_suffix('.tmp')
        temporary.write_text(contents)
        temporary.replace(args.out)


if __name__ == '__main__':
    main()
