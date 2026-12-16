// t36: vector<T>::insert(position, count, value) of RA_* repalloc containers (common/repalloc.h; Ghidra files
// gap/unknown/scream_to_end_10, gap/game/scream_to_end_05 and _06). The vector is the triple at +4 (begin), +8 (end),
// +0xc (capacity). `count` is a whole 64-bit register in the stock code (zero test and unsigned compare).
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
// orig zettai 0x00292bb8, mugen-1 0x002af068, mugen-2 0x002946c8, eigou-1 0x002bd0b0, eigou-2 0x002b00e8; cluster C06547
// vector<0x24 byte record>::insert(position, count, value) of the RA_ChapFlowData container (callees C06552/C06553).
void Game_ChapFlowDataFillInsert_C06547(gptr<void> self, gptr<void> position, uint64_t count, gptr<const void> value)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_ChapFlowDataFillInsert_C06547;
    // Plain C++: vector<0x24 byte record>::insert(position, count, value) of the RA_ChapFlowData container.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(kData_Label_ChapFlowData)),
                          gptr<const char>(kData_File_Repalloc_2e4560), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), kData_File_Repalloc_2e4560, 0x86u); };
        rd::vectorFillInsert<0x24u>(self.addr, position.addr, count, value.addr, allocate, release);
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(position.addr));
    r.arg(a2, count);
    r.arg(a3, sx(value.addr));
    const uint32_t frame = r.enter(144u);
    r.save(frame, s2, 0x60u);
    r.put(s2, r.get(a0));
    r.put(a0, r.get(a2));
    r.save(frame, s1, 0x58u);
    r.save(frame, s4, 0x70u);
    r.put(s4, r.get(a1));
    r.save(frame, s0, 0x50u);
    r.put(s1, r.get(a3));
    r.save(frame, s3, 0x68u);
    r.save(frame, s5, 0x78u);
    r.save(frame, s6, 0x80u);
    r.save(frame, ra, 0x88u);
    { const bool taken = r.get(a0) == 0u; ::ga2::store<uint32_t>(frame + 0u, static_cast<uint32_t>(r.get(a2))); if (taken) { goto L_4e0; } }
    r.put(s0, lw(r.w(s2)+8u));
    r.put(v1, lui(0x38e3u));
    r.put(v0, lw(r.w(s2)+12u));
    r.put(v1, r.get(v1) | 0x8e39u);
    r.putw(v0, r.w(v0) - r.w(s0));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(v0, r.get(v0), r.get(v1));
    r.put(v0, r.get(v0) < r.get(a0) ? 1u : 0u);
    { const bool taken = r.get(v0) != 0u; r.put(s3, r.get(s0)); if (taken) { goto L_2f0; } }
    r.putw(s5, frame + 0x10u);
    r.putw(v0, r.w(s0) - r.w(s4));
    r.put(a0, ::ga2::loadHeapWord(r.w(s1)));
    r.put(a1, ::ga2::loadHeapWord(r.w(s1)+8u));
    r.put(a2, ::ga2::loadHeapWord(r.w(s1)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(s1)+24u));
    ::ga2::storeHeapWord(r.w(s5), r.get(a0));
    ::ga2::storeHeapWord(r.w(s5)+8u, r.get(a1));
    ::ga2::storeHeapWord(r.w(s5)+16u, r.get(a2));
    ::ga2::storeHeapWord(r.w(s5)+24u, r.get(a3));
    r.put(a0, lw(r.w(s1)+32u));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    st(r.w(s5)+32u, r.get(a0));
    r.mult(s1, r.get(v0), r.get(v1));
    r.put(a1, lw(frame + 0u));
    r.put(v0, r.get(a1) < r.get(s1) ? 1u : 0u);
    { const bool taken = r.get(v0) == 0u; r.put(a2, r.get(a1)); if (taken) { goto L_210; } }
    r.putw(v0, r.w(a1) << 3);
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(s0)));
    r.putw(v0, r.w(v0) + r.w(a1));
    r.putw(v0, r.w(v0) << 2);
    r.putw(v0, r.w(s0) - r.w(v0));
    { const bool taken = r.get(v0) == r.get(s0); r.put(v1, r.get(s0)); if (taken) { goto L_154; } }
L_e8:
    if (r.get(v1) == 0u) { r.putw(v0, r.w(v0) + 0x24u); goto L_13c; }
    r.put(t0, ::ga2::loadHeapWord(r.w(v0)));
    r.put(a0, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a1, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(t0));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(a0));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a2));
    r.put(t0, lw(r.w(v0)+32u));
    st(r.w(v1)+32u, r.get(t0));
    r.putw(v0, r.w(v0) + 0x24u);
L_13c:
    { const bool taken = r.get(v0) != r.get(s3); r.putw(v1, r.w(v1) + 0x24u); if (taken) { r.loop(0x144u, 0xe8u); goto L_e8; } }
    r.put(s0, lw(r.w(s2)+8u));
    r.put(a2, lw(frame + 0u));
L_154:
    r.putw(v0, r.w(a2) << 3);
    r.put(a0, lui(0x38e3u));
    r.putw(v0, r.w(v0) + r.w(a2));
    r.put(a0, r.get(a0) | 0x8e39u);
    r.putw(v0, r.w(v0) << 2);
    r.put(a3, r.get(s3));
    r.putw(a1, r.w(s3) - r.w(v0));
    r.putw(v0, r.w(s0) + r.w(v0));
    r.putw(v1, r.w(a1) - r.w(s4));
    r.putw(v1, static_cast<uint32_t>(static_cast<int32_t>(r.w(v1)) >> 2));
    r.mult(v1, r.get(v1), r.get(a0));
    { const bool taken = static_cast<int64_t>(r.get(v1)) <= 0; st(r.w(s2)+8u, r.get(v0)); if (taken) { goto L_1e8; } }
L_188:
    r.putw(a3, r.w(a3) + 0xffffffdcu);
    r.putw(a1, r.w(a1) + 0xffffffdcu);
    r.put(t0, ::ga2::loadHeapWord(r.w(a1)));
    r.put(v0, ::ga2::loadHeapWord(r.w(a1)+8u));
    r.put(a0, ::ga2::loadHeapWord(r.w(a1)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(a1)+24u));
    ::ga2::storeHeapWord(r.w(a3), r.get(t0));
    ::ga2::storeHeapWord(r.w(a3)+8u, r.get(v0));
    ::ga2::storeHeapWord(r.w(a3)+16u, r.get(a0));
    ::ga2::storeHeapWord(r.w(a3)+24u, r.get(a2));
    r.put(t0, lw(r.w(a1)+32u));
    r.putw(v1, r.w(v1) + 0xffffffffu);
    { const bool taken = static_cast<int64_t>(r.get(v1)) > 0; st(r.w(a3)+32u, r.get(t0)); if (taken) { r.loop(0x1dcu, 0x188u); goto L_188; } }
    r.put(a2, lw(frame + 0u));
L_1e8:
    r.putw(a1, r.w(a2) << 3);
    r.put(a0, r.get(s4));
    r.putw(a1, r.w(a1) + r.w(a2));
    r.put(a2, r.get(s5));
    r.putw(a1, r.w(a1) << 2);
    r.putw(a1, r.w(a0) + r.w(a1));
    r.jal(0x1fcu, kAddr_Game_FillRecordRange24_C06552);
    Game_FillRecordRange24_C06552(r.get(a0), r.get(a1), gptr<const void>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x50u); goto L_4e4;
L_210:
    r.putw(a1, r.w(a1) - r.w(s1));
    r.put(a0, r.get(s0));
    r.put(a2, r.get(s5));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x220u, kAddr_Game_UninitFillRecords24_C06553);
    { const auto p = Game_UninitFillRecords24_C06553(r.get(a0), static_cast<int64_t>(r.get(a1)), gptr<const void>(r.w(a2))); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(v1, lw(frame + 0u));
    r.put(a1, r.get(s4));
    r.put(a0, lw(r.w(s2)+8u));
    r.putw(v1, r.w(v1) - r.w(s1));
    r.putw(v0, r.w(v1) << 3);
    r.putw(v0, r.w(v0) + r.w(v1));
    r.putw(v0, r.w(v0) << 2);
    r.putw(a0, r.w(a0) + r.w(v0));
    st(r.w(s2)+8u, r.get(a0));
    r.put(v0, r.get(a0));
    { const bool taken = r.get(s4) == r.get(s0); ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(a0))); if (taken) { goto L_2bc; } }
L_258:
    if (r.get(v0) == 0u) { r.putw(a1, r.w(a1) + 0x24u); goto L_2ac; }
    r.put(a3, ::ga2::loadHeapWord(r.w(a1)));
    r.put(t0, ::ga2::loadHeapWord(r.w(a1)+8u));
    r.put(v1, ::ga2::loadHeapWord(r.w(a1)+16u));
    r.put(a0, ::ga2::loadHeapWord(r.w(a1)+24u));
    ::ga2::storeHeapWord(r.w(v0), r.get(a3));
    ::ga2::storeHeapWord(r.w(v0)+8u, r.get(t0));
    ::ga2::storeHeapWord(r.w(v0)+16u, r.get(v1));
    ::ga2::storeHeapWord(r.w(v0)+24u, r.get(a0));
    r.put(a3, lw(r.w(a1)+32u));
    st(r.w(v0)+32u, r.get(a3));
    r.putw(a1, r.w(a1) + 0x24u);
L_2ac:
    { const bool taken = r.get(a1) != r.get(s3); r.putw(v0, r.w(v0) + 0x24u); if (taken) { r.loop(0x2b4u, 0x258u); goto L_258; } }
L_2bc:
    r.putw(v0, r.w(s1) << 3);
    r.put(v1, lw(r.w(s2)+8u));
    r.putw(v0, r.w(v0) + r.w(s1));
    r.put(a0, r.get(s4));
    r.putw(v0, r.w(v0) << 2);
    r.put(a1, r.get(s3));
    r.putw(v1, r.w(v1) + r.w(v0));
    r.put(a2, r.get(s5));
    st(r.w(s2)+8u, r.get(v1));
    r.jal(0x2dcu, kAddr_Game_FillRecordRange24_C06552);
    Game_FillRecordRange24_C06552(r.get(a0), r.get(a1), gptr<const void>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x50u); goto L_4e4;
L_2f0:
    r.put(a3, lw(r.w(s2)+4u));
    r.putw(a1, frame + 0x44u);
    r.putw(a0, r.w(s0) - r.w(a3));
    r.putw(a0, static_cast<uint32_t>(static_cast<int32_t>(r.w(a0)) >> 2));
    r.mult(a0, r.get(a0), r.get(v1));
    r.put(v0, r.get(a0));
    ::ga2::store<uint32_t>(frame + 68u, static_cast<uint32_t>(r.get(a0)));
    r.put(v0, r.get(v0) < r.get(a2) ? 1u : 0u);
    if (r.get(v0) != 0u) r.put(a1, sx(frame));
    r.put(v1, lw(r.w(a1)));
    r.putw(s5, r.w(a0) + r.w(v1));
    { const bool taken = r.get(s5) == 0u; r.put(v0, lui(hi16(kData_Label_ChapFlowData))); if (taken) { goto L_360; } }
    r.putw(s6, r.w(s5) << 3);
    r.put(a3, lw(kData_Label_ChapFlowData));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.putw(a1, r.w(s6) + r.w(s5));
    r.put(t0, lui(hi16(kData_File_Repalloc_2e4560)));
    r.put(a0, sx(kData_Heap_Default));
    r.putw(a1, r.w(a1) << 2);
    r.put(t0, sx(kData_File_Repalloc_2e4560));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x348u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a3, lw(r.w(s2)+4u));
    r.put(s3, r.get(v0)); goto L_368;
L_360:
    r.put(s3, r.get(zero));
    r.put(s6, r.get(zero));
L_368:
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(s3)));
    r.put(v1, r.get(a3));
    { const bool taken = r.get(a3) == r.get(s4); r.put(v0, r.get(s3)); if (taken) { goto L_3dc; } }
L_378:
    if (r.get(v0) == 0u) { r.putw(v1, r.w(v1) + 0x24u); goto L_3cc; }
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(v0), r.get(a1));
    ::ga2::storeHeapWord(r.w(v0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(v0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(v0)+24u, r.get(t0));
    r.put(a1, lw(r.w(v1)+32u));
    st(r.w(v0)+32u, r.get(a1));
    r.putw(v1, r.w(v1) + 0x24u);
L_3cc:
    { const bool taken = r.get(v1) != r.get(s4); r.putw(v0, r.w(v0) + 0x24u); if (taken) { r.loop(0x3d4u, 0x378u); goto L_378; } }
L_3dc:
    r.put(a1, lw(frame + 0u));
    r.put(a0, r.get(v0));
    r.put(a2, r.get(s1));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x3ecu, kAddr_Game_UninitFillRecords24_C06553);
    { const auto p = Game_UninitFillRecords24_C06553(r.get(a0), static_cast<int64_t>(r.get(a1)), gptr<const void>(r.w(a2))); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(s0, lw(r.w(s2)+8u));
    r.put(a0, r.get(s4));
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(v0)));
    r.put(s1, r.get(v0));
    { const bool taken = r.get(a0) == r.get(s0); r.put(v0, r.get(s0)); if (taken) { goto L_478; } }
L_410:
    if (r.get(s1) == 0u) { r.putw(a0, r.w(a0) + 0x24u); goto L_464; }
    r.put(v1, ::ga2::loadHeapWord(r.w(a0)));
    r.put(a1, ::ga2::loadHeapWord(r.w(a0)+8u));
    r.put(a2, ::ga2::loadHeapWord(r.w(a0)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(a0)+24u));
    ::ga2::storeHeapWord(r.w(s1), r.get(v1));
    ::ga2::storeHeapWord(r.w(s1)+8u, r.get(a1));
    ::ga2::storeHeapWord(r.w(s1)+16u, r.get(a2));
    ::ga2::storeHeapWord(r.w(s1)+24u, r.get(a3));
    r.put(v1, lw(r.w(a0)+32u));
    st(r.w(s1)+32u, r.get(v1));
    r.putw(a0, r.w(a0) + 0x24u);
L_464:
    { const bool taken = r.get(a0) != r.get(v0); r.putw(s1, r.w(s1) + 0x24u); if (taken) { r.loop(0x46cu, 0x410u); goto L_410; } }
    r.put(s0, lw(r.w(s2)+8u));
L_478:
    r.put(a1, lw(r.w(s2)+4u));
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(a1)));
    { const bool taken = r.get(a1) == r.get(s0); r.put(v0, r.get(a1)); if (taken) { goto L_4ac; } }
    r.putw(v0, r.w(v0) + 0x24u);
L_490:
    if (r.get(v0) != r.get(s0)) { r.putw(v0, r.w(v0) + 0x24u); r.loop(0x4a4u, 0x490u); goto L_490; }
L_4ac:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_4c8; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2e4560)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2e4560));
    r.put(a3, 0x86ull);
    r.jal(0x4c0u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_4c8:
    r.putw(v0, r.w(s6) + r.w(s5));
    st(r.w(s2)+8u, r.get(s1));
    r.putw(v0, r.w(v0) << 2);
    st(r.w(s2)+4u, r.get(s3));
    r.putw(v0, r.w(s3) + r.w(v0));
    st(r.w(s2)+12u, r.get(v0));
L_4e0:
    r.restore(frame, s0, 0x50u);
L_4e4:
    r.restore(frame, s1, 0x58u);
    r.restore(frame, s2, 0x60u);
    r.restore(frame, s3, 0x68u);
    r.restore(frame, s4, 0x70u);
    r.restore(frame, s5, 0x78u);
    r.restore(frame, s6, 0x80u);
    r.restore(frame, ra, 0x88u);
    r.putw(sp, frame + 144u);
    r.ret(0x500u);
    return;
}

// orig zettai 0x002939e8, mugen-1 0x002afe98, mugen-2 0x002954f8, eigou-1 0x002bdee0, eigou-2 0x002b0f18; cluster C06562
// vector<word>::insert(position, count, value) of the RA_METmpl container (memmove based; callees C06565/C06566).
void Game_MeTmplFillInsert_C06562(gptr<void> self, gptr<void> position, uint64_t count, gptr<const void> value)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_MeTmplFillInsert_C06562;
    // Plain C++: vector<word>::insert(position, count, value) of the RA_METmpl container.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(kData_Label_METmpl)),
                          gptr<const char>(kData_File_Repalloc_2e4d98), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), kData_File_Repalloc_2e4d98, 0x86u); };
        rd::vectorFillInsert<4u>(self.addr, position.addr, count, value.addr, allocate, release);
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(position.addr));
    r.arg(a2, count);
    r.arg(a3, sx(value.addr));
    const uint32_t frame = r.enter(80u);
    r.put(t0, r.get(a2));
    r.save(frame, s2, 0x20u);
    r.put(s2, r.get(a0));
    r.save(frame, s4, 0x30u);
    r.put(s4, r.get(a1));
    r.save(frame, s6, 0x40u);
    r.put(s6, r.get(a3));
    r.save(frame, s0, 0x10u);
    r.save(frame, s1, 0x18u);
    r.save(frame, s3, 0x28u);
    r.save(frame, s5, 0x38u);
    r.save(frame, ra, 0x48u);
    { const bool taken = r.get(t0) == 0u; ::ga2::store<uint32_t>(frame + 0u, static_cast<uint32_t>(r.get(a2))); if (taken) { goto L_234; } }
    r.put(v0, lw(r.w(s2)+12u));
    r.put(s1, lw(r.w(s2)+8u));
    r.putw(v0, r.w(v0) - r.w(s1));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.put(v0, r.get(v0) < r.get(t0) ? 1u : 0u);
    if (r.get(v0) != 0u) { r.put(a3, lw(r.w(s2)+4u)); goto L_148; }
    r.putw(s5, r.w(s1) - r.w(s4));
    r.put(v1, lw(r.w(s6)));
    r.putw(s3, static_cast<uint32_t>(static_cast<int32_t>(r.w(s5)) >> 2));
    r.put(v0, r.get(t0) < r.get(s3) ? 1u : 0u);
    { const bool taken = r.get(v0) == 0u; ::ga2::store<uint32_t>(frame + 4u, static_cast<uint32_t>(r.get(v1))); if (taken) { goto L_d8; } }
    r.putw(a1, r.w(t0) << 2);
    r.put(a0, r.get(s1));
    r.putw(a1, r.w(s1) - r.w(a1));
    ::ga2::store<uint32_t>(frame + 8u, static_cast<uint32_t>(r.get(s1)));
    r.putw(a2, r.w(s1) - r.w(a1));
    r.jal(0x80u, kAddr_Libc_memmove);
    { const auto p = Libc_memmove(gptr<void>(r.w(a0)), gptr<const void>(r.w(a1)), r.w(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(v1, lw(r.w(s2)+8u));
    r.put(v0, lw(frame + 0u));
    r.put(a1, r.get(s4));
    r.putw(v0, r.w(v0) << 2);
    r.putw(a2, r.w(s1) - r.w(v0));
    r.putw(v1, r.w(v1) + r.w(v0));
    r.putw(a2, r.w(a2) - r.w(s4));
    st(r.w(s2)+8u, r.get(v1));
    r.putw(a2, static_cast<uint32_t>(static_cast<int32_t>(r.w(a2)) >> 2));
    r.putw(a2, r.w(a2) << 2);
    r.putw(a0, r.w(s1) - r.w(a2));
    r.jal(0xb0u, kAddr_Libc_memmove);
    { const auto p = Libc_memmove(gptr<void>(r.w(a0)), gptr<const void>(r.w(a1)), r.w(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a0, r.get(s4));
    r.put(a1, lw(frame + 0u));
    r.putw(a2, frame + 0x4u);
    r.putw(a1, r.w(a1) << 2);
    r.putw(a1, r.w(a0) + r.w(a1));
    r.jal(0xc8u, kAddr_Game_FillWordsUntil_C06565);
    Game_FillWordsUntil_C06565(gptr<uint32_t>(r.w(a0)), gptr<uint32_t>(r.w(a1)), gptr<const uint32_t>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x10u); goto L_238;
L_d8:
    r.putw(s0, frame + 0x4u);
    r.putw(a1, r.w(t0) - r.w(s3));
    r.put(a0, r.get(s1));
    r.put(a2, r.get(s0));
    ::ga2::store<uint32_t>(frame + 8u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0xe8u, kAddr_Game_CopyWords_C06566);
    r.put(v0, Game_CopyWords_C06566(r.get(a0), r.get(a1), r.get(a2)));
    r.back();
    r.put(v1, lw(frame + 0u));
    r.put(a2, r.get(s5));
    r.put(v0, lw(r.w(s2)+8u));
    r.put(a1, r.get(s4));
    r.putw(v1, r.w(v1) - r.w(s3));
    r.putw(v1, r.w(v1) << 2);
    r.putw(v0, r.w(v0) + r.w(v1));
    st(r.w(s2)+8u, r.get(v0));
    r.put(a0, r.get(v0));
    ::ga2::store<uint32_t>(frame + 8u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x114u, kAddr_Libc_memmove);
    { const auto p = Libc_memmove(gptr<void>(r.w(a0)), gptr<const void>(r.w(a1)), r.w(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.putw(v1, r.w(s3) << 2);
    r.put(v0, lw(r.w(s2)+8u));
    r.put(a0, r.get(s4));
    r.put(a1, r.get(s1));
    r.put(a2, r.get(s0));
    r.putw(v0, r.w(v0) + r.w(v1));
    st(r.w(s2)+8u, r.get(v0));
    r.jal(0x134u, kAddr_Game_FillWordsUntil_C06565);
    Game_FillWordsUntil_C06565(gptr<uint32_t>(r.w(a0)), gptr<uint32_t>(r.w(a1)), gptr<const uint32_t>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x10u); goto L_238;
L_148:
    r.putw(a0, frame + 0xcu);
    r.putw(a1, r.w(s1) - r.w(a3));
    r.putw(a1, static_cast<uint32_t>(static_cast<int32_t>(r.w(a1)) >> 2));
    r.put(v0, r.get(a1));
    ::ga2::store<uint32_t>(frame + 12u, static_cast<uint32_t>(r.get(a1)));
    r.put(v0, r.get(v0) < r.get(t0) ? 1u : 0u);
    if (r.get(v0) != 0u) r.put(a0, sx(frame));
    r.put(v1, lw(r.w(a0)));
    r.putw(a0, r.w(a1) + r.w(v1));
    { const bool taken = r.get(a0) == 0u; r.put(v0, lui(hi16(kData_Label_METmpl))); if (taken) { goto L_1a8; } }
    r.putw(s3, r.w(a0) << 2);
    r.put(a3, lw(kData_Label_METmpl));
    r.put(t0, lui(hi16(kData_File_Repalloc_2e4d98)));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.put(t0, sx(kData_File_Repalloc_2e4d98));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a1, r.get(s3));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x194u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a3, lw(r.w(s2)+4u));
    r.put(s1, r.get(v0)); goto L_1b0;
L_1a8:
    r.put(s1, r.get(zero));
    r.put(s3, r.get(zero));
L_1b0:
    r.putw(s0, r.w(s4) - r.w(a3));
    r.put(a1, r.get(a3));
    r.put(a2, r.get(s0));
    r.putw(s0, r.w(s1) + r.w(s0));
    r.put(a0, r.get(s1));
    ::ga2::store<uint32_t>(frame + 8u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0x1c4u, kAddr_Libc_memmove);
    { const auto p = Libc_memmove(gptr<void>(r.w(a0)), gptr<const void>(r.w(a1)), r.w(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a0, r.get(s0));
    r.put(a1, lw(frame + 0u));
    r.put(a2, r.get(s6));
    ::ga2::store<uint32_t>(frame + 8u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x1d8u, kAddr_Game_CopyWords_C06566);
    r.put(v0, Game_CopyWords_C06566(r.get(a0), r.get(a1), r.get(a2)));
    r.back();
    r.put(v1, lw(r.w(s2)+8u));
    r.put(a1, r.get(s4));
    r.put(a0, r.get(v0));
    r.putw(v1, r.w(v1) - r.w(s4));
    ::ga2::store<uint32_t>(frame + 8u, static_cast<uint32_t>(r.get(v0)));
    r.put(a2, r.get(v1));
    r.putw(s0, r.w(v0) + r.w(v1));
    r.jal(0x1f8u, kAddr_Libc_memmove);
    { const auto p = Libc_memmove(gptr<void>(r.w(a0)), gptr<const void>(r.w(a1)), r.w(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s2)+4u));
    { const bool taken = r.get(a1) == 0u; ::ga2::store<uint32_t>(frame + 8u, static_cast<uint32_t>(r.get(a1))); if (taken) { goto L_224; } }
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.put(a2, lui(hi16(kData_File_Repalloc_2e4d98)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2e4d98));
    r.put(a3, 0x86ull);
    r.jal(0x21cu, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_224:
    r.putw(v0, r.w(s1) + r.w(s3));
    st(r.w(s2)+8u, r.get(s0));
    st(r.w(s2)+12u, r.get(v0));
    st(r.w(s2)+4u, r.get(s1));
L_234:
    r.restore(frame, s0, 0x10u);
L_238:
    r.restore(frame, s1, 0x18u);
    r.restore(frame, s2, 0x20u);
    r.restore(frame, s3, 0x28u);
    r.restore(frame, s4, 0x30u);
    r.restore(frame, s5, 0x38u);
    r.restore(frame, s6, 0x40u);
    r.restore(frame, ra, 0x48u);
    r.putw(sp, frame + 80u);
    r.ret(0x254u);
    return;
}

GA2_END_DISC_NS
