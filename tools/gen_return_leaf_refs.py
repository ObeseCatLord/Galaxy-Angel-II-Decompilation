#!/usr/bin/env python3
"""Bind directed leaf cases to their actual per-disc reference functions."""
import argparse
import csv
from pathlib import Path
import re
import runpy


mangle = runpy.run_path(str(Path(__file__).with_name("thunkgen.py")))["mangle"]


def load_rows(path):
    with path.open() as handle:
        return list(csv.DictReader(handle, delimiter='\t'))


def instruction_words(fragment):
    slots = re.findall(r'^\s*//\s*0x([a-f0-9]+): 0x([a-f0-9]+)\s', fragment.read_text(), re.M)
    return {int(pc, 16): int(word, 16) for pc, word in slots}


def signed16(word):
    value = word & 0xffff
    return value - 0x10000 if value & 0x8000 else value


def memory_slot(fragment, address):
    words = instruction_words(fragment)
    instruction = words.get(address + 4, 0)
    opcode = instruction >> 26
    base = (instruction >> 21) & 31
    reg = (instruction >> 16) & 31
    if (words.get(address) != 0x03e00008 or base != 4 or
            not (opcode == 0x23 and reg == 2 or opcode == 0x2b and reg in (0, 5))):
        raise ValueError(f'{fragment}: unexpected directed LW/SW delay slot at {address + 4:#x}')
    return signed16(instruction)


def immediate_store_slot(fragment, address):
    words = instruction_words(fragment)
    store = words.get(address + 8, 0)
    if (words.get(address, 0) >> 16 != 0x2402 or words.get(address + 4) != 0x03e00008
            or store >> 16 != 0xac82):
        raise ValueError(f'{fragment}: unexpected addiu/jr/sw sequence at {address:#x}')
    return signed16(store)


def absolute_memory_slot(fragment, address):
    words = instruction_words(fragment)
    lui = words.get(address, 0)
    middle, tail = words.get(address + 4, 0), words.get(address + 8, 0)
    instruction = tail if middle == 0x03e00008 else middle
    access = instruction >> 16
    if (lui >> 16, access) not in {(0x3c02, 0xa444), (0x3c02, 0xac44), (0x3c03, 0x8c62)}:
        raise ValueError(f'{fragment}: unexpected absolute RAM access at {address:#x}')
    if middle != 0x03e00008 and (tail != 0x03e00008 or words.get(address+12, 0) != 0):
        raise ValueError(f'{fragment}: absolute RAM access lacks a simple return at {address:#x}')
    target = ((lui & 0xffff) << 16) + signed16(instruction)
    width = 2 if access == 0xa444 else 4
    if not 0 <= target <= 0x2000000-width or target % width:
        raise ValueError(f'{fragment}: absolute access {target:#x} is outside aligned RAM')
    return target


def type_info_base(fragment, address):
    words = instruction_words(fragment)
    ops = [words.get(address + 4*i, 0) for i in range(8)]
    if (ops[0] != 0x10800005 or ops[1] >> 16 != 0x3c02 or ops[2] != 0xac860008
            or ops[3] >> 16 != 0x2442 or ops[4:] != [0xac850000, 0xac820004, 0x03e00008, 0]):
        raise ValueError(f'{fragment}: unexpected type info initializer at {address:#x}')
    return (ops[1] & 0xffff) << 16


def vu_cos_sin_address(fragment, address):
    words = instruction_words(fragment)
    base, offset = words.get(address, 0), words.get(address + 4, 0)
    if (base >> 16 != 0x3c08 or offset >> 16 != 0x2508
            or words.get(address + 8) != 0xd9050000
            or words.get(address + 0x54) != 0x4a0003bf
            or words.get(address + 0x58) != 0x14e00003
            or words.get(address + 0x6c) != 0x03e00008
            or words.get(address + 0x70, 0) != 0):
        raise ValueError(f'{fragment}: unexpected VU cosine/sine reference at {address:#x}')
    target = ((base & 0xffff) << 16) + signed16(offset)
    if not 0 <= target <= 0x1fffff0 or target % 16:
        raise ValueError(f'{fragment}: VU coefficient address {target:#x} is outside aligned RAM')
    return target


def event_word_address(fragment, address):
    words = instruction_words(fragment)
    expected = (0x3402ffff, 0x14a20004, 0x24020001, 0x14820002)
    ops = tuple(words.get(address + 4*i, 0) for i in range(7))
    if (ops[:4] != expected or ops[4] >> 16 != 0x3c02 or ops[5] >> 16 != 0xac40
            or ops[6] != 0x03e00008 or words.get(address + 28, 0) != 0):
        raise ValueError(f'{fragment}: unexpected event-word pattern at {address:#x}')
    destination = ((ops[4] & 0xffff) << 16) + signed16(ops[5])
    if not 0 <= destination <= 0x1fffffc or destination % 4:
        raise ValueError(f'{fragment}: event-word address {destination:#x} is outside aligned RAM')
    return destination



def scalar_memory_slot(fragment, address):
    words = instruction_words(fragment)
    pcs = sorted(words)
    jumps = [pc for pc, word in words.items() if word == 0x03e00008]
    if (not 3 <= len(pcs) <= 9 or pcs != list(range(address, address + 4*len(pcs), 4))
            or len(jumps) != 1 or jumps[0] not in pcs[-2:]):
        raise ValueError(f'{fragment}: unexpected short scalar body at {address:#x}')
    offsets = []
    for pc, word in words.items():
        if word >> 26 in {0x20, 0x21, 0x23, 0x24, 0x25, 0x27, 0x28, 0x29, 0x2b, 0x37, 0x3f}:
            if (word >> 21) & 31 != 4:
                raise ValueError(f'{fragment}: scalar memory instruction at {pc:#x} does not use a0')
            offsets.append(signed16(word))
    return min(offsets) if offsets else None



def word_selection(fragment, address, entries):
    words = instruction_words(fragment)
    upper, load = words.get(address + 0x10, 0), words.get(address + 0x18, 0)
    resume = address + 0x120
    if (words.get(address) != 0x2c82000f or upper >> 16 != 0x3c03 or load >> 16 != 0x8c63
            or words.get(address + 0x1c) != 0x00600008 or resume not in entries):
        raise ValueError(f'{fragment}: unexpected selected-word entry at {address:#x}')
    table = ((upper & 0xffff) << 16) + signed16(load)
    inputs = []
    for index in range(15):
        pc = address + 0x28 + 0x10*index
        case_upper, case_load = words.get(pc, 0), words.get(pc + 4, 0)
        if (case_upper >> 16 != 0x3c02 or case_load >> 16 != 0x8c43
                or words.get(pc + 12) != 0xaca30000):
            raise ValueError(f'{fragment}: selected-word case {index} differs at {pc:#x}')
        inputs.append(((case_upper & 0xffff) << 16) + signed16(case_load))
    return table, resume, inputs


def direct_global_tail(fragment, address, target):
    words = instruction_words(fragment)
    ops = tuple(words.get(address + offset, 0) for offset in range(0, 28, 4))
    if (ops[0] != 0x27bdfff0 or ops[1] >> 16 != 0x3c02 or ops[2] != 0xffbf0000
            or ops[3] >> 16 != 0x8c44 or ops[4] != 0xdfbf0000
            or ops[5] != (0x08000000 | (target >> 2)) or ops[6] != 0x27bd0010):
        raise ValueError(f'{fragment}: unexpected direct global load and tail body')
    return ((ops[1] & 0xffff) << 16) + signed16(ops[3])


def straight_memory_shape(fragment, address):
    words = instruction_words(fragment)
    w0, w1, w2, w3, w4, w5 = (words.get(address + i * 4, 0) for i in range(6))
    if (w0 >> 16 == 0x3c03 and w1 >> 16 == 0x2463 and w2 == 0x8c621d90 and w3 >> 16 == 0x3442
            and w4 == 0x03e00008 and w5 == 0xac621d90):
        return 'FlagWord', ((w0 & 0xffff) << 16) + signed16(w1) + 0x1d90
    if w0 >> 16 == 0x3c03 and w1 >> 16 == 0x2463 and w2 == 0x03e00008 and w3 >> 16 == 0xac83:
        return 'AddressStore', signed16(w3)
    if w0 == 0x3c020001 and w1 == 0x00441021 and w2 >> 16 == 0x8c42 and w3 == 0x03e00008 and not w4:
        return 'IndexedMember', 0x10000 + signed16(w2)
    if w0 == 0x8c830014 and w1 == 0x8c620008 and w2 == 0x03e00008 and w3 >> 16 == 0x2442:
        return 'IndirectMember', 0x14
    raise ValueError(f'{fragment}: unexpected stock opcode sequence for the directed member access')


def caller_unlock_operand(fragment, address, cluster, disc):
    words = instruction_words(fragment)
    sequences = {
        'C00499': (0x8c840000, 0x24030002, 0x8c82000c, 0x54430001, 0xac80000c, 0x03e00008),
        'C00827': (0x8c840000, 0x1080000c, 0, 0x8c830008, 0x24020005, 0x14620006, 0x0000182d,
                   0x8c820000, 0x30420100, 0x10400002, 0x24030001, 0x0000182d, 0x03e00008,
                   0x0060102d, 0x03e00008, 0x24020001),
        'C01497': (0x8c8300a4 if disc in ('zettai', 'mugen-2') else 0x8c830194, 0x2402ffff,
                   0x04600003, 0x00032880, 0x00a41821, 0x8c620054, 0x03e00008),
        'C02105': (0x03e00008, 0),
        'C03226': (0x27bdfff0, 0xac80000c, 0xac800004, 0xac800008, 0x03e00008, 0x27bd0010),
        'C03252': (0x00052880, 0x00852021, 0x03e00008, 0x8c820000),
        'C07263': (0x03e00008, 0x24020001),
        'C02355': (0x18c00008, 0, 0x24c6ffff, 0xaca00000, 0, 0, 0,
                   0x14c0fffa, 0x24a50004, 0x03e00008),
        'C02281': (0x24840060, 0x24020001, 0xe48c0030, 0xac820038, 0x03e00008, 0xac800034),
        'C02282': (0x24840060, 0xe48c0030, 0xac800038, 0x03e00008, 0xe48c0034),
        'C03319': (0x10a00005, 0x8c820000, 0x34420004, 0x03e00008, 0xac820000, 0,
                   0x2403fffb, 0x00431024, 0x03e00008, 0xac820000),
    }
    if cluster == 'C01969':
        lui, jr, store = (words.get(address + offset, 0) for offset in (0, 4, 8))
        reg = 0xac45 if disc in ('zettai', 'mugen-2') else 0xac44
        if lui >> 16 == 0x3c02 and jr == 0x03e00008 and store >> 16 == reg:
            return ((lui & 0xffff) << 16) + signed16(store)
    elif cluster == 'C05999':
        body = tuple(words.get(address + i * 4, 0) for i in range(14))
        prefix = (0x8c820004, 0x10400003, 0x8c830000, 0x10000003, 0xac430000)
        suffix = (0x50600004, 0xac800004, 0x8c820004, 0xac620004, 0xac800004, 0x03e00008, 0x0060102d)
        if body[:5] == prefix and body[5] >> 16 == 0x3c02 and body[6] >> 16 == 0xac43 and body[7:] == suffix:
            return ((body[5] & 0xffff) << 16) + signed16(body[6])
    else:
        expected = sequences[cluster]
        if tuple(words.get(address + i * 4, 0) for i in range(len(expected))) == expected:
            return 0
    raise ValueError(f'{fragment}: changed opcode sequence for {cluster}')


def generate(db, generated, disc):
    clusters = {row['cluster']: row for row in load_rows(db / 'clusters.tsv')}
    entries = {}
    registration = re.compile(r'= (\w+); // 0x([a-f0-9]+)\s*$', re.M)
    region = generated / disc
    for name, address in registration.findall((region / 'register_functions.cpp').read_text()):
        entries[int(address, 16)] = name

    includes = []
    cases = []
    data = []
    namespace_disc = disc.replace('-', '_')
    source_types = {'common/w_return_leaves.cpp': ('None', None),
                    'common/w_single_access_leaves.cpp': ('A0Offset', memory_slot),
                    'common/w_delay_slot_store_leaves.cpp': ('A0Offset', immediate_store_slot),
                    'common/w_event_word_leaves.cpp': ('EventWord', event_word_address),
                    'common/w_global_word_leaves.cpp': ('AbsoluteMemory', absolute_memory_slot),
                    'common/w_zero_tail.cpp': ('GlobalTail', None),
                    'common/w_straight_memory_leaves.cpp': ('StraightMemory', None),
                    'common/w_caller_unlock_leaves.cpp': ('CallerUnlock', None),
                    'game/w_timed_word_clear.cpp': ('TimedClear', None),
                    'game/w_scalar_v0_bits.cpp': ('ScalarRegister', scalar_memory_slot),
                    'common/w_scalar_v0_math.cpp': ('ScalarRegister', scalar_memory_slot),
                    'common/w_scalar_v0_stores.cpp': ('ScalarRegister', scalar_memory_slot),
                    'axl/w_frontier_selected_word.cpp': ('WordSelection', None)}
    for row in load_rows(db / 'names.tsv'):
        source = source_types.get(row['src'])
        if row['src'] == 'common/w_frontier_words.cpp':
            source = {'C05573': ('TypeInfo', type_info_base),
                      'C06062': ('AbsoluteMemory', absolute_memory_slot)}[row['cluster']]
        if row['cluster'] == 'C05158' and row['src'] == 'sdk/w_t21_sce_small.cpp':
            source = 'VuCosSin', vu_cos_sin_address
        elif source == ('TimedClear', None):
            if 'selftimed' not in (row.get('flags') or '').split(','):
                raise ValueError(f"{disc}: timed reference {row['cluster']} lacks selftimed metadata")
        elif source is None or 'zero-cycles' not in (row.get('flags') or '').split(','):
            continue
        kind, decode = source
        cluster = row['cluster']
        raw_addr = clusters[cluster][disc]
        if raw_addr in ('', '-'):
            continue
        address = int(raw_addr, 16)
        original = entries.get(address)
        fragment = region / (original + '.cpp') if original else None
        if fragment is None or not fragment.is_file():
            raise ValueError(f'{disc} {cluster}: no generated function at {address:#x}')
        symbol = f'ga2_leaf_ref_{namespace_disc}_{cluster}'
        native = mangle(row['name'])
        operand = decode(fragment, address) if decode else None
        if kind in ('CallerUnlock', 'TimedClear'):
            operand = caller_unlock_operand(fragment, address, cluster, disc)
        if kind == 'StraightMemory':
            kind, operand = straight_memory_shape(fragment, address)
        if kind == 'GlobalTail':
            target = int(clusters['C05701'][disc], 16)
            original_target = entries[target]
            target_symbol = f'ga2_leaf_ref_{namespace_disc}_C05701'
            if not any(target_symbol in line for line in includes):
                raise ValueError(f'{disc}: bind the addressed stock callee before its tail caller')
            if f'{original_target}(rdram, ctx, runtime); return;' not in fragment.read_text():
                raise ValueError(f'{disc}: the stock tail does not call C05701 inline')
            operand = direct_global_tail(fragment, address, target)
            includes.append(f'#define {original_target} {target_symbol}')
        includes.extend([f'#define {original} {symbol}', f'#include "{original}.cpp"', f'#undef {original}'])
        if kind == 'GlobalTail':
            includes.append(f'#undef {original_target}')
        if kind == 'ScalarRegister' and operand is not None:
            kind = 'ScalarMemory'
        selection = 'nullptr'
        if kind == 'WordSelection':
            table, resume, inputs = word_selection(fragment, address, entries)
            resume_symbol = symbol + '_resume'
            original_resume = entries[resume]
            includes.extend([f'#define {original_resume} {resume_symbol}', f'#include "{original_resume}.cpp"',
                             f'#undef {original_resume}'])
            values = ', '.join(f'0x{pc:08x}u' for pc in inputs)
            data.append(f'constexpr DirectedWordSelection selection_{cluster}{{'
                        f'0x{table:08x}u, 0x{resume:08x}u, &{resume_symbol}, {{{values}}}}};')
            selection = f'&selection_{cluster}'
        cases.append(f'    {{"{cluster}", 0x{address:08x}u, &{symbol}, &::ga2::abi::callin<&{native}, 0u>, '
                     f'{operand if operand is not None else 0}, DirectedLeafAccess::{kind}, {selection}}},')

    if not cases:
        raise ValueError(f'{disc}: no directed leaf cases')
    return '\n'.join([
        '// Generated from the per-disc reference function register. Do not edit.',
        *includes, '', 'GA2_BEGIN_DISC_NS', 'namespace tests {',
        'enum class DirectedLeafAccess { None, A0Offset, EventWord, ScalarRegister, ScalarMemory, AbsoluteMemory,',
        '                                GlobalTail, WordSelection, VuCosSin, FlagWord, AddressStore, IndexedMember, IndirectMember, CallerUnlock, TimedClear, TypeInfo };',
        'struct DirectedWordSelection', '{',
        '    uint32_t jumpTable;', '    uint32_t returnEntry;',
        '    PS2Runtime::RecompiledFunction resume;', '    std::array<uint32_t, 15> inputs;',
        '};',
        *data,
        'struct DirectedReturnLeaf', '{',
        '    const char *cluster;',
        '    uint32_t address;',
        '    PS2Runtime::RecompiledFunction original;',
        '    PS2Runtime::RecompiledFunction native;',
        '    int32_t operand;', '    DirectedLeafAccess access;', '    const DirectedWordSelection *selection;',
        '};', 'constexpr DirectedReturnLeaf directedReturnLeaves[] = {',
        *cases, '};', '}', 'GA2_END_DISC_NS', '',
    ])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--db', type=Path, required=True)
    parser.add_argument('--generated', type=Path, required=True)
    parser.add_argument('--disc', required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    content = generate(args.db, args.generated, args.disc)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if args.out.is_file() and args.out.read_text() == content:
        return
    temporary = args.out.with_suffix('.tmp')
    temporary.write_text(content)
    temporary.replace(args.out)


if __name__ == '__main__':
    main()
