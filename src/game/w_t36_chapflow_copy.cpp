// t36: copy and fill construction of ChapFlowData records (common/repalloc.h; label RA_ChapFlowData; Ghidra file
// gap/game/scream_to_end_06). A record is 0x38 bytes: two words and three vectors (+0xc, +0x1c, +0x2c; begin, end,
// capacity) whose elements are copied through C06550.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/w_t36_regs.h"
#include "ga2/w_t36_readable.h"
#include "../common/heap_words.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    constexpr uint32_t hi16(uint32_t address) { return (address + 0x8000u) >> 16; }
}
// orig zettai 0x00291f30, mugen-1 0x002ae3e0, mugen-2 0x00293a40, eigou-1 0x002bc428, eigou-2 0x002af460; cluster C06544
// uninitialized_copy of the ChapFlowData records [first, last) to dest (each record: the two leading words, then three vectors of 0x24 byte elements reallocated and copied through C06550); returns the destination cursor.
gptr<void> Game_ChapFlowDataUninitCopy_C06544(uint64_t first, uint64_t last, uint64_t dest)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_ChapFlowDataUninitCopy_C06544;
    // Plain C++: uninitialized_copy of ChapFlowData records [first, last) (RA_ChapFlowData): each record's three vectors are reallocated and their elements copied.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto copyRecord = [&](uint32_t to, uint32_t from) {
            // a record: two words, then three vectors (+0xc, +0x1c, +0x2c) of 0x24 byte elements, each copied into a fresh
            // repalloc buffer (RA_ChapFlowData)
            rd::st32(to, rd::ld32(from));
            rd::st32(to + 4u, rd::ld32(from + 4u));
            for (const uint32_t v : {0x0cu, 0x1cu, 0x2cu})
            {
                rd::st32(to + v, 0u);
                rd::st32(to + v + 4u, 0u);
                rd::st32(to + v + 8u, 0u);
                const uint32_t words = static_cast<uint32_t>(static_cast<int32_t>(rd::ld32(from + v + 4u) - rd::ld32(from + v)) >> 2);
                const uint32_t buffer =
                    words * 0x38e38e39u == 0u
                        ? 0u
                        : C00022(gptr<void>(kData_Heap_Default), words << 2, 0x10u,
                                 gptr<const char>(rd::ld32(kData_Label_ChapFlowData)), gptr<const char>(kData_File_Repalloc_2e4560),
                                 0x7bu).addr;
                rd::st32(to + v, buffer);
                rd::st32(to + v + 4u, buffer);
                rd::st32(to + v + 8u, buffer + words * 4u);
                uint32_t dest = buffer;
                for (uint32_t element = rd::ld32(from + v); element != rd::ld32(from + v + 4u); element += 0x24u, dest += 0x24u)
                    if (dest)
                        rd::moveBytes(dest, element, 0x24u);
                rd::st32(to + v + 4u, dest);
            }
        };
        for (uint32_t from = static_cast<uint32_t>(first), to = static_cast<uint32_t>(dest); ; from += 0x38u, to += 0x38u)
        {
            if (from == static_cast<uint32_t>(last))
                return gptr<void>(to);
            if (to)
                copyRecord(to, from);
        }
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, first);
    r.arg(a1, last);
    r.arg(a2, dest);
    const uint32_t frame = r.enter(144u);
    r.save(frame, s6, 0x70u);
    r.put(s6, r.get(a0));
    r.save(frame, s8, 0x80u);
    r.put(s8, r.get(a1));
    r.save(frame, s5, 0x68u);
    r.put(s5, r.get(a2));
    r.save(frame, s0, 0x40u);
    r.save(frame, s1, 0x48u);
    r.save(frame, s2, 0x50u);
    r.save(frame, s3, 0x58u);
    r.save(frame, s4, 0x60u);
    r.save(frame, s7, 0x78u);
    { const bool taken = r.get(s6) == r.get(s8); r.save(frame, ra, 0x88u); if (taken) { goto L_230; } }
    r.put(s7, lui(0x38e3u));
    r.put(s7, r.get(s7) | 0x8e39u);
L_48:
    { const bool taken = r.get(s5) == 0u; r.putw(s0, r.w(s5) + 0x8u); if (taken) { goto L_224; } }
    r.putw(s3, r.w(s6) + 0x8u);
    r.put(a0, lw(r.w(s6)));
    r.put(v1, lw(r.w(s3)+4u));
    r.put(v0, lw(r.w(s3)+8u));
    st(r.w(s5), r.get(a0));
    r.putw(v0, r.w(v0) - r.w(v1));
    st(r.w(s0)+4u, r.get(zero));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.put(v1, lw(r.w(s6)+4u));
    r.mult(s1, r.get(v0), r.get(s7));
    st(r.w(s0)+8u, r.get(zero));
    st(r.w(s5)+4u, r.get(v1));
    { const bool taken = r.get(s1) == 0u; st(r.w(s0)+12u, r.get(zero)); if (taken) { goto L_b8; } }
    r.put(v1, lui(hi16(kData_Label_ChapFlowData)));
    r.putw(a1, r.w(v0) << 2);
    r.put(a3, lw(kData_Label_ChapFlowData));
    r.put(v1, lui(hi16(kData_File_Repalloc_2e4560)));
    r.put(v0, lui(hi16(kData_Heap_Default)));
    r.put(t0, sx(kData_File_Repalloc_2e4560));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0xa8u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(v1, r.get(v0)); goto L_bc;
L_b8:
    r.put(v1, r.get(zero));
L_bc:
    r.putw(v0, r.w(s1) << 3);
    st(r.w(s0)+4u, r.get(v1));
    r.putw(v0, r.w(v0) + r.w(s1));
    st(r.w(s0)+8u, r.get(v1));
    r.putw(v0, r.w(v0) << 2);
    r.put(a2, r.get(v1));
    r.putw(v0, r.w(v1) + r.w(v0));
    r.put(a3, r.get(zero));
    st(r.w(s0)+12u, r.get(v0));
    r.putw(s4, r.w(s6) + 0x18u);
    ::ga2::store<uint32_t>(frame + 16u, static_cast<uint32_t>(r.get(v1)));
    r.putw(s2, r.w(s5) + 0x18u);
    r.put(a1, lw(r.w(s3)+8u));
    r.put(a0, lw(r.w(s3)+4u));
    r.jal(0xf0u, kAddr_Game_UninitCopyRecords24_C06550);
    { const auto p = Game_UninitCopyRecords24_C06550(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    st(r.w(s0)+8u, r.get(v0));
    r.put(v0, lw(r.w(s4)+8u));
    r.put(v1, lw(r.w(s4)+4u));
    st(r.w(s2)+4u, r.get(zero));
    r.putw(v0, r.w(v0) - r.w(v1));
    st(r.w(s2)+8u, r.get(zero));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(s0, r.get(v0), r.get(s7));
    { const bool taken = r.get(s0) == 0u; st(r.w(s2)+12u, r.get(zero)); if (taken) { goto L_150; } }
    r.put(v1, lui(hi16(kData_Label_ChapFlowData)));
    r.putw(a1, r.w(v0) << 2);
    r.put(a3, lw(kData_Label_ChapFlowData));
    r.put(v1, lui(hi16(kData_File_Repalloc_2e4560)));
    r.put(v0, lui(hi16(kData_Heap_Default)));
    r.put(t0, sx(kData_File_Repalloc_2e4560));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x140u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(v1, r.get(v0)); goto L_154;
L_150:
    r.put(v1, r.get(zero));
L_154:
    r.putw(v0, r.w(s0) << 3);
    st(r.w(s2)+4u, r.get(v1));
    r.putw(v0, r.w(v0) + r.w(s0));
    st(r.w(s2)+8u, r.get(v1));
    r.putw(v0, r.w(v0) << 2);
    r.put(a2, r.get(v1));
    r.putw(v0, r.w(v1) + r.w(v0));
    r.put(a3, r.get(zero));
    st(r.w(s2)+12u, r.get(v0));
    r.putw(s3, r.w(s6) + 0x28u);
    ::ga2::store<uint32_t>(frame + 16u, static_cast<uint32_t>(r.get(v1)));
    r.putw(s1, r.w(s5) + 0x28u);
    r.put(a1, lw(r.w(s4)+8u));
    r.put(a0, lw(r.w(s4)+4u));
    r.jal(0x188u, kAddr_Game_UninitCopyRecords24_C06550);
    { const auto p = Game_UninitCopyRecords24_C06550(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    st(r.w(s2)+8u, r.get(v0));
    r.put(v0, lw(r.w(s3)+8u));
    r.put(v1, lw(r.w(s3)+4u));
    st(r.w(s1)+4u, r.get(zero));
    r.putw(v0, r.w(v0) - r.w(v1));
    st(r.w(s1)+8u, r.get(zero));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(s0, r.get(v0), r.get(s7));
    { const bool taken = r.get(s0) == 0u; st(r.w(s1)+12u, r.get(zero)); if (taken) { goto L_1e8; } }
    r.put(v1, lui(hi16(kData_Label_ChapFlowData)));
    r.putw(a1, r.w(v0) << 2);
    r.put(a3, lw(kData_Label_ChapFlowData));
    r.put(v1, lui(hi16(kData_File_Repalloc_2e4560)));
    r.put(v0, lui(hi16(kData_Heap_Default)));
    r.put(t0, sx(kData_File_Repalloc_2e4560));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x1d8u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(v1, r.get(v0)); goto L_1ec;
L_1e8:
    r.put(v1, r.get(zero));
L_1ec:
    r.putw(v0, r.w(s0) << 3);
    st(r.w(s1)+4u, r.get(v1));
    r.putw(v0, r.w(v0) + r.w(s0));
    st(r.w(s1)+8u, r.get(v1));
    r.putw(v0, r.w(v0) << 2);
    r.put(a2, r.get(v1));
    r.putw(v0, r.w(v1) + r.w(v0));
    r.put(a3, r.get(zero));
    st(r.w(s1)+12u, r.get(v0));
    ::ga2::store<uint32_t>(frame + 16u, static_cast<uint32_t>(r.get(v1)));
    r.put(a1, lw(r.w(s3)+8u));
    r.put(a0, lw(r.w(s3)+4u));
    r.jal(0x218u, kAddr_Game_UninitCopyRecords24_C06550);
    { const auto p = Game_UninitCopyRecords24_C06550(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    st(r.w(s1)+8u, r.get(v0));
L_224:
    r.putw(s6, r.w(s6) + 0x38u);
    { const bool taken = r.get(s6) != r.get(s8); r.putw(s5, r.w(s5) + 0x38u); if (taken) { r.loop(0x228u, 0x48u); goto L_48; } }
L_230:
    r.put(v0, r.get(s5));
    r.restore(frame, s0, 0x40u);
    r.restore(frame, s1, 0x48u);
    r.restore(frame, s2, 0x50u);
    r.restore(frame, s3, 0x58u);
    r.restore(frame, s4, 0x60u);
    r.restore(frame, s5, 0x68u);
    r.restore(frame, s6, 0x70u);
    r.restore(frame, s7, 0x78u);
    r.restore(frame, s8, 0x80u);
    r.restore(frame, ra, 0x88u);
    r.putw(sp, frame + 144u);
    r.ret(0x25cu);
    return gptr<void>(r.w(v0));
}

// orig zettai 0x002930c0, mugen-1 0x002af570, mugen-2 0x00294bd0, eigou-1 0x002bd5b8, eigou-2 0x002b05f0; cluster C06548
// uninitialized_fill_n of count copies of the ChapFlowData record at src to dest (the same per-record copy as C06544, with its three vector allocations); returns the destination cursor.
gptr<void> Game_ChapFlowDataUninitFill_C06548(uint64_t dest, int64_t count, gptr<const void> src)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_ChapFlowDataUninitFill_C06548;
    // Plain C++: uninitialized_fill_n of a ChapFlowData record.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto copyRecord = [&](uint32_t to, uint32_t from) {
            // a record: two words, then three vectors (+0xc, +0x1c, +0x2c) of 0x24 byte elements, each copied into a fresh
            // repalloc buffer (RA_ChapFlowData)
            rd::st32(to, rd::ld32(from));
            rd::st32(to + 4u, rd::ld32(from + 4u));
            for (const uint32_t v : {0x0cu, 0x1cu, 0x2cu})
            {
                rd::st32(to + v, 0u);
                rd::st32(to + v + 4u, 0u);
                rd::st32(to + v + 8u, 0u);
                const uint32_t words = static_cast<uint32_t>(static_cast<int32_t>(rd::ld32(from + v + 4u) - rd::ld32(from + v)) >> 2);
                const uint32_t buffer =
                    words * 0x38e38e39u == 0u
                        ? 0u
                        : C00022(gptr<void>(kData_Heap_Default), words << 2, 0x10u,
                                 gptr<const char>(rd::ld32(kData_Label_ChapFlowData)), gptr<const char>(kData_File_Repalloc_2e4560),
                                 0x7bu).addr;
                rd::st32(to + v, buffer);
                rd::st32(to + v + 4u, buffer);
                rd::st32(to + v + 8u, buffer + words * 4u);
                uint32_t dest = buffer;
                for (uint32_t element = rd::ld32(from + v); element != rd::ld32(from + v + 4u); element += 0x24u, dest += 0x24u)
                    if (dest)
                        rd::moveBytes(dest, element, 0x24u);
                rd::st32(to + v + 4u, dest);
            }
        };
        uint32_t to = static_cast<uint32_t>(dest);
        for (; count != 0; count = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(count) - 1u)), to += 0x38u)
            if (to)
                copyRecord(to, src.addr);
        return gptr<void>(to);
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, dest);
    r.arg(a1, static_cast<uint64_t>(count));
    r.arg(a2, sx(src.addr));
    const uint32_t frame = r.enter(144u);
    r.save(frame, s4, 0x60u);
    r.put(s4, r.get(a1));
    r.save(frame, s3, 0x58u);
    r.put(s3, r.get(a0));
    r.save(frame, s7, 0x78u);
    r.put(s7, r.get(a2));
    r.save(frame, s0, 0x40u);
    r.save(frame, s1, 0x48u);
    r.save(frame, s2, 0x50u);
    r.save(frame, s5, 0x68u);
    r.save(frame, s6, 0x70u);
    r.save(frame, s8, 0x80u);
    { const bool taken = r.get(s4) == 0u; r.save(frame, ra, 0x88u); if (taken) { goto L_35c; } }
    r.put(s6, lui(0x38e3u));
    r.put(s5, r.get(s7));
    r.put(s6, r.get(s6) | 0x8e39u);
    r.put(s8, lui(hi16(kData_File_Repalloc_2e4560)));
L_50:
    { const bool taken = r.get(s3) == 0u; r.putw(s2, r.w(s5) + 0x8u); if (taken) { goto L_350; } }
    r.put(a0, lw(r.w(s5)));
    r.put(v1, lw(r.w(s2)+4u));
    r.putw(s0, r.w(s3) + 0x8u);
    r.put(v0, lw(r.w(s2)+8u));
    st(r.w(s3), r.get(a0));
    r.putw(v0, r.w(v0) - r.w(v1));
    st(r.w(s0)+4u, r.get(zero));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.put(v1, lw(r.w(s5)+4u));
    r.mult(s1, r.get(v0), r.get(s6));
    st(r.w(s0)+8u, r.get(zero));
    st(r.w(s3)+4u, r.get(v1));
    { const bool taken = r.get(s1) == 0u; st(r.w(s0)+12u, r.get(zero)); if (taken) { goto L_c0; } }
    r.put(v1, lui(hi16(kData_Label_ChapFlowData)));
    r.put(a2, lui(hi16(kData_Heap_Default)));
    r.put(a3, lw(kData_Label_ChapFlowData));
    r.put(a0, sx(kData_Heap_Default));
    r.putw(a1, r.w(v0) << 2);
    r.put(t0, sx(kData_File_Repalloc_2e4560));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0xacu, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a0, r.get(v0)); goto L_c4;
L_c0:
    r.put(a0, r.get(zero));
L_c4:
    r.putw(v0, r.w(s1) << 3);
    st(r.w(s0)+4u, r.get(a0));
    r.putw(v0, r.w(v0) + r.w(s1));
    st(r.w(s0)+8u, r.get(a0));
    r.putw(v0, r.w(v0) << 2);
    r.put(v1, r.get(a0));
    r.putw(v0, r.w(a0) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
    ::ga2::store<uint32_t>(frame + 16u, static_cast<uint32_t>(r.get(a0)));
    r.put(v0, lw(r.w(s2)+4u));
    r.put(a0, lw(r.w(s2)+8u));
    if (r.get(v0) == r.get(a0)) { st(r.w(s0)+8u, r.get(v1)); goto L_160; }
L_f8:
    if (r.get(v1) == 0u) { r.putw(v0, r.w(v0) + 0x24u); goto L_14c; }
    r.put(a3, ::ga2::loadHeapWord(r.w(v0)));
    r.put(t0, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a1, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(a3));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(t0));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a2));
    r.put(a3, lw(r.w(v0)+32u));
    st(r.w(v1)+32u, r.get(a3));
    r.putw(v0, r.w(v0) + 0x24u);
L_14c:
    { const bool taken = r.get(v0) != r.get(a0); r.putw(v1, r.w(v1) + 0x24u); if (taken) { r.loop(0x154u, 0xf8u); goto L_f8; } }
    st(r.w(s0)+8u, r.get(v1));
L_160:
    r.putw(s0, r.w(s3) + 0x18u);
    r.putw(s2, r.w(s7) + 0x18u);
    r.put(v0, lw(r.w(s2)+8u));
    r.put(v1, lw(r.w(s2)+4u));
    st(r.w(s0)+4u, r.get(zero));
    r.putw(v0, r.w(v0) - r.w(v1));
    st(r.w(s0)+8u, r.get(zero));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(s1, r.get(v0), r.get(s6));
    { const bool taken = r.get(s1) == 0u; st(r.w(s0)+12u, r.get(zero)); if (taken) { goto L_1b8; } }
    r.put(t0, lui(hi16(kData_Label_ChapFlowData)));
    r.putw(a1, r.w(v0) << 2);
    r.put(a3, lw(kData_Label_ChapFlowData));
    r.put(t0, sx(kData_File_Repalloc_2e4560));
    r.put(v0, lui(hi16(kData_Heap_Default)));
    r.put(a2, 0x10ull);
    r.put(a0, sx(kData_Heap_Default));
    r.put(t1, 0x7bull);
    r.jal(0x1a8u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a0, r.get(v0)); goto L_1bc;
L_1b8:
    r.put(a0, r.get(zero));
L_1bc:
    r.putw(v0, r.w(s1) << 3);
    st(r.w(s0)+4u, r.get(a0));
    r.putw(v0, r.w(v0) + r.w(s1));
    st(r.w(s0)+8u, r.get(a0));
    r.putw(v0, r.w(v0) << 2);
    r.put(v1, r.get(a0));
    r.putw(v0, r.w(a0) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
    ::ga2::store<uint32_t>(frame + 16u, static_cast<uint32_t>(r.get(a0)));
    r.put(v0, lw(r.w(s2)+4u));
    r.put(a0, lw(r.w(s2)+8u));
    if (r.get(v0) == r.get(a0)) { st(r.w(s0)+8u, r.get(v1)); goto L_258; }
L_1f0:
    if (r.get(v1) == 0u) { r.putw(v0, r.w(v0) + 0x24u); goto L_244; }
    r.put(a1, ::ga2::loadHeapWord(r.w(v0)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(t0));
    r.put(a1, lw(r.w(v0)+32u));
    st(r.w(v1)+32u, r.get(a1));
    r.putw(v0, r.w(v0) + 0x24u);
L_244:
    { const bool taken = r.get(v0) != r.get(a0); r.putw(v1, r.w(v1) + 0x24u); if (taken) { r.loop(0x24cu, 0x1f0u); goto L_1f0; } }
    st(r.w(s0)+8u, r.get(v1));
L_258:
    r.putw(s0, r.w(s3) + 0x28u);
    r.putw(s2, r.w(s7) + 0x28u);
    r.put(v0, lw(r.w(s2)+8u));
    r.put(v1, lw(r.w(s2)+4u));
    st(r.w(s0)+4u, r.get(zero));
    r.putw(v0, r.w(v0) - r.w(v1));
    st(r.w(s0)+8u, r.get(zero));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(s1, r.get(v0), r.get(s6));
    { const bool taken = r.get(s1) == 0u; st(r.w(s0)+12u, r.get(zero)); if (taken) { goto L_2b0; } }
    r.put(v1, lui(hi16(kData_Label_ChapFlowData)));
    r.put(a2, lui(hi16(kData_Heap_Default)));
    r.put(a3, lw(kData_Label_ChapFlowData));
    r.put(a0, sx(kData_Heap_Default));
    r.putw(a1, r.w(v0) << 2);
    r.put(t0, sx(kData_File_Repalloc_2e4560));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x2a0u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a0, r.get(v0)); goto L_2b4;
L_2b0:
    r.put(a0, r.get(zero));
L_2b4:
    r.putw(v0, r.w(s1) << 3);
    st(r.w(s0)+4u, r.get(a0));
    r.putw(v0, r.w(v0) + r.w(s1));
    st(r.w(s0)+8u, r.get(a0));
    r.putw(v0, r.w(v0) << 2);
    r.put(v1, r.get(a0));
    r.putw(v0, r.w(a0) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
    ::ga2::store<uint32_t>(frame + 16u, static_cast<uint32_t>(r.get(a0)));
    r.put(v0, lw(r.w(s2)+4u));
    r.put(a0, lw(r.w(s2)+8u));
    if (r.get(v0) == r.get(a0)) { st(r.w(s0)+8u, r.get(v1)); goto L_350; }
L_2e8:
    if (r.get(v1) == 0u) { r.putw(v0, r.w(v0) + 0x24u); goto L_33c; }
    r.put(a3, ::ga2::loadHeapWord(r.w(v0)));
    r.put(t0, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a1, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(a3));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(t0));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a2));
    r.put(a3, lw(r.w(v0)+32u));
    st(r.w(v1)+32u, r.get(a3));
    r.putw(v0, r.w(v0) + 0x24u);
L_33c:
    { const bool taken = r.get(v0) != r.get(a0); r.putw(v1, r.w(v1) + 0x24u); if (taken) { r.loop(0x344u, 0x2e8u); goto L_2e8; } }
    st(r.w(s0)+8u, r.get(v1));
L_350:
    r.putw(s4, r.w(s4) + 0xffffffffu);
    { const bool taken = r.get(s4) != 0u; r.putw(s3, r.w(s3) + 0x38u); if (taken) { r.loop(0x354u, 0x50u); goto L_50; } }
L_35c:
    r.put(v0, r.get(s3));
    r.restore(frame, s0, 0x40u);
    r.restore(frame, s1, 0x48u);
    r.restore(frame, s2, 0x50u);
    r.restore(frame, s3, 0x58u);
    r.restore(frame, s4, 0x60u);
    r.restore(frame, s5, 0x68u);
    r.restore(frame, s6, 0x70u);
    r.restore(frame, s7, 0x78u);
    r.restore(frame, s8, 0x80u);
    r.restore(frame, ra, 0x88u);
    r.putw(sp, frame + 144u);
    r.ret(0x388u);
    return gptr<void>(r.w(v0));
}

GA2_END_DISC_NS
