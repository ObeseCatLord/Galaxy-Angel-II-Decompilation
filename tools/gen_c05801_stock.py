#!/usr/bin/env python3
"""Bind C05652/C05801 and their registered guest closures from generated52."""
import argparse
import csv
from pathlib import Path
import re

CLUSTERS = ("C05652", "C05801", "C05766", "C06062")
FILE_CLUSTERS = ("C05798", "C05799", "C05800", "C05646", "C05704", "C05695", "C05666", "C05667", "C05829", "C05830", "C05831", "C05832", "C05834", "C05835", "C05776", "C05790", "C06032", "C05664", "C05725", "C05797", "C06034", "C06035", "C05833", "C05959", "C05960", "C05665", "C05693", "C05796", "C06039", "C06038", "C05849", "C05836", "C05838", "C05843", "C05841", "C05839", "C06042", "C05837", "C05842", "C05845", "C05846", "C05847", "C05848")
TRIM_CLUSTERS = ("C05628", "C05644", "C05645", "C05758", "C05769", "C05771",
                 "C05961", "C05767", "C05965", "C05968")


def read_rows(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def generate(db: Path, generated: Path, disc: str, trim: bool = False, free: bool = False, grow: bool = False, alloc: bool = False, callers: bool = False, free_signal: bool = False, record_table: bool = False, stream_record: bool = False, stream_buffer: bool = False, aligned: bool = False, stream_write: bool = False, file_stubs: bool = False) -> str:
    registry_path = generated / disc / "register_functions.cpp"
    registry = registry_path.read_text()
    registered = {int(pc, 16): symbol for symbol, pc in
                  re.findall(r"= (\w+); // 0x([0-9a-fA-F]+)\s*$", registry, re.M)}
    rows = read_rows(db / f"functions-{disc}.tsv")
    cluster_rows = {}
    callers = callers or free_signal
    stream_buffer = stream_buffer or stream_write
    stream_record = stream_record or stream_buffer
    record_table = record_table or stream_record
    alloc = alloc or callers or record_table or aligned
    grow = grow or alloc
    free = free or grow
    trim = trim or free
    selected = CLUSTERS + (TRIM_CLUSTERS if trim else ()) + (("C05627",) if free else ())
    if grow:
        selected += ("C05639",)
    if alloc:
        selected += ("C05640",)
    if callers:
        selected += ("C05637", "C05653")
    if free_signal:
        selected += ("C05638", "C05654")
    if record_table:
        selected += ("C05621", "C05643")
    if stream_record:
        selected += ("C05622", "C05624", "C05620")
    if stream_buffer:
        selected += ("C05634", "C05630", "C05802", "C05803")
    if aligned:
        selected += ("C05635", "C05636", "C06056")
    if stream_write:
        selected += ("C05694", "C05698")
    if file_stubs:
        selected += (*FILE_CLUSTERS, "C06053", "C06054", "C06055", "C06056", "C05541", "C05551", "C05550",
                     "C05602", "C05603", "C05604", "C05605", "C05614", "C05840", "C05844")
    for cluster in selected:
        found = [row for row in rows if row["cluster"] == cluster]
        if len(found) != 1:
            raise ValueError(f"{disc}: expected exactly one {cluster} function, got {len(found)}")
        cluster_rows[cluster] = found[0]

    wrapper = int(cluster_rows["C05652"]["addr"], 16)
    entry = int(cluster_rows["C05801"]["addr"], 16)
    end_heap = int(cluster_rows["C05766"]["addr"], 16)
    getter = int(cluster_rows["C06062"]["addr"], 16)
    entry_symbol = registered.get(entry)
    if not entry_symbol:
        raise ValueError(f"{disc}: C05801 entry {entry:#x} is not registered")
    entry_source = (generated / disc / f"{entry_symbol}.cpp").read_text()

    # The raw JAL's live continuation is its link PC (source + 8). Include the
    # generated registry owner for each continuation as well as each target.
    def direct_calls(source_body):
        return [(int(target, 16), int(source, 16), int(fallthrough, 16))
                 for target, source, fallthrough in re.findall(
                     r"dispatchGuestBranch\(rdram, ctx, 0x([0-9a-fA-F]+)u, "
                     r"0x([0-9a-fA-F]+)u, 0x([0-9a-fA-F]+)u, "
                     r"PS2Runtime::GuestBranchKind::DirectCall, \"JAL\"\)", source_body)]

    wrapper_symbol = registered.get(wrapper)
    if not wrapper_symbol:
        raise ValueError(f"{disc}: C05652 entry {wrapper:#x} is not registered")
    wrapper_source = (generated / disc / f"{wrapper_symbol}.cpp").read_text()
    if direct_calls(wrapper_source) != [(entry, wrapper + 0x20, wrapper + 0x28)]:
        raise ValueError(f"{disc}: C05652 dispatch to C05801 or its continuation changed")

    calls = direct_calls(entry_source)
    if len(calls) != 2:
        raise ValueError(f"{disc}: expected two direct JAL dispatches in C05801, found {len(calls)}")
    targets = {target for target, _, _ in calls}
    if targets != {end_heap, getter}:
        raise ValueError(f"{disc}: C05801 direct targets {sorted(targets)} do not match EndOfHeap/C06062")
    if any(fallthrough != source + 8 for _, source, fallthrough in calls):
        raise ValueError(f"{disc}: C05801 JAL link PC is not source PC + 8")

    # EndOfHeap is interior to the registered shared kernel FUN on these discs;
    # deliberately use that registry owner instead of the convenience wrapper file.
    binding_pcs = {wrapper, wrapper + 0x28, entry, end_heap, getter}
    binding_pcs.update(fallthrough for _, _, fallthrough in calls)
    if trim:
        trim_pcs = {cluster: int(cluster_rows[cluster]["addr"], 16) for cluster in TRIM_CLUSTERS}
        binding_pcs.update(trim_pcs.values())
        for source_cluster, sites in (
            ("C05628", ((0x28, "C05644"), (0x74, "C05652"), (0xa0, "C05652"),
                        (0xc0, "C05652"), (0x108, "C05645"), (0x140, "C05645"))),
            ("C05644", ((0x10, "C05758"), (0x48, "C05771"))),
        ):
            source_pc = trim_pcs[source_cluster]
            symbol = registered.get(source_pc)
            if not symbol:
                raise ValueError(f"{disc}: missing {source_cluster} entry")
            expected = [(int(cluster_rows[callee]["addr"], 16), source_pc + site, source_pc + site + 8)
                        for site, callee in sites]
            if direct_calls((generated / disc / f"{symbol}.cpp").read_text()) != expected:
                raise ValueError(f"{disc}: {source_cluster} heap dispatch shape changed")
            binding_pcs.update(link for _, _, link in expected)
    if free:
        free_pc = int(cluster_rows["C05627"]["addr"], 16)
        symbol = registered.get(free_pc)
        if not symbol:
            raise ValueError(f"{disc}: missing C05627 entry")
        source = (generated / disc / f"{symbol}.cpp").read_text()
        expected = [(trim_pcs["C05644"], free_pc + 0x1c, free_pc + 0x24),
                    (trim_pcs["C05628"], free_pc + 0xa8, free_pc + 0xb0)]
        unlock_symbol = registered[trim_pcs["C05645"]]
        if direct_calls(source) != expected or source.count(f"{unlock_symbol}(rdram, ctx, runtime); return;") != 2:
            raise ValueError(f"{disc}: C05627 heap dispatch or unlock tails changed")
        loop = free_pc + 0x290
        if not re.search(rf"case 0x{loop:x}u:", source, re.IGNORECASE):
            raise ValueError(f"{disc}: C05627 bin walk resume changed")
        binding_pcs.update((free_pc, loop, *(link for _, _, link in expected)))
    if grow:
        grow_pc = int(cluster_rows["C05639"]["addr"], 16)
        symbol = registered.get(grow_pc)
        if not symbol:
            raise ValueError(f"{disc}: missing C05639 entry")
        expected = [(wrapper, grow_pc + 0x9c, grow_pc + 0xa4),
                    (wrapper, grow_pc + 0x154, grow_pc + 0x15c),
                    (free_pc, grow_pc + 0x1ec, grow_pc + 0x1f4)]
        if direct_calls((generated / disc / f"{symbol}.cpp").read_text()) != expected:
            raise ValueError(f"{disc}: C05639 allocator growth dispatches changed")
        binding_pcs.update((grow_pc, *(link for _, _, link in expected)))
    if alloc:
        malloc_pc = int(cluster_rows["C05640"]["addr"], 16)
        symbol = registered.get(malloc_pc)
        if not symbol:
            raise ValueError(f"{disc}: missing C05640 entry")
        source = (generated / disc / f"{symbol}.cpp").read_text()
        calls = ((0x3c, trim_pcs["C05644"]), (0x5b0, grow_pc),
                 (0x618, trim_pcs["C05645"]), (0x6fc, trim_pcs["C05645"]))
        expected = [(target, malloc_pc + site, malloc_pc + site + 8) for site, target in calls]
        if direct_calls(source) != expected:
            raise ValueError(f"{disc}: C05640 allocator dispatches changed")
        resumes = [malloc_pc + offset for offset in (0x130, 0x358, 0x3f0, 0x440, 0x430, 0x4c0, 0x420, 0x518)]
        for resume in resumes:
            if not re.search(rf"case 0x{resume:x}u:", source, re.IGNORECASE):
                raise ValueError(f"{disc}: C05640 allocator resume changed at {resume:#x}")
        binding_pcs.update((malloc_pc, *resumes, *(link for _, _, link in expected)))
    if callers:
        malloc_wrapper = int(cluster_rows["C05637"]["addr"], 16)
        buffer_init = int(cluster_rows["C05653"]["addr"], 16)
        for pc, sites, resumes in (
            (malloc_wrapper, ((0x1c, trim_pcs["C05644"]), (0x28, malloc_pc), (0x34, trim_pcs["C05645"])), ()),
            (buffer_init, ((0x1c, malloc_pc),), (0x40,)),
        ):
            symbol = registered.get(pc)
            if not symbol:
                raise ValueError(f"{disc}: missing allocator caller entry at {pc:#x}")
            source = (generated / disc / f"{symbol}.cpp").read_text()
            expected = [(target, pc + site, pc + site + 8) for site, target in sites]
            if direct_calls(source) != expected:
                raise ValueError(f"{disc}: allocator caller dispatch shape changed at {pc:#x}")
            for offset in resumes:
                if not re.search(rf"case 0x{pc + offset:x}u:", source, re.IGNORECASE):
                    raise ValueError(f"{disc}: allocator caller resume changed at {pc + offset:#x}")
            binding_pcs.update((pc, *(pc + offset for offset in resumes), *(link for _, _, link in expected)))
    if free_signal:
        free_wrapper = int(cluster_rows["C05638"]["addr"], 16)
        signal_slot = int(cluster_rows["C05654"]["addr"], 16)
        for pc, sites in (
            (free_wrapper, ((0x1c, trim_pcs["C05644"]), (0x28, free_pc))),
            (signal_slot, ((0x44, buffer_init),)),
        ):
            symbol = registered.get(pc)
            if not symbol:
                raise ValueError(f"{disc}: missing free or signal entry at {pc:#x}")
            source = (generated / disc / f"{symbol}.cpp").read_text()
            expected = [(target, pc + site, pc + site + 8) for site, target in sites]
            if direct_calls(source) != expected:
                raise ValueError(f"{disc}: free or signal dispatch shape changed at {pc:#x}")
            if pc == free_wrapper and f"{registered[trim_pcs['C05645']]}(rdram, ctx, runtime); return;" not in source:
                raise ValueError(f"{disc}: C05638 unlock tail changed")
            binding_pcs.update((pc, *(link for _, _, link in expected)))
    if record_table:
        table_pc = int(cluster_rows["C05621"]["addr"], 16)
        memset_pc = int(cluster_rows["C05643"]["addr"], 16)
        table_symbol = registered.get(table_pc)
        memset_symbol = registered.get(memset_pc)
        if not table_symbol or not memset_symbol:
            raise ValueError(f"{disc}: missing record table or memset entry")
        expected = [(malloc_pc, table_pc + 0x2c, table_pc + 0x34),
                    (memset_pc, table_pc + 0x54, table_pc + 0x5c)]
        if direct_calls((generated / disc / f"{table_symbol}.cpp").read_text()) != expected:
            raise ValueError(f"{disc}: C05621 dispatch shape changed")
        memset_source = (generated / disc / f"{memset_symbol}.cpp").read_text()
        resumes = [memset_pc + offset for offset in (0x3c, 0x60, 0x9c)]
        for resume in resumes:
            if not re.search(rf"case 0x{resume:x}u:", memset_source, re.IGNORECASE):
                raise ValueError(f"{disc}: C05643 resume changed at {resume:#x}")
        binding_pcs.update((table_pc, memset_pc, *resumes, *(link for _, _, link in expected)))
    if stream_record:
        stream_pc = int(cluster_rows["C05622"]["addr"], 16)
        sinit_pc = int(cluster_rows["C05624"]["addr"], 16)
        std_pc = int(cluster_rows["C05620"]["addr"], 16)
        if std_pc not in registered:
            raise ValueError(f"{disc}: missing C05620 stdio initializer")
        binding_pcs.add(std_pc)
        for pc, sites, resumes in (
            (stream_pc, ((0x24, sinit_pc), (0x78, table_pc)), (0x30, 0x40)),
            (sinit_pc, ((0x38, std_pc), (0x4c, std_pc), (0x60, std_pc)), ()),
        ):
            symbol = registered.get(pc)
            if not symbol:
                raise ValueError(f"{disc}: missing stream reservation caller at {pc:#x}")
            source = (generated / disc / f"{symbol}.cpp").read_text()
            expected = [(target, pc + site, pc + site + 8) for site, target in sites]
            if direct_calls(source) != expected:
                raise ValueError(f"{disc}: stream reservation dispatch shape changed at {pc:#x}")
            for offset in resumes:
                if not re.search(rf"case 0x{pc + offset:x}u:", source, re.IGNORECASE):
                    raise ValueError(f"{disc}: stream reservation resume changed at {pc + offset:#x}")
            binding_pcs.update((pc, *(pc + offset for offset in resumes), *(link for _, _, link in expected)))
    if stream_buffer:
        buffer_pc = int(cluster_rows["C05634"]["addr"], 16)
        status_pc = int(cluster_rows["C05630"]["addr"], 16)
        tty_pc = int(cluster_rows["C05802"]["addr"], 16)
        status_leaf_pc = int(cluster_rows["C05803"]["addr"], 16)
        binding_pcs.update((tty_pc, status_leaf_pc))
        for pc, sites in (
            (buffer_pc, ((0x50, status_pc), (0xc0, malloc_pc), (0x120, tty_pc))),
            (status_pc, ((0x24, status_leaf_pc),)),
        ):
            symbol = registered.get(pc)
            if not symbol:
                raise ValueError(f"{disc}: missing stream-buffer closure at {pc:#x}")
            source = (generated / disc / f"{symbol}.cpp").read_text()
            expected = [(target, pc + site, pc + site + 8) for site, target in sites]
            if direct_calls(source) != expected:
                raise ValueError(f"{disc}: stream-buffer dispatch shape changed at {pc:#x}")
            binding_pcs.update((pc, *(link for _, _, link in expected)))
    if aligned:
        alignment_wrapper = int(cluster_rows["C05635"]["addr"], 16)
        memalign_pc = int(cluster_rows["C05636"]["addr"], 16)
        umod_pc = int(cluster_rows["C06056"]["addr"], 16)
        umod_source = (generated / disc / f"{registered[umod_pc]}.cpp").read_text()
        umod_table = find_umod_table(umod_source, umod_pc, disc)
        binding_pcs.add(umod_pc)
        for pc, sites in (
            (alignment_wrapper, ((0x24, trim_pcs["C05644"]), (0x34, memalign_pc), (0x40, trim_pcs["C05645"]))),
            (memalign_pc, ((0x84, malloc_pc), (0x9c, trim_pcs["C05644"]), (0xac, umod_pc),
                           (0x120, free_pc), (0x194, free_pc), (0x19c, trim_pcs["C05645"]))),
        ):
            symbol = registered.get(pc)
            if not symbol:
                raise ValueError(f"{disc}: missing aligned-allocation entry at {pc:#x}")
            source = (generated / disc / f"{symbol}.cpp").read_text()
            expected = [(target, pc + site, pc + site + 8) for site, target in sites]
            if direct_calls(source) != expected:
                raise ValueError(f"{disc}: aligned-allocation dispatch shape changed at {pc:#x}")
            if pc == memalign_pc and f"{registered[malloc_pc]}(rdram, ctx, runtime); return;" not in source:
                raise ValueError(f"{disc}: C05636 malloc tail changed")
            binding_pcs.update((pc, *(link for _, _, link in expected)))
    if stream_write:
        write_pc = int(cluster_rows["C05694"]["addr"], 16)
        mode_pc = int(cluster_rows["C05698"]["addr"], 16)
        symbol = registered.get(write_pc)
        if not symbol or mode_pc not in registered:
            raise ValueError(f"{disc}: missing stream write setup or mode parser")
        expected = [(sinit_pc, write_pc + 0x38, write_pc + 0x40),
                    (free_pc, write_pc + 0x7c, write_pc + 0x84),
                    (buffer_pc, write_pc + 0xb8, write_pc + 0xc0)]
        if direct_calls((generated / disc / f"{symbol}.cpp").read_text()) != expected:
            raise ValueError(f"{disc}: C05694 dispatch shape changed")
        binding_pcs.update((write_pc, mode_pc, *(link for _, _, link in expected)))
    if file_stubs:
        file_pcs = {cluster: int(cluster_rows[cluster]["addr"], 16) for cluster in FILE_CLUSTERS}
        if any(pc not in registered for pc in file_pcs.values()):
            raise ValueError(f"{disc}: missing file-stub entry")
        binding_pcs.update(pc for cluster, pc in file_pcs.items() if cluster not in ("C05832", "C05849"))
        memory_callback = file_pcs["C05841"] + 0xd18
        memory_entries = {memory_callback + offset for offset in (0, 0x14, 0x4c)}
        if memory_entries - registered.keys():
            raise ValueError(f"{disc}: incomplete diagnostic memory callback")
        binding_pcs.update(memory_entries)
        binding_pcs.update(pc for pc in registered if file_pcs["C05841"] <= pc < memory_callback)
        diagnostic_symbol = registered[file_pcs["C05841"]]
        diagnostic_float = ("C05541", "C05551", "C05550", "C05602", "C05603", "C05604", "C05605", "C05614")
        diagnostic_float_pcs = {cluster: int(cluster_rows[cluster]["addr"], 16) for cluster in diagnostic_float}
        binding_pcs.update(diagnostic_float_pcs.values())
        float_output_pc = int(cluster_rows["C05840"]["addr"], 16)
        float_args_pc = int(cluster_rows["C05844"]["addr"], 16)
        pending = [float_output_pc, float_args_pc]
        visited = {file_pcs["C05841"]}
        while pending:
            pc = pending.pop()
            if pc in visited:
                continue
            visited.add(pc)
            binding_pcs.add(pc)
            body = (generated / disc / f"{registered[pc]}.cpp").read_text()
            pending.extend(target for target, _, _ in direct_calls(body) if target not in visited)
        diagnostic_sdiv = int(cluster_rows["C06053"]["addr"], 16)
        diagnostic_smod = int(cluster_rows["C06054"]["addr"], 16)
        binding_pcs.update((diagnostic_sdiv, diagnostic_smod))
        diagnostic_sdiv_source = (generated / disc / f"{registered[diagnostic_sdiv]}.cpp").read_text()
        diagnostic_smod_source = (generated / disc / f"{registered[diagnostic_smod]}.cpp").read_text()
        diagnostic_sdiv_table = find_normalization_table(
            diagnostic_sdiv_source, diagnostic_sdiv, disc, ((0x134, 0x13c), (0x28c, 0x294), (0x4bc, 0x4c4)))
        diagnostic_smod_table = find_normalization_table(
            diagnostic_smod_source, diagnostic_smod, disc, ((0x134, 0x13c), (0x1cc, 0x1d4), (0x424, 0x42c)))
        diagnostic_udiv = int(cluster_rows["C06055"]["addr"], 16)
        diagnostic_umod = int(cluster_rows["C06056"]["addr"], 16)
        binding_pcs.update((diagnostic_udiv, diagnostic_umod))
        diagnostic_udiv_source = (generated / disc / f"{registered[diagnostic_udiv]}.cpp").read_text()
        diagnostic_umod_source = (generated / disc / f"{registered[diagnostic_umod]}.cpp").read_text()
        diagnostic_udiv_table = find_normalization_table(
            diagnostic_udiv_source, diagnostic_udiv, disc, ((0x64, 0x6c), (0x1bc, 0x1c4), (0x3ec, 0x3f4)))
        diagnostic_umod_table = find_umod_table(diagnostic_umod_source, diagnostic_umod, disc)
        for caller, site, target in (
            ("C05798", 0x08, getter),
            ("C05646", 0x28, file_pcs["C05798"]),
            ("C05704", 0x28, file_pcs["C05800"]),
            ("C05695", 0x20, file_pcs["C05799"]),
            ("C05666", 0x1c, file_pcs["C05704"]),
            ("C05834", 0x78, file_pcs["C05831"]),
        ):
            pc = file_pcs[caller]
            stock = (generated / disc / f"{registered[pc]}.cpp").read_text()
            if direct_calls(stock) != [(target, pc + site, pc + site + 8)]:
                raise ValueError(f"{disc}: {caller} dispatch shape changed")
            binding_pcs.add(pc + site + 8)
        for caller, sites in (
            ("C06032", ((0x30, "C05790"),)),
            ("C06034", ((0x1c, "C05790"),)),
            ("C06035", ((0x10, "C05790"),)),
            ("C06039", ((0x20, "C05790"),)),
            ("C06038", ((0x20, "C05790"),)),
            ("C05838", ((0x10, "C05836"),)),
            ("C05843", ((0x10, "C05838"),)),
            ("C05849", ((0x30, "C05959"), (0x54, "C05841"), (0x64, "C05960"))),
            ("C05845", ((0x24, "C05841"),)),
            ("C05846", ((0x34, "C05841"),)),
            ("C05847", ((0x1c, "C05959"), (0x40, "C05841"), (0x50, "C05960"))),
            ("C05848", ((0x30, "C05959"), (0x54, "C05841"), (0x64, "C05960"))),
            ("C05833", ((0x48, "C05959"), (0xe4, "C06034"), (0x100, "C05960"),
                        (0x124, "C06035"), (0x140, "C05960"))),
            ("C05835", ((0x14, "C05776"), (0x2c, "C06032"), (0x98, "C05829"))),
            ("C05664", ((0x1c, "C05725"),)),
            ("C05665", ((0x38, "C05704"), (0x58, "C05693"))),
            ("C05693", ((0x28, "C05796"),)),
            ("C05796", ((0x38, "C05835"), (0x50, "C05833"))),
            ("C05725", ((0x28, "C05797"),)),
            ("C05797", ((0x30, "C05835"), (0x48, "C05834"))),
        ):
            pc = file_pcs[caller]
            stock = (generated / disc / f"{registered[pc]}.cpp").read_text()
            expected = [(file_pcs[target], pc + site, pc + site + 8) for site, target in sites]
            if direct_calls(stock) != expected:
                raise ValueError(f"{disc}: {caller} terminal-open dispatch shape changed")
            binding_pcs.update(link for _, _, link in expected)
        callback_pc = file_pcs["C05832"]
        callback_body = (generated / disc / f"{registered[callback_pc]}.cpp").read_text()
        callback_calls = ((0x64, "C05849"), (0x7c, "C06038"), (0x94, "C05849"),
                          (0xe8, "C05830"), (0x118, "C06039"), (0x130, "C05849"), (0x170, "C05849"))
        expected = [(file_pcs[target], callback_pc + site, callback_pc + site + 8)
                    for site, target in callback_calls]
        if direct_calls(callback_body) != expected:
            raise ValueError(f"{disc}: C05832 callback dispatch shape changed")
        binding_pcs.update(link for _, _, link in expected)
        read_pc = file_pcs["C05834"]
        read_end = int(cluster_rows["C05834"]["end"], 16)
        # The generated empty-ring resume is a separate body. Bind the
        # split entries it can return to after the next byte arrives.
        binding_pcs.update(pc for pc in registered if read_pc < pc < read_end)
        for cluster in ("C05829", "C05830", "C05831"):
            pc = file_pcs[cluster]
            stock = (generated / disc / f"{registered[pc]}.cpp").read_text()
            if direct_calls(stock):
                raise ValueError(f"{disc}: unexpected dispatch in {cluster}")
    missing = sorted(pc for pc in binding_pcs if pc not in registered)
    if missing:
        raise ValueError(f"{disc}: missing registered entry/continuation closures: " +
                         ", ".join(f"{pc:#x}" for pc in missing))
    symbols = {registered[pc] for pc in binding_pcs}
    # A registered body can end in a direct C++ tail call to an interior
    # generated helper (notably EndOfHeap's shared-kernel wrapper). Pull in
    # those named bodies recursively; they are implementation dependencies,
    # not guest dispatch PCs and therefore do not get binding-table entries.
    pending = list(symbols)
    while pending:
        symbol = pending.pop()
        source = (generated / disc / f"{symbol}.cpp").read_text()
        callees = set(re.findall(r"\b(FUN_[0-9a-fA-F]+_0x[0-9a-fA-F]+)\s*\(", source))
        for callee in callees - symbols:
            callee_path = generated / disc / f"{callee}.cpp"
            if not callee_path.exists():
                raise ValueError(f"{disc}: generated body {symbol} calls missing {callee}")
            symbols.add(callee)
            pending.append(callee)
    symbols = sorted(symbols)
    aliases = {symbol: f"c05801_stock_{disc.replace('-', '_')}_{symbol.rsplit('_0x', 1)[-1]}"
               for symbol in symbols}

    # The effective address column is the actual LW target for C06062's delay slot.
    errno_pointer_word = int(cluster_rows["C06062"]["data"], 16)
    shared_errno_word = int(cluster_rows["C05652"]["data"], 16)
    out = ["// Generated by tools/gen_c05801_stock.py; do not edit."]
    if file_stubs:
        out.append("static bool diagnosticDirectiveProof = false;")
        out.append("static bool diagnosticRadixProof = false;")
        out.append("static bool diagnosticTextProof = false;")
        out.append("static bool diagnosticPaddingProof = false;")
        out.append("static bool diagnosticEmissionProof = false;")
        out.append("static bool diagnosticFloatCallProof = false;")
    for symbol in symbols:
        out.append(f"#define {symbol} {aliases[symbol]}")
    for symbol in symbols:
        if file_stubs and symbol == diagnostic_symbol:
            source = (generated / disc / f"{symbol}.cpp").read_text()
            float_call_pc = file_pcs["C05841"] + 0x588
            float_call_marker = f"\n    // 0x{float_call_pc:x}:"
            if source.count(float_call_marker) != 1:
                raise ValueError(f"{disc}: diagnostic float call boundary changed")
            source = source.replace(float_call_marker,
                                    f"\n    if (diagnosticFloatCallProof) {{ ctx->pc = 0x{float_call_pc:x}u; return; }}"
                                    + float_call_marker, 1)
            parser_exits = (0x1c4, 0x278, 0x2a4, 0x364, 0x47c, 0x540, 0x5a4, 0x6e8, 0x720, 0x7cc, 0xcac)
            for offset in parser_exits:
                pc = file_pcs["C05841"] + offset
                marker = f"\n    // 0x{pc:x}:"
                cut = f"\n    if (diagnosticDirectiveProof) {{ ctx->pc = 0x{pc:x}u; return; }}"
                if source.count(marker) != 1:
                    raise ValueError(f"{disc}: diagnostic parser cut {pc:#x} has no unique instruction")
                source = source.replace(marker, cut + marker, 1)
            radix_pc = file_pcs["C05841"] + 0x800
            radix_marker = f"\n    // 0x{radix_pc:x}:"
            if source.count(radix_marker) != 1:
                raise ValueError(f"{disc}: diagnostic radix cut {radix_pc:#x} has no unique instruction")
            source = source.replace(radix_marker, f"\n    if (diagnosticRadixProof || diagnosticTextProof) {{ ctx->pc = 0x{radix_pc:x}u; return; }}"
                                    + radix_marker, 1)
            for offset in (0x5b4, 0xca8):
                pc = file_pcs["C05841"] + offset
                marker = f"\n    // 0x{pc:x}:"
                if source.count(marker) != 1:
                    raise ValueError(f"{disc}: diagnostic text cut {pc:#x} has no unique instruction")
                source = source.replace(marker, f"\n    if (diagnosticTextProof) {{ ctx->pc = 0x{pc:x}u; return; }}" + marker, 1)
            padding_exits = (0x59c, 0x8a0, 0x8f0, 0x920, 0x958, 0x9bc, 0xa18, 0xa68,
                             0xac8, 0xb08, 0xb38, 0xb88, 0xbe8, 0xc28, 0xc58, 0xcac)
            for offset in padding_exits:
                pc = file_pcs["C05841"] + offset
                marker = f"\n    // 0x{pc:x}:"
                if source.count(marker) != 1:
                    raise ValueError(f"{disc}: diagnostic padding cut {pc:#x} has no unique instruction")
                source = source.replace(marker, f"\n    if (diagnosticPaddingProof) {{ ctx->pc = 0x{pc:x}u; return; }}" + marker, 1)
            emission_pc = file_pcs["C05841"] + 0xcac
            emission_marker = f"\n    // 0x{emission_pc:x}:"
            source = source.replace(emission_marker, f"\n    if (diagnosticEmissionProof) {{ ctx->pc = 0x{emission_pc:x}u; return; }}"
                                    + emission_marker, 1)
            out.append(source)
        else:
            out.append(f'#include "{symbol}.cpp"')
    for symbol in reversed(symbols):
        out.append(f"#undef {symbol}")
    if trim:
        signal_wrapper = f"SignalSema_0x{trim_pcs['C05769']:x}"
        if not (generated / disc / f"{signal_wrapper}.cpp").is_file():
            raise ValueError(f"{disc}: missing generated syscall wrapper {signal_wrapper}.cpp")
        out.append(f'#include "{signal_wrapper}.cpp"')
    out += ["GA2_BEGIN_DISC_NS", "static const C05801StockBinding kC05801StockBindings[] = {"]
    for pc in sorted(binding_pcs):
        if pc == wrapper:
            purpose = "C05652 entry"
        elif pc == entry:
            purpose = "C05801 entry"
        elif pc in targets:
            purpose = "registered JAL target"
        else:
            purpose = "live JAL return/continuation closure"
        out.append(f"    {{0x{pc:08x}u, &{aliases[registered[pc]]}}}, // {purpose}")
    out += ["};", f"static constexpr uint32_t kC05801StockEntry = 0x{entry:08x}u;",
            f"static constexpr uint32_t kC05652StockEntry = 0x{wrapper:08x}u;",
            f"static constexpr uint32_t kC05652SharedErrnoWord = 0x{shared_errno_word:08x}u;",
            f"static constexpr uint32_t kC05801ErrnoPointerWord = 0x{errno_pointer_word:08x}u;"]
    if trim:
        data = read_rows(db / f"data-{disc}.tsv")
        state = int(next(row["addr"] for row in data if row["global"] == "D01234"), 16)
        out += [f"static constexpr uint32_t kC05628StockEntry = 0x{trim_pcs['C05628']:08x}u;",
                f"static constexpr uint32_t kC05628AllocatorState = 0x{state:08x}u;"]
    if free:
        out.append(f"static constexpr uint32_t kC05627StockEntry = 0x{free_pc:08x}u;")
    if grow:
        out.append(f"static constexpr uint32_t kC05639StockEntry = 0x{grow_pc:08x}u;")
    if alloc:
        out.append(f"static constexpr uint32_t kC05640StockEntry = 0x{malloc_pc:08x}u;")
    if callers:
        out += [f"static constexpr uint32_t kC05637StockEntry = 0x{malloc_wrapper:08x}u;",
                f"static constexpr uint32_t kC05653StockEntry = 0x{buffer_init:08x}u;"]
    if free_signal:
        out += [f"static constexpr uint32_t kC05638StockEntry = 0x{free_wrapper:08x}u;",
                f"static constexpr uint32_t kC05654StockEntry = 0x{signal_slot:08x}u;"]
    if record_table:
        out += [f"static constexpr uint32_t kC05621StockEntry = 0x{table_pc:08x}u;",
                f"static constexpr uint32_t kC05643StockEntry = 0x{memset_pc:08x}u;"]
    if stream_record:
        out.append(f"static constexpr uint32_t kC05622StockEntry = 0x{stream_pc:08x}u;")
    if stream_buffer:
        out.append(f"static constexpr uint32_t kC05634StockEntry = 0x{buffer_pc:08x}u;")
    if aligned:
        out += [f"static constexpr uint32_t kC05635StockEntry = 0x{alignment_wrapper:08x}u;",
                f"static constexpr uint32_t kC05636StockEntry = 0x{memalign_pc:08x}u;",
                f"static constexpr uint32_t kC06056StockTable = 0x{umod_table:08x}u;"]
    if stream_write:
        out += [f"static constexpr uint32_t kC05694StockEntry = 0x{write_pc:08x}u;",
                f"static constexpr uint32_t kC05698StockEntry = 0x{mode_pc:08x}u;"]
    if file_stubs:
        out.append(f"static constexpr auto kTerminalStockCallback = &{aliases[registered[callback_pc]]};")
        out.append(f"static constexpr auto kTerminalStockDiagnostic = &{aliases[registered[file_pcs['C05849']]]};")
        out.append(f"static constexpr auto kTerminalStockMemory = &{aliases[registered[memory_callback]]};")
        out.append(f"static constexpr auto kTerminalStockDirective = &{aliases[diagnostic_symbol]};")
        out.append(f"static constexpr uint32_t kTerminalStockFloatOutput = 0x{float_output_pc:08x}u;")
        out.append(f"static constexpr uint32_t kTerminalStockFloatArgs = 0x{float_args_pc:08x}u;")
        out.append(f"static constexpr auto kTerminalStockExtend = &{aliases[registered[diagnostic_float_pcs['C05541']]]};")
        out.append(f"static constexpr auto kTerminalStockTruncate = &{aliases[registered[diagnostic_float_pcs['C05551']]]};")
        out += [f"static constexpr auto kTerminalStockSignedQuotient = &{aliases[registered[diagnostic_sdiv]]};",
                f"static constexpr auto kTerminalStockSignedRemainder = &{aliases[registered[diagnostic_smod]]};",
                f"static constexpr uint32_t kTerminalStockSignedQuotientEntry = 0x{diagnostic_sdiv:08x}u;",
                f"static constexpr uint32_t kTerminalStockSignedRemainderEntry = 0x{diagnostic_smod:08x}u;",
                f"static constexpr uint32_t kTerminalStockSignedQuotientTable = 0x{diagnostic_sdiv_table:08x}u;",
                f"static constexpr uint32_t kTerminalStockSignedRemainderTable = 0x{diagnostic_smod_table:08x}u;"]
        out += [f"static constexpr auto kTerminalStockQuotient = &{aliases[registered[diagnostic_udiv]]};",
                f"static constexpr auto kTerminalStockRemainder = &{aliases[registered[diagnostic_umod]]};",
                f"static constexpr uint32_t kTerminalStockQuotientTable = 0x{diagnostic_udiv_table:08x}u;",
                f"static constexpr uint32_t kTerminalStockRemainderTable = 0x{diagnostic_umod_table:08x}u;"]
        out.extend(f"static constexpr uint32_t k{cluster}StockEntry = 0x{pc:08x}u;"
                   for cluster, pc in file_pcs.items())
    out.append("GA2_END_DISC_NS")
    return "\n".join(out) + "\n"


def find_normalization_table(source: str, entry: int, disc: str, sites) -> int:
    words = {int(pc, 16): int(raw, 16) for pc, raw in
             re.findall(r"// (0x[0-9a-f]+): (0x[0-9a-f]+)", source, re.I)}
    tables = set()
    for lui_offset, byte_offset in sites:
        high, byte = words[entry + lui_offset], words[entry + byte_offset]
        if high >> 26 != 15 or byte >> 26 != 36:
            raise ValueError(f"{disc}: normalization lookup changed at {entry:#x}+{lui_offset:#x}")
        displacement = ((byte & 0xffff) ^ 0x8000) - 0x8000
        tables.add(((high & 0xffff) << 16) + displacement)
    (table,) = tables
    return table


def find_umod_table(source: str, entry: int, disc: str) -> int:
    words = {int(pc, 16): int(raw, 16) for pc, raw in
             re.findall(r"// (0x[0-9a-f]+): (0x[0-9a-f]+)", source, re.I)}
    tables = set()
    for lui_offset, byte_offset in ((0x6c, 0x74), (0x104, 0x10c), (0x35c, 0x364)):
        high, byte = words[entry + lui_offset], words[entry + byte_offset]
        if high >> 26 != 15 or byte >> 26 != 36:
            raise ValueError(f"{disc}: C06056 normalization lookup changed")
        displacement = ((byte & 0xffff) ^ 0x8000) - 0x8000
        tables.add(((high & 0xffff) << 16) + displacement)
    (table,) = tables
    return table


def generate_umod(db: Path, generated: Path, disc: str) -> str:
    root = generated / disc
    rows = read_rows(db / f"functions-{disc}.tsv")
    (row,) = (row for row in rows if row["cluster"] == "C06056")
    entry = int(row["addr"], 16)
    registry = (root / "register_functions.cpp").read_text()
    registered = {int(pc, 16): symbol for symbol, pc in
                  re.findall(r"= (\w+); // 0x([0-9a-fA-F]+)\s*$", registry, re.M)}
    symbol = registered[entry]
    source = (root / f"{symbol}.cpp").read_text()
    table = find_umod_table(source, entry, disc)
    return "\n".join((
        f"#define {symbol} c06056_stock_entry",
        f'#include "{symbol}.cpp"',
        f"#undef {symbol}",
        "GA2_BEGIN_DISC_NS",
        f"static constexpr uint32_t kC06056StockEntry = 0x{entry:08x}u;",
        f"static constexpr uint32_t kC06056StockTable = 0x{table:08x}u;",
        "GA2_END_DISC_NS",
        "",
    ))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--db", type=Path, required=True)
    parser.add_argument("--generated", type=Path, required=True)
    parser.add_argument("--disc", required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--trim", action="store_true")
    parser.add_argument("--free", action="store_true")
    parser.add_argument("--grow", action="store_true")
    parser.add_argument("--alloc", action="store_true")
    parser.add_argument("--callers", action="store_true")
    parser.add_argument("--free-signal", action="store_true")
    parser.add_argument("--record-table", action="store_true")
    parser.add_argument("--stream-record", action="store_true")
    parser.add_argument("--stream-buffer", action="store_true")
    parser.add_argument("--umod", action="store_true")
    parser.add_argument("--aligned", action="store_true")
    parser.add_argument("--stream-write", action="store_true")
    parser.add_argument("--file-stubs", action="store_true")
    args = parser.parse_args()
    if args.umod:
        content = generate_umod(args.db, args.generated, args.disc)
    else:
        content = generate(args.db, args.generated, args.disc, args.trim, args.free, args.grow, args.alloc, args.callers, args.free_signal, args.record_table, args.stream_record, args.stream_buffer, args.aligned, args.stream_write, args.file_stubs)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if not args.out.exists() or args.out.read_text() != content:
        temp = args.out.with_suffix(".tmp")
        temp.write_text(content)
        temp.replace(args.out)


if __name__ == "__main__":
    main()
