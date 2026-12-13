#!/usr/bin/env python3
"""Bind the generated stock C04409 body for one disc into its directed proof."""
import argparse
import csv
import re
from pathlib import Path

REGISTRY = re.compile(r'= (\w+); // 0x([0-9a-f]+)\s*$', re.M)
INSN = re.compile(r'// 0x([0-9a-f]+): 0x([0-9a-f]+)\s+', re.I)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated', required=True, type=Path)
    parser.add_argument('--db', required=True, type=Path)
    parser.add_argument('--disc', required=True)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    region = args.generated / args.disc
    entry = {'zettai': 0x2177f0, 'mugen-1': 0x231020, 'mugen-2': 0x2192a0,
             'eigou-1': 0x23dd20, 'eigou-2': 0x232090}[args.disc]
    table = {int(pc, 16): symbol for symbol, pc in REGISTRY.findall((region/'register_functions.cpp').read_text())}
    symbol = table.get(entry)
    if not symbol:
        raise SystemExit(f'{args.disc}: generated registration lacks C04409 at {entry:#x}')
    body = (region/f'{symbol}.cpp').read_text()
    words = {int(pc,16): int(word,16) for pc,word in INSN.findall(body)}
    clusters = {r['cluster']:r for r in csv.DictReader((args.db/'clusters.tsv').open(),delimiter='\t')}
    addr = {c:int(clusters[c][args.disc],16) for c in ('C04409','C05959','C05960','C05761')}
    def word(off):
        try: return words[entry+off]
        except KeyError: raise SystemExit(f'{args.disc}: emitted body omits instruction at {entry+off:#x}')
    def jal_target(off):
        w=word(off)
        if w >> 26 != 3: raise SystemExit(f'{args.disc}: expected JAL at {entry+off:#x}, got {w:#010x}')
        return (((entry+off+4)&0xf0000000)|((w&0x03ffffff)<<2))&0xffffffff
    expected_calls=((0x28,'C05959'),(0x48,'C05960'),(0x50,'C05761'))
    for off,callee in expected_calls:
        if jal_target(off)!=addr[callee]:
            raise SystemExit(f'{args.disc}: JAL at {entry+off:#x} targets {jal_target(off):#x}, expected {addr[callee]:#x}')
    if words.get(entry+0x2c,0)!=0 or word(0x4c)>>26!=0x28 or word(0x54)!=0x0200202d:
        raise SystemExit(f'{args.disc}: generated call delay slots differ from NOP/SB/DADDU stock sequence')
    if word(0x58)!=0xdfb00000 or word(0x70)!=0x03e00008 or word(0x74)!=0x27bd0020:
        raise SystemExit(f'{args.disc}: generated epilogue differs from ld s0 / jr ra / addiu sp delay')
    resumes = [entry + offset + 8 for offset, _ in expected_calls]
    for pc in resumes:
        if pc not in table or not re.search(rf'case 0x{pc:x}u:', body, re.I):
            raise SystemExit(f'{args.disc}: missing C04409 stock resume at {pc:#x}')
    aliases = {table[pc]: 'c04409_stock_' + table[pc] for pc in (entry, *resumes)}
    lines = [f'#define {name} {alias}' for name, alias in aliases.items()]
    lines += [f'#include "{name}.cpp"' for name in aliases]
    lines += [f'#undef {name}' for name in aliases]
    lines += ['GA2_BEGIN_DISC_NS',
              f'constexpr uint32_t kC04409StockEntry = 0x{entry:x}u;',
              f'constexpr PS2Runtime::RecompiledFunction kC04409Stock = &{aliases[symbol]};',
              'struct C04409Resume { uint32_t pc; PS2Runtime::RecompiledFunction stock; };',
              'constexpr C04409Resume kC04409Resumes[] = {']
    lines += [f'    {{0x{pc:x}u, &{aliases[table[pc]]}}},' for pc in resumes]
    text = '\n'.join([*lines, '};', 'GA2_END_DISC_NS', ''])
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if not args.out.exists() or args.out.read_text() != text:
        temporary = args.out.with_suffix('.tmp')
        temporary.write_text(text)
        temporary.replace(args.out)

if __name__ == '__main__':
    main()
