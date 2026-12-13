#!/usr/bin/env python3
"""Generate exact generated52 bodies and resumable PCs for the C00975–77 stock proof."""
import argparse
import csv
import importlib.util
from pathlib import Path
import re

CLUSTERS = ("C00975", "C00976", "C00977")


def read_rows(path: Path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def generate(db: Path, generated: Path, disc: str) -> str:
    thunkgen_spec = importlib.util.spec_from_file_location("_ga2_thunkgen", Path(__file__).with_name("thunkgen.py"))
    thunkgen = importlib.util.module_from_spec(thunkgen_spec)
    thunkgen_spec.loader.exec_module(thunkgen)
    cycle_map = thunkgen.load_cycles(str(db))
    ref = generated / disc
    registry_path = ref / "register_functions.cpp"
    registry = registry_path.read_text()
    registered = {int(pc, 16): symbol for symbol, pc in re.findall(
        r"g_ps2RecompiledFunctionTable\[\d+\]\s*=\s*(\w+)\s*;\s*//\s*0x([0-9a-fA-F]+)", registry)}
    rows = read_rows(db / f"functions-{disc}.tsv")
    entries = {}
    call_cycles = {}
    for cluster in CLUSTERS:
        found = [row for row in rows if row["cluster"] == cluster]
        if len(found) != 1:
            raise ValueError(f"{disc}: expected exactly one {cluster} function row, got {len(found)}")
        pc = int(found[0]["addr"], 16)
        symbol = registered.get(pc)
        if not symbol:
            raise ValueError(f"{disc}: {cluster} entry {pc:#x} is not registered")
        entries[cluster] = (pc, symbol)
        name_rows = [row for row in read_rows(db / "names.tsv") if row["cluster"] == cluster]
        if len(name_rows) != 1:
            raise ValueError(f"{disc}: expected exactly one names.tsv row for {cluster}, got {len(name_rows)}")
        flags = set((name_rows[0].get("flags") or "").split(","))
        cycles = 0 if flags & {"selftimed", "zero-cycles"} else cycle_map.get(
            (cluster, disc), thunkgen.DEFAULT_CYCLES)
        call_cycles[cluster] = cycles

    symbols = {symbol for _, symbol in entries.values()}
    binding_pcs = {pc: symbol for pc, symbol in entries.values()}
    pending = list(symbols)
    sources = {}
    jal_targets = set()
    while pending:
        symbol = pending.pop()
        source_path = ref / f"{symbol}.cpp"
        if not source_path.is_file():
            raise ValueError(f"{disc}: missing registered generated body {source_path.name}")
        source = source_path.read_text()
        sources[symbol] = source

        cases = {int(pc, 16) for pc in re.findall(r"case\s+0x([0-9a-fA-F]+)u\s*:", source)}
        if not cases:
            raise ValueError(f"{disc}: {symbol} has no resumable PC switch")
        for pc in cases:
            previous = binding_pcs.get(pc)
            if previous and previous != symbol:
                raise ValueError(f"{disc}: continuation {pc:#x} maps to both {previous} and {symbol}")
            binding_pcs[pc] = symbol

        # A checkpoint returns with ctx->pc at its loop continuation. It must
        # be in the generated body's switch so the dispatcher can resume there.
        checkpoint_targets = {int(pc, 16) for pc in re.findall(
            r"ctx->pc\s*=\s*0x([0-9a-fA-F]+)u;\s*if\s*\(runtime->eeCheckpointDue\(\)\)\s*\{\s*return;", source)}
        if len(checkpoint_targets) != source.count("runtime->eeCheckpointDue()"):
            raise ValueError(f"{disc}: {symbol} has an unbound or unparsed checkpoint continuation")
        missing = checkpoint_targets - cases
        if missing:
            raise ValueError(f"{disc}: {symbol} checkpoint continuations missing from switch: " +
                             ", ".join(hex(pc) for pc in sorted(missing)))

        calls = [(int(target, 16), int(ret, 16)) for target, ret in re.findall(
            r"dispatchGuestBranch\(rdram,\s*ctx,\s*0x([0-9a-fA-F]+)u,\s*"
            r"0x[0-9a-fA-F]+u,\s*0x([0-9a-fA-F]+)u,\s*"
            r"PS2Runtime::GuestBranchKind::DirectCall,\s*\"JAL\"\)", source)]
        for target, ret in calls:
            target_symbol = registered.get(target)
            if not target_symbol:
                raise ValueError(f"{disc}: {symbol} JAL target {target:#x} is not registered")
            jal_targets.add(target)
            if ret not in cases:
                raise ValueError(f"{disc}: {symbol} JAL continuation {ret:#x} missing from switch")
            previous = binding_pcs.get(ret)
            if previous and previous != symbol:
                raise ValueError(f"{disc}: JAL continuation {ret:#x} maps to both {previous} and {symbol}")
            binding_pcs[ret] = symbol
            previous = binding_pcs.get(target)
            if previous and previous != target_symbol:
                raise ValueError(f"{disc}: JAL target {target:#x} maps to both {previous} and {target_symbol}")
            binding_pcs[target] = target_symbol
            if target_symbol not in symbols:
                symbols.add(target_symbol)
                pending.append(target_symbol)

        # Resolve direct C++ calls made by generated bodies, if this slice has any.
        direct = set(re.findall(r"\b(FUN_[A-Za-z0-9_]+)\s*\(", source)) - symbols
        for callee in direct:
            if not (ref / f"{callee}.cpp").is_file():
                raise ValueError(f"{disc}: {symbol} has unclosed direct body reference {callee}")
            symbols.add(callee)
            pending.append(callee)

    expected_target = entries["C00975"][0]
    if jal_targets != {expected_target}:
        raise ValueError(f"{disc}: C00976/77 direct target set {sorted(jal_targets)} does not equal C00975 {expected_target:#x}")
    for cluster in ("C00976", "C00977"):
        source = sources[entries[cluster][1]]
        call_count = len(re.findall(r"PS2Runtime::GuestBranchKind::DirectCall,\s*\"JAL\"", source))
        if call_count != 1:
            raise ValueError(f"{disc}: {cluster} expected one direct C00975 call, found {call_count}")

    aliases = {symbol: f"c00975_stock_{disc.replace('-', '_')}_{symbol.rsplit('_0x', 1)[-1]}"
               for symbol in sorted(symbols)}
    out = ["// Generated by tools/gen_c00975_stock.py; do not edit."]
    for symbol in sorted(symbols):
        out.append(f"#define {symbol} {aliases[symbol]}")
    for symbol in sorted(symbols):
        out.append(f'#include "{symbol}.cpp"')
    for symbol in reversed(sorted(symbols)):
        out.append(f"#undef {symbol}")
    out += ["GA2_BEGIN_DISC_NS", "static const C00975StockBinding kC00975StockBindings[] = {"]
    for pc, symbol in sorted(binding_pcs.items()):
        out.append(f"    {{0x{pc:08x}u, &{aliases[symbol]}}},")
    out += ["};"]
    for cluster, (pc, _) in entries.items():
        out.append(f"static constexpr uint32_t kC00975Stock_{cluster} = 0x{pc:08x}u;")
        out.append(f"static constexpr uint32_t kC00975StockCycles_{cluster} = {call_cycles[cluster]}u;")
    base, end = min(binding_pcs), max(binding_pcs)
    return_pc = end + 0x100
    slots = (return_pc - base) // 4 + 1
    out.append(f"static constexpr uint32_t kC00975Stock_Return = 0x{return_pc:08x}u;")
    out += [f"#define GA2_C00975_STOCK_TABLE_BASE 0x{base:08x}u",
            f"#define GA2_C00975_STOCK_TABLE_SLOTS {slots}u", "GA2_END_DISC_NS"]
    return "\n".join(out) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--db", type=Path, required=True)
    parser.add_argument("--generated", type=Path, required=True)
    parser.add_argument("--disc", required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    content = generate(args.db, args.generated, args.disc)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if not args.out.exists() or args.out.read_text() != content:
        temp = args.out.with_suffix(".tmp")
        temp.write_text(content)
        temp.replace(args.out)


if __name__ == "__main__":
    main()
