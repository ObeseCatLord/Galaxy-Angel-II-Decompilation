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
// orig zettai 0x00285448, mugen-1 0x002a1240, mugen-2 0x00286f08, eigou-1 0x002adfc0, eigou-2 0x002a22c0; cluster C06226
// vector<8 byte>::insert(position, count, value) of the RA_SeParamVec container: with room the tail moves up (C06231/C06232/C06230), otherwise a buffer of size + max(size, count) elements is allocated, filled around the new run and the old buffer released.
void Game_SeParamVecFillInsert_C06226(gptr<void> self, gptr<void> position, uint64_t count, gptr<const void> value)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_SeParamVecFillInsert_C06226;
    // Plain C++: vector<8 byte element>::insert(position, count, value) of the RA_SeParamVec container (in place when the room fits, otherwise a buffer of size + max(size, count)).
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(kData_Label_SeParamVec)),
                          gptr<const char>(kData_File_Repalloc_2dc088), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), kData_File_Repalloc_2dc088, 0x86u); };
        rd::vectorFillInsert<8u>(self.addr, position.addr, count, value.addr, allocate, release);
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(position.addr));
    r.arg(a2, count);
    r.arg(a3, sx(value.addr));
    const uint32_t frame = r.enter(112u);
    r.put(v1, r.get(a2));
    r.save(frame, s1, 0x38u);
    r.put(s1, r.get(a0));
    r.save(frame, s3, 0x48u);
    r.put(s3, r.get(a1));
    r.save(frame, s5, 0x58u);
    r.put(s5, r.get(a3));
    r.save(frame, s0, 0x30u);
    r.save(frame, s2, 0x40u);
    r.save(frame, s4, 0x50u);
    r.save(frame, ra, 0x60u);
    { const bool taken = r.get(v1) == 0u; ::ga2::store<uint32_t>(frame + 0u, static_cast<uint32_t>(r.get(a2))); if (taken) { goto L_298; } }
    r.put(v0, lw(r.w(s1)+12u));
    r.put(s0, lw(r.w(s1)+8u));
    r.putw(v0, r.w(v0) - r.w(s0));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    r.put(v0, r.get(v0) < r.get(v1) ? 1u : 0u);
    if (r.get(v0) != 0u) { r.put(a3, lw(r.w(s1)+4u)); goto L_180; }
    r.putw(s4, frame + 0x10u);
    r.putw(v0, r.w(s0) - r.w(s3));
    r.put(v1, ::ga2::loadHeapWord(r.w(s5)));
    ::ga2::storeHeapWord(r.w(s4), r.get(v1));
    r.putw(s2, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    r.put(a0, lw(frame + 0u));
    r.put(v0, r.get(a0) < r.get(s2) ? 1u : 0u);
    { const bool taken = r.get(v0) == 0u; r.putw(a1, r.w(a0) - r.w(s2)); if (taken) { goto L_110; } }
    r.putw(a0, r.w(a0) << 3);
    r.put(a1, r.get(s0));
    r.putw(a0, r.w(s0) - r.w(a0));
    r.put(a2, r.get(s0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x94u, kAddr_Game_UninitCopy8_C06231);
    { const auto p = Game_UninitCopy8_C06231(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(v1, lw(r.w(s1)+8u));
    r.put(a2, lw(frame + 0u));
    r.put(a3, r.get(s0));
    r.putw(v0, r.w(a2) << 3);
    r.putw(a1, r.w(s0) - r.w(v0));
    r.putw(v1, r.w(v1) + r.w(v0));
    r.putw(a0, r.w(a1) - r.w(s3));
    r.putw(a0, static_cast<uint32_t>(static_cast<int32_t>(r.w(a0)) >> 3));
    { const bool taken = static_cast<int64_t>(r.get(a0)) <= 0; st(r.w(s1)+8u, r.get(v1)); if (taken) { goto L_f0; } }
L_c8:
    r.putw(a3, r.w(a3) + 0xfffffff8u);
    r.putw(a1, r.w(a1) + 0xfffffff8u);
    r.put(t0, ::ga2::loadHeapWord(r.w(a1)));
    ::ga2::storeHeapWord(r.w(a3), r.get(t0));
    r.putw(a0, r.w(a0) + 0xffffffffu);
    if (static_cast<int64_t>(r.get(a0)) > 0) { r.loop(0xe4u, 0xc8u); goto L_c8; }
    r.put(a2, lw(frame + 0u));
L_f0:
    r.putw(a1, r.w(a2) << 3);
    r.put(a2, r.get(s4));
    r.put(a0, r.get(s3));
    r.putw(a1, r.w(a0) + r.w(a1));
    r.jal(0xfcu, kAddr_Common_C06230);
    Common_C06230(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<const void>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x30u); goto L_29c;
L_110:
    r.put(a0, r.get(s0));
    r.put(a2, r.get(s4));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x11cu, kAddr_Game_CopyRepeated8_C06232);
    r.put(v0, Game_CopyRepeated8_C06232(r.get(a0), r.get(a1), r.get(a2)));
    r.back();
    r.put(v1, lw(frame + 0u));
    r.put(a0, r.get(s3));
    r.put(v0, lw(r.w(s1)+8u));
    r.put(a1, r.get(s0));
    r.putw(v1, r.w(v1) - r.w(s2));
    r.put(a3, r.get(zero));
    r.putw(v1, r.w(v1) << 3);
    r.putw(v0, r.w(v0) + r.w(v1));
    st(r.w(s1)+8u, r.get(v0));
    r.put(a2, r.get(v0));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x14cu, kAddr_Game_UninitCopy8_C06231);
    { const auto p = Game_UninitCopy8_C06231(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.putw(v1, r.w(s2) << 3);
    r.put(v0, lw(r.w(s1)+8u));
    r.put(a0, r.get(s3));
    r.put(a1, r.get(s0));
    r.put(a2, r.get(s4));
    r.putw(v0, r.w(v0) + r.w(v1));
    st(r.w(s1)+8u, r.get(v0));
    r.jal(0x16cu, kAddr_Common_C06230);
    Common_C06230(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<const void>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x30u); goto L_29c;
L_180:
    r.putw(a0, frame + 0x24u);
    r.putw(a1, r.w(s0) - r.w(a3));
    r.putw(a1, static_cast<uint32_t>(static_cast<int32_t>(r.w(a1)) >> 3));
    r.put(v0, r.get(a1));
    ::ga2::store<uint32_t>(frame + 36u, static_cast<uint32_t>(r.get(a1)));
    r.put(v0, r.get(v0) < r.get(a2) ? 1u : 0u);
    if (r.get(v0) != 0u) r.put(a0, sx(frame));
    r.put(v1, lw(r.w(a0)));
    r.putw(a0, r.w(a1) + r.w(v1));
    { const bool taken = r.get(a0) == 0u; r.put(v0, lui(hi16(kData_Label_SeParamVec))); if (taken) { goto L_1e0; } }
    r.putw(s2, r.w(a0) << 3);
    r.put(a3, lw(kData_Label_SeParamVec));
    r.put(t0, lui(hi16(kData_File_Repalloc_2dc088)));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.put(t0, sx(kData_File_Repalloc_2dc088));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a1, r.get(s2));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x1ccu, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a3, lw(r.w(s1)+4u));
    r.put(s0, r.get(v0)); goto L_1e8;
L_1e0:
    r.put(s0, r.get(zero));
    r.put(s2, r.get(zero));
L_1e8:
    r.put(a0, r.get(a3));
    r.put(a3, r.get(zero));
    r.put(a1, r.get(s3));
    r.put(a2, r.get(s0));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x1f8u, kAddr_Game_UninitCopy8_C06231);
    { const auto p = Game_UninitCopy8_C06231(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(frame + 0u));
    r.put(a0, r.get(v0));
    r.put(a2, r.get(s5));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x210u, kAddr_Game_CopyRepeated8_C06232);
    r.put(v0, Game_CopyRepeated8_C06232(r.get(a0), r.get(a1), r.get(a2)));
    r.back();
    r.put(a1, lw(r.w(s1)+8u));
    r.put(a2, r.get(v0));
    r.put(a0, r.get(s3));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x228u, kAddr_Game_UninitCopy8_C06231);
    { const auto p = Game_UninitCopy8_C06231(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s1)+4u));
    r.put(s3, r.get(v0));
    r.put(v1, lw(r.w(s1)+8u));
    r.put(v0, r.get(a1));
    { const bool taken = r.get(a1) == r.get(v1); ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(a1))); if (taken) { goto L_26c; } }
    r.putw(v0, r.w(v0) + 0x8u);
L_250:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x8u); r.loop(0x264u, 0x250u); goto L_250; }
L_26c:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_288; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2dc088)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2dc088));
    r.put(a3, 0x86ull);
    r.jal(0x280u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_288:
    r.putw(v0, r.w(s0) + r.w(s2));
    st(r.w(s1)+8u, r.get(s3));
    st(r.w(s1)+12u, r.get(v0));
    st(r.w(s1)+4u, r.get(s0));
L_298:
    r.restore(frame, s0, 0x30u);
L_29c:
    r.restore(frame, s1, 0x38u);
    r.restore(frame, s2, 0x40u);
    r.restore(frame, s3, 0x48u);
    r.restore(frame, s4, 0x50u);
    r.restore(frame, s5, 0x58u);
    r.restore(frame, ra, 0x60u);
    r.putw(sp, frame + 112u);
    r.ret(0x2b4u);
    return;
}

// orig zettai 0x002909f0, mugen-1 0x002acea0, mugen-2 0x00292500, eigou-1 0x002baee8, eigou-2 0x002adf20; cluster C06521
// the same insertion for the RA_Id2IdVec container (identical code, callees C06532/C06531/C06533).
void Game_Id2IdVecFillInsert_C06521(gptr<void> self, gptr<void> position, uint64_t count, gptr<const void> value)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_Id2IdVecFillInsert_C06521;
    // Plain C++: the same insertion for the RA_Id2IdVec container.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(kData_Label_Id2IdVec)),
                          gptr<const char>(kData_File_Repalloc_2e43d0), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), kData_File_Repalloc_2e43d0, 0x86u); };
        rd::vectorFillInsert<8u>(self.addr, position.addr, count, value.addr, allocate, release);
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(position.addr));
    r.arg(a2, count);
    r.arg(a3, sx(value.addr));
    const uint32_t frame = r.enter(112u);
    r.put(v1, r.get(a2));
    r.save(frame, s1, 0x38u);
    r.put(s1, r.get(a0));
    r.save(frame, s3, 0x48u);
    r.put(s3, r.get(a1));
    r.save(frame, s5, 0x58u);
    r.put(s5, r.get(a3));
    r.save(frame, s0, 0x30u);
    r.save(frame, s2, 0x40u);
    r.save(frame, s4, 0x50u);
    r.save(frame, ra, 0x60u);
    { const bool taken = r.get(v1) == 0u; ::ga2::store<uint32_t>(frame + 0u, static_cast<uint32_t>(r.get(a2))); if (taken) { goto L_298; } }
    r.put(v0, lw(r.w(s1)+12u));
    r.put(s0, lw(r.w(s1)+8u));
    r.putw(v0, r.w(v0) - r.w(s0));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    r.put(v0, r.get(v0) < r.get(v1) ? 1u : 0u);
    if (r.get(v0) != 0u) { r.put(a3, lw(r.w(s1)+4u)); goto L_180; }
    r.putw(s4, frame + 0x10u);
    r.putw(v0, r.w(s0) - r.w(s3));
    r.put(v1, ::ga2::loadHeapWord(r.w(s5)));
    ::ga2::storeHeapWord(r.w(s4), r.get(v1));
    r.putw(s2, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    r.put(a0, lw(frame + 0u));
    r.put(v0, r.get(a0) < r.get(s2) ? 1u : 0u);
    { const bool taken = r.get(v0) == 0u; r.putw(a1, r.w(a0) - r.w(s2)); if (taken) { goto L_110; } }
    r.putw(a0, r.w(a0) << 3);
    r.put(a1, r.get(s0));
    r.putw(a0, r.w(s0) - r.w(a0));
    r.put(a2, r.get(s0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x94u, kAddr_Game_UninitCopy8_C06532);
    { const auto p = Game_UninitCopy8_C06532(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(v1, lw(r.w(s1)+8u));
    r.put(a2, lw(frame + 0u));
    r.put(a3, r.get(s0));
    r.putw(v0, r.w(a2) << 3);
    r.putw(a1, r.w(s0) - r.w(v0));
    r.putw(v1, r.w(v1) + r.w(v0));
    r.putw(a0, r.w(a1) - r.w(s3));
    r.putw(a0, static_cast<uint32_t>(static_cast<int32_t>(r.w(a0)) >> 3));
    { const bool taken = static_cast<int64_t>(r.get(a0)) <= 0; st(r.w(s1)+8u, r.get(v1)); if (taken) { goto L_f0; } }
L_c8:
    r.putw(a3, r.w(a3) + 0xfffffff8u);
    r.putw(a1, r.w(a1) + 0xfffffff8u);
    r.put(t0, ::ga2::loadHeapWord(r.w(a1)));
    ::ga2::storeHeapWord(r.w(a3), r.get(t0));
    r.putw(a0, r.w(a0) + 0xffffffffu);
    if (static_cast<int64_t>(r.get(a0)) > 0) { r.loop(0xe4u, 0xc8u); goto L_c8; }
    r.put(a2, lw(frame + 0u));
L_f0:
    r.putw(a1, r.w(a2) << 3);
    r.put(a2, r.get(s4));
    r.put(a0, r.get(s3));
    r.putw(a1, r.w(a0) + r.w(a1));
    r.jal(0xfcu, kAddr_Common_C06531);
    Common_C06531(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<const void>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x30u); goto L_29c;
L_110:
    r.put(a0, r.get(s0));
    r.put(a2, r.get(s4));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x11cu, kAddr_Game_CopyRepeated8_C06533);
    r.put(v0, Game_CopyRepeated8_C06533(r.get(a0), r.get(a1), r.get(a2)));
    r.back();
    r.put(v1, lw(frame + 0u));
    r.put(a0, r.get(s3));
    r.put(v0, lw(r.w(s1)+8u));
    r.put(a1, r.get(s0));
    r.putw(v1, r.w(v1) - r.w(s2));
    r.put(a3, r.get(zero));
    r.putw(v1, r.w(v1) << 3);
    r.putw(v0, r.w(v0) + r.w(v1));
    st(r.w(s1)+8u, r.get(v0));
    r.put(a2, r.get(v0));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x14cu, kAddr_Game_UninitCopy8_C06532);
    { const auto p = Game_UninitCopy8_C06532(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.putw(v1, r.w(s2) << 3);
    r.put(v0, lw(r.w(s1)+8u));
    r.put(a0, r.get(s3));
    r.put(a1, r.get(s0));
    r.put(a2, r.get(s4));
    r.putw(v0, r.w(v0) + r.w(v1));
    st(r.w(s1)+8u, r.get(v0));
    r.jal(0x16cu, kAddr_Common_C06531);
    Common_C06531(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<const void>(r.w(a2)));
    r.back();
    r.restore(frame, s0, 0x30u); goto L_29c;
L_180:
    r.putw(a0, frame + 0x24u);
    r.putw(a1, r.w(s0) - r.w(a3));
    r.putw(a1, static_cast<uint32_t>(static_cast<int32_t>(r.w(a1)) >> 3));
    r.put(v0, r.get(a1));
    ::ga2::store<uint32_t>(frame + 36u, static_cast<uint32_t>(r.get(a1)));
    r.put(v0, r.get(v0) < r.get(a2) ? 1u : 0u);
    if (r.get(v0) != 0u) r.put(a0, sx(frame));
    r.put(v1, lw(r.w(a0)));
    r.putw(a0, r.w(a1) + r.w(v1));
    { const bool taken = r.get(a0) == 0u; r.put(v0, lui(hi16(kData_Label_Id2IdVec))); if (taken) { goto L_1e0; } }
    r.putw(s2, r.w(a0) << 3);
    r.put(a3, lw(kData_Label_Id2IdVec));
    r.put(t0, lui(hi16(kData_File_Repalloc_2e43d0)));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.put(t0, sx(kData_File_Repalloc_2e43d0));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a1, r.get(s2));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x1ccu, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a3, lw(r.w(s1)+4u));
    r.put(s0, r.get(v0)); goto L_1e8;
L_1e0:
    r.put(s0, r.get(zero));
    r.put(s2, r.get(zero));
L_1e8:
    r.put(a0, r.get(a3));
    r.put(a3, r.get(zero));
    r.put(a1, r.get(s3));
    r.put(a2, r.get(s0));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s0)));
    r.jal(0x1f8u, kAddr_Game_UninitCopy8_C06532);
    { const auto p = Game_UninitCopy8_C06532(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(frame + 0u));
    r.put(a0, r.get(v0));
    r.put(a2, r.get(s5));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x210u, kAddr_Game_CopyRepeated8_C06533);
    r.put(v0, Game_CopyRepeated8_C06533(r.get(a0), r.get(a1), r.get(a2)));
    r.back();
    r.put(a1, lw(r.w(s1)+8u));
    r.put(a2, r.get(v0));
    r.put(a0, r.get(s3));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x228u, kAddr_Game_UninitCopy8_C06532);
    { const auto p = Game_UninitCopy8_C06532(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s1)+4u));
    r.put(s3, r.get(v0));
    r.put(v1, lw(r.w(s1)+8u));
    r.put(v0, r.get(a1));
    { const bool taken = r.get(a1) == r.get(v1); ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(a1))); if (taken) { goto L_26c; } }
    r.putw(v0, r.w(v0) + 0x8u);
L_250:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x8u); r.loop(0x264u, 0x250u); goto L_250; }
L_26c:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_288; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2e43d0)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2e43d0));
    r.put(a3, 0x86ull);
    r.jal(0x280u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_288:
    r.putw(v0, r.w(s0) + r.w(s2));
    st(r.w(s1)+8u, r.get(s3));
    st(r.w(s1)+12u, r.get(v0));
    st(r.w(s1)+4u, r.get(s0));
L_298:
    r.restore(frame, s0, 0x30u);
L_29c:
    r.restore(frame, s1, 0x38u);
    r.restore(frame, s2, 0x40u);
    r.restore(frame, s3, 0x48u);
    r.restore(frame, s4, 0x50u);
    r.restore(frame, s5, 0x58u);
    r.restore(frame, ra, 0x60u);
    r.putw(sp, frame + 112u);
    r.ret(0x2b4u);
    return;
}

GA2_END_DISC_NS
