#!/usr/bin/env python3
"""Bind the stock derived RTTI bodies and their exact parent continuations."""

import argparse
import csv
from pathlib import Path
import re
import struct

REGISTRATION = re.compile(r'= (\w+); // 0x([a-f0-9]+)\s*$', re.M)
INSTRUCTION = re.compile(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)')
WRAPPER = re.compile(r'^GA2_DERIVED_RTTI\((\w+), (\w+), (\w+)\)$', re.M)
DATA = re.compile(r'^GA2_DERIVED_RTTI\((\w+), (0x[\da-f]+)u, (0x[\da-f]+)u, (0x[\da-f]+)u\)$', re.M)
SINGLETON_IDS = ('C06072', 'C06088', 'C06089', 'C06131', 'C06181', 'C06193', 'C06203',
                 'C06221', 'C06222', 'C06223', 'C06224', 'C06233', 'C06354', 'C06542')
GUARDED_INITIALIZERS = ('Common_DeviceControllerTypeInfo', 'Common_SpaceSoundSourceControlImpTypeInfo')
ELF_NAMES = {'zettai': 'SLPM_662.43', 'mugen-1': 'SLPM_667.79', 'mugen-2': 'SLPM_667.80',
             'eigou-1': 'SLPM_551.18', 'eigou-2': 'SLPM_551.19'}


def elf_words(path, address, count):
    blob = path.read_bytes()
    shoff, = struct.unpack_from('<I', blob, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', blob, 0x2e)
    headers = [struct.unpack_from('<IIIIIIIIII', blob, shoff + i * shentsize) for i in range(shnum)]
    shstr_header = headers[shstrndx]
    names = blob[shstr_header[4]:shstr_header[4] + shstr_header[5]]
    for header in headers:
        nameoff, section_type, flags, base, offset, size = header[:6]
        end_name = names.find(b'\0', nameoff)
        name = names[nameoff:end_name].decode()
        if flags & 2 and section_type != 8 and base <= address and address + count * 4 <= base + size:
            return struct.unpack_from('<' + 'I' * count, blob, offset + address - base)
    raise ValueError(f'{path}: no file-backed ELF section covers {address:#x}')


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

    def bind_group(pc):
        symbol = registered.get(pc)
        if not symbol:
            raise ValueError(f'{disc}: missing stock function binding at {pc:#x}')
        for block_pc, block_symbol in sorted(registered.items()):
            if block_symbol == symbol:
                bind(block_pc)
        return symbol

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

    # Bind each recovered singleton from its original LUI/ADDIU pairs and verify
    # that its cold guard path dispatches to the registered user-type-info ctor.
    for cid in SINGLETON_IDS:
        wrapper = f'Common_TypeInfo_{cid}'
        entry = cluster_address(cid)
        words = bind(entry)
        bind(entry + 0x2c)
        if jal(entry + 0x24, words[entry + 0x24]) != user_ctor:
            raise ValueError(f'{disc} {cid}: stock user-type-info target differs from native closure')
        obj = address(words[entry + 4], words[entry + 0xc])
        name = address(words[entry + 0x20], words[entry + 0x28])
        if not all(4 <= ptr <= 0x1fffff0 for ptr in (obj, name)):
            raise ValueError(f'{disc} {cid}: stock object/name leaves guest RAM')
        output_cases.append((cid, entry, obj, name, 0, 0, 0, 0, wrapper))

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

    # These two nested initializers call both RTTI constructors. Derive their
    # operands from stock opcodes and require every call/resume boundary.
    for wrapper in GUARDED_INITIALIZERS:
        cid = names[wrapper]['cluster']
        entry = cluster_address(cid)
        words = bind(entry)
        bind(entry + 0x44)
        bind(entry + 0x58)
        if jal(entry + 0x3c, words[entry + 0x3c]) != user_ctor:
            raise ValueError(f'{disc} {cid}: parent constructor target differs from native closure')
        if jal(entry + 0x50, words[entry + 0x50]) != si_ctor:
            raise ValueError(f'{disc} {cid}: derived constructor target differs from native closure')
        own = address(words[entry + 8], words[entry + 0x10])
        parent_obj = address(words[entry + 0x24], words[entry + 0x28])
        parent_name = address(words[entry + 0x38], words[entry + 0x40])
        own_name = address(words[entry + 0x44], words[entry + 0x54])
        if (abs(own - parent_obj) < 24 or
            any(not 4 <= ptr <= 0x1fffff0 for ptr in (own, parent_obj, parent_name, own_name))):
            raise ValueError(f'{disc} {cid}: invalid operands own={own:#x} parent={parent_obj:#x} parent_name={parent_name:#x} own_name={own_name:#x}')
        output_cases.append((cid, entry, own, own_name, parent_obj, parent_name, 0, 0, wrapper))

    frontier_entry = cluster_address('C04989')
    frontier_symbol = bind_group(frontier_entry)
    selected_entry = cluster_address('C04624')
    selected_symbol = bind_group(selected_entry)
    bind(selected_entry + 0x120)  # Separate JR returning success after the selected store.
    frontier_words = instructions[frontier_symbol]
    for offset in (0x2c, 0x38, 0x44, 0x50):
        if jal(frontier_entry + offset, frontier_words[frontier_entry + offset]) != selected_entry:
            raise ValueError(f'{disc} C04989: stock selected-word call target differs from native closure')

    # The stock C04624 body dispatches through an immutable ELF jump table. The
    # offline runtime has zeroed RAM, so seed the exact table words from the ELF.
    selected_words = instructions[selected_symbol]
    table_address = None
    for pc, word in selected_words.items():
        if word >> 26 != 15 or ((word >> 16) & 31) != 3:  # lui v1,hi
            continue
        addu = selected_words.get(pc + 4)
        load = selected_words.get(pc + 8)
        if addu is None or load is None:
            continue
        if ((addu & 0xfc0007ff) != 0x00000021 or ((addu >> 21) & 31) != 3 or
            ((addu >> 16) & 31) != 2 or ((addu >> 11) & 31) != 3):
            continue
        if load >> 26 != 35 or ((load >> 21) & 31) != 3 or ((load >> 16) & 31) != 3:
            continue
        displacement = load & 0xffff
        displacement -= 0x10000 if displacement & 0x8000 else 0
        candidate = ((((word & 0xffff) << 16) + displacement) & 0xffffffff)
        if table_address is not None:
            raise ValueError(f'{disc} C04624: ambiguous stock jump table address')
        table_address = candidate
    if table_address is None:
        raise ValueError(f'{disc} C04624: stock jump-table address not found')
    stock_source = sources[selected_symbol].read_text()
    dispatch = re.search(r'switch\s*\(jumpTarget\)\s*\{(.*?)\n\s*\}', stock_source, re.S)
    if dispatch is None:
        raise ValueError(f'{disc} C04624: stock indirect dispatch cases not found')
    case_targets = [int(value, 16) for value in re.findall(r'case 0x([0-9A-Fa-f]+)u:', dispatch[1])]
    private_root = generated.parent
    table_targets = list(elf_words(private_root / 'extracted' / disc / ELF_NAMES[disc], table_address, 15))
    if len(case_targets) != 15 or table_targets != case_targets:
        raise ValueError(f'{disc} C04624: stock ELF jump table disagrees with generated indirect cases')
    for target in table_targets:
        if registered.get(target) != selected_symbol:
            raise ValueError(f'{disc} C04624: dispatch target {target:#x} lacks its stock registration')
        bind(target)

    # Reuse the native selected-word table only to seed global inputs; cases and
    # call addresses are still bound and validated from stock registrations.
    selected_source = (db.parent / 'src/axl/w_frontier_selected_word.cpp').read_text()
    marker = disc.upper().replace('-', '_')
    table = re.search(rf'^#(?:if|elif) GA2_DISC_IS\({marker}\)\n(.*?)(?=^#(?:elif|else|endif))',
                      selected_source, re.M | re.S)
    if table is None and disc == 'eigou-2':
        table = re.search(r'^#else\n(.*?)(?=^#endif)', selected_source, re.M | re.S)
    if table is None:
        raise ValueError(f'{disc}: missing AXL selected-word address table')
    base_match = re.search(r'kWordBase = (0x[0-9a-f]+)u', table[1])
    offset_match = re.search(r'kOffsets\{([^}]+)\}', selected_source)
    if base_match is None or offset_match is None:
        raise ValueError(f'{disc}: incomplete AXL selected-word seed table')
    word_base = int(base_match[1], 16)
    offsets = [int(value, 16) for value in re.findall(r'(0x[0-9a-f]+)u', offset_match[1])]
    frontier_word_addresses = [word_base + offsets[index] for index in (6, 7, 8, 11)]
    frontier_seed_rows = [
        (0x12000, 0x1234567800000000, 0, (1, 1, 0, 0)),
        (0x12000, 0x0000000000000800, 0, (0, 1, 1, 0)),
        (0x12000, 0x0000000000000100, 0x12004, (0, 1, 0, 1)),
        (0x12000, 0xfedcba9876543901, 0x100000000 | 0x12004, (1, 0, 1, 0)),
        (0x12000, 0x0000000000000900, 0x12004, (1, 1, 1, 1)),
    ]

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
    output.extend(['};', f'constexpr uint32_t kFrontierEntry = 0x{frontier_entry:x}u;',
                   f'constexpr uint32_t kFrontierDispatchTable = 0x{table_address:x}u;',
                   f'constexpr uint32_t kFrontierDispatchTargets[15] = {{{", ".join(f"0x{target:x}u" for target in table_targets)}}};',
                   f'constexpr uint32_t kSelectedWordEntry = 0x{selected_entry:x}u;',
                   f'constexpr uint32_t kFrontierWordAddresses[4] = {{{", ".join(f"0x{address:x}u" for address in frontier_word_addresses)}}};',
                   f'constexpr PS2Runtime::RecompiledFunction kFrontierStockBody = &{aliases[frontier_symbol]};',
                   'constexpr StockCase kFrontierCases[] = {'])
    for output_ptr, flags, optional, words in frontier_seed_rows:
        output.append(f'    {{"C04989", kFrontierEntry, 0x{output_ptr:x}u, 0u, 0u, 0u, 0u, 0u, '
                      f'&{aliases[frontier_symbol]}, &::ga2::abi::callin<&Axl_FrontierFlag_C04989, 0u>, '
                      f'{{0x{output_ptr:x}ull, 0x{flags:x}ull, 0x{optional:x}ull}}, '
                      f'{{{", ".join(str(word)+"u" for word in words)}}}}},')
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
