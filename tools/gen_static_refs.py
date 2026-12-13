"""Bind layout, initialization and scene routines to their original disc entries."""
import argparse
import csv
import hashlib
from pathlib import Path
import re

TARGETS = [4458, 5012, 5032, 5033, 5034, 5040, 5042, 5091, 6725] + [1303,1387,1392,1440,1817,1970,2463,2554,2555,2576,2593,2625,2659,2700,2756,2834,2874,2910,2914,2961,3334,3955] + [2899,2909,2911,3565,3736,4062,6793,4651,5630,2901,2918,4665,2794,2795,1561,6784,3809,1890,1501,1697,6491,2717,3657,1825,1573,1743,1747,1751,1560,2280,2905,2906,5643,1603,1604,1562]


def rows(path):
    with path.open() as stream:
        return {r['cluster']: r for r in csv.DictReader(stream, delimiter='\t')}


def generate(db, generated, disc, thunks, split_slice=None):
    names = rows(db / 'names.tsv')
    clusters = rows(db / 'clusters.tsv')
    funcs = rows(db / f'functions-{disc}.tsv')
    root = generated / disc
    table = thunks.read_text()
    entries = {int(pc, 16): sym for sym, pc in re.findall(
        r'= (\w+); // 0x([a-fA-F0-9]+)\s*$', (root / 'register_functions.cpp').read_text(), re.M)}
    includes, cases, addresses = [], [], set()
    # Include each real callee independently so suspended JALs resume through
    # the same registered code on every disc.
    bindings, calls = [], {}
    byte = (502, 'Common_GetIndexedByte2B') if disc == 'eigou-1' else (6694, 'Common_GetIndexedByte2')
    early = disc in ('zettai', 'mugen-2')
    record = (7294, 'Game_GetTableWord178') if disc in ('mugen-1', 'eigou-2') else (1689, 'Game_GetTableWord174')
    for number, target, native, offset in [(1890, 554, 'Cg_SetVisible', 0x2c),
                                           (2794, *record, 0x2c),
                                           (2794, 505, 'Common_GetTableFloat', 0x94 if early else 0xb0),
                                           (2901, *byte, 0x20),
                                           (2901, 500, 'Common_GetTableWord', 0x34),
                                           (2901, 508, 'Common_SeekStream', 0x40),
                                           (2834, 498, 'Common_SetFlagWordCIfWord4', 8),
                                           (3565, 666, 'Common_ActivateSlot', 0x2c),
                                           (3736, 612, 'Cg_SetColor', 0x34),
                                           (4665, 4589, 'Axl_GetStateWord40', 0x14),
                                           (4651, 4641, 'Axl_SetLow9BitsOfSlotWords', 0x38),
                                           (4651, 4592, 'Axl_SetStateWord44', 0x50),
                                           (5630, 5803, 'Sce_StoreWord4_2000_Clear48', 0x24)]:
        key = f'C{target:05}'
        callee = int(clusters[key][disc], 16)
        if int(funcs[key]['addr'], 16) != callee:
            raise ValueError(f'{disc} {key} callee')
        symbol = entries[callee]
        alias = f'scene_call_{disc.replace("-", "_")}_{target}'
        includes.extend([f'#define {symbol} {alias}', f'#include "{symbol}.cpp"', f'#undef {symbol}'])
        label = {1689: 'Record', 7294: 'Record', 505: 'Float', 500: 'Table', 508: 'Seek', 502: 'Byte', 6694: 'Byte'}.get(target, target if number == 4651 else number)
        bindings.extend([f'constexpr auto kSceneCall{label} = &{alias};',
                         f'static_assert(kAddr_{native} == 0x{callee:x}u);'])
        calls.setdefault(number, []).append((callee, offset))
        if target in (502, 6694):
            calls[2794].append((callee, 0x18))
        if target in (1689, 7294):
            calls[2794].append((callee, 0x48 if early else 0x58))
            calls[2795] = [(callee, off) for off in ([0x20] if early else [0x30, 0x50])]
        if target == 505:
            calls[2795].append((callee, 0x5c if early else 0x8c))
        if target in (500, 508):
            calls.setdefault(2918, []).append((callee, offset - 0x14))
        if target == 4641:
            calls[number].append((callee, 0x48))
    callee = int(clusters['C05643'][disc], 16)
    calls[1562] = [(int(clusters['C01603'][disc], 16), off) for off in (0x34, 0x50)]
    for number in (1603, 1604):
        calls[number] = [(callee, off) for off in (0x14, 0x24)]
    if disc in ('mugen-1', 'eigou-1', 'eigou-2'):
        # C01560 makes four real JAL calls to the generated libc memset.
        calls[1560] = [(callee, off) for off in (0x20, 0x30, 0x40, 0x54)]
    if disc in ('eigou-1', 'eigou-2'):
        # The wrapper jumps straight into the refill routine. Keep its tail
        # jump in the stock fixture and bind both symbols before inclusion.
        rng, wrapper = (int(clusters[c][disc], 16) for c in ('C04814', 'C04817'))
        next_sym, wrapper_sym = entries[rng], entries[wrapper]
        body = (root / (wrapper_sym + '.cpp')).read_text()
        if (int(funcs['C04814']['addr'], 16) != rng or int(funcs['C04817']['addr'], 16) != wrapper or
                f'{next_sym}(rdram, ctx, runtime); return;' not in body):
            raise ValueError(f'{disc} RNG tail jump')
        key = disc.replace('-', '_')
        includes.extend([f'#define {next_sym} rng_next_{key}', f'#include "{next_sym}.cpp"',
                         f'#define {wrapper_sym} rng_global_{key}', f'#include "{wrapper_sym}.cpp"',
                         f'#undef {wrapper_sym}', f'#undef {next_sym}'])
        bindings.extend([f'constexpr auto kSceneRandom = &rng_global_{key};',
                         f'constexpr auto kSceneNext = &rng_next_{key};',
                         f'static_assert(kAddr_Rng_Next == 0x{rng:x}u);',
                         f'static_assert(kAddr_Axl_NextRandomFromGlobalState == 0x{wrapper:x}u);'])
        calls[3809] = [(wrapper, off) for off in (0x74, 0x88, 0xb0)]
    for number in TARGETS:
        cluster = f'C{number:05}'
        if number == 6725 and disc != 'zettai':
            if clusters[cluster][disc] not in ('', '-'):
                raise ValueError('unexpected title entry')
            continue
        if number == 1440 and disc == 'zettai':
            if clusters[cluster][disc] not in ('', '-'):
                raise ValueError('unexpected disc change entry')
            continue
        if ((number == 3809 and disc not in ('eigou-1', 'eigou-2')) or
                (number == 1560 and disc not in ('mugen-1', 'eigou-1', 'eigou-2')) or
                (number in (1561, 1890) and early) or (number == 6784 and not early) or
                (number in (2899, 2918) and disc in ('zettai', 'mugen-2')) or
                (number == 6793 and disc == 'eigou-1')):
            if clusters[cluster][disc] not in ('', '-'):
                raise ValueError(f'{disc} unexpected {cluster}')
            continue
        pc = int(clusters[cluster][disc], 16)
        name = names[cluster]['name']
        symbol = entries[pc]
        if int(funcs[cluster]['addr'], 16) != pc or pc in addresses:
            raise ValueError(f'{disc} {cluster} address')
        addresses.add(pc)
        split = number == 2909 and disc == 'mugen-2'
        if split:
            if pc != 0x1bffe8:
                raise ValueError('recheck Mugen 2 C02909 entry')
            if split_slice is None:
                if '0xac650184' in (root / (symbol + '.cpp')).read_text():
                    raise ValueError('recheck Mugen 2 C02909 delay slot')
                continue
            if hashlib.sha256(split_slice.read_bytes()).hexdigest() != '0326f3a89e8d34378a819e22e8672a903a53a6ad9356f3b8eecfc8e31689e723':
                raise ValueError('C02909 executable slice')
        for callee, offset in calls.get(number, []):
            body = (root / (symbol + '.cpp')).read_text()
            if f'dispatchGuestBranch(rdram, ctx, 0x{callee:X}u, 0x{pc+offset:X}u, 0x{pc+offset+8:X}u,' not in body:
                raise ValueError(f'{disc} unexpected {cluster} call')
        alias = f'static_ref_{disc.replace("-", "_")}_{cluster}'
        if split:
            includes.append('#include "ga2_split_return.inc"')
        else:
            includes.extend([f'#define {symbol} {alias}', f'#include "{symbol}.cpp"'])
            includes.append(f'#undef {symbol}')
        if number == 1603:
            bindings.extend([f'constexpr auto kSceneClear = &{alias};',
                             f'static_assert(kAddr_Game_ClearBlock100And20 == 0x{pc:x}u);'])
        if number == 5643:
            if name != 'Libc_memset':
                raise ValueError(f'{disc} C05643 symbol')
            bindings.extend([f'constexpr auto kSceneMemset = &{alias};',
                             f'static_assert(kAddr_Libc_memset == 0x{pc:x}u);'])
        prefix = f'{{"{name}", {number}u, 0x{pc:08x}u, 0u, &::ga2::abi::callin<&{name}, 0u>,'
        if table.count(prefix) != 1:
            raise ValueError(f'{disc} {cluster} direct thunk')
        cases.append(f'    {{{number}, 0x{pc:x}u, &{alias}, &::ga2::abi::callin<&{name}, 0u>}},')
    return '\n'.join([*includes, 'GA2_BEGIN_DISC_NS', 'namespace tests {',
                      *bindings,
                      'constexpr StaticEntry kStaticEntries[] = {', *cases,
                      '};', '}', 'GA2_END_DISC_NS', ''])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('db', 'generated', 'thunks', 'out'):
        parser.add_argument('--' + key, type=Path, required=True)
    parser.add_argument('--disc', required=True)
    parser.add_argument('--split-slice', type=Path)
    args = parser.parse_args()
    text = generate(args.db, args.generated, args.disc, args.thunks, args.split_slice)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(text)
