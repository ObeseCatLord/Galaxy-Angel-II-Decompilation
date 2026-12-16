// t36: vector<T>::insert_aux of the RA_* repalloc containers with 0x14 byte (C06426, C07278) and 0x18 byte (C06440)
// records (common/repalloc.h; labels RA_PadVibrateDefine and RA_CommonWeapon; Ghidra file gap/game/scream_to_end_04).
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
    using CopyFn = gptr<void> (*)(uint64_t, uint64_t, uint64_t);

    // The vector at +4 (begin), +8 (end), +0xc (capacity) of 0x14 byte records: with room the tail moves up one record
    // and the value is stored at `position`; at capacity a buffer of twice the count (or one record) is allocated, the
    // old records are copied around the new one through copyFn and the old buffer is released.
    void insertRecord14(uint32_t entry, uint32_t label, uint32_t file, CopyFn copyFn, uint32_t copyAddr, gptr<void> self,
                        gptr<void> position, gptr<const void> value)
    {
        using namespace ::ga2::t36;
        const uint32_t heap = kData_Heap_Default;
        const uint32_t labelHi = hi16(label), heapHi = hi16(heap), fileHi = hi16(file);
        // Plain C++: vector<0x14 byte record>::insert_aux of an RA_* repalloc container (grow to twice the size and copy around the new record, or shift the tail up one record).
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(label)),
                          gptr<const char>(file), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), file, 0x86u); };
        rd::vectorInsertAux<0x14u>(self.addr, position.addr, value.addr, allocate, release,
                                [&](uint32_t first, uint32_t last, uint32_t dest) { return copyFn(first, last, dest).addr; });
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
        r.arg(a0, sx(self.addr));
        r.arg(a1, sx(position.addr));
        r.arg(a2, sx(value.addr));
        const uint32_t frame = r.enter(112u);
        r.save(frame, s0, 0x30u);
        r.put(s0, r.get(a0));
        r.save(frame, s3, 0x48u);
        r.put(s3, r.get(a1));
        r.save(frame, s5, 0x58u);
        r.put(s5, r.get(a2));
        r.save(frame, s1, 0x38u);
        r.save(frame, s2, 0x40u);
        r.save(frame, s4, 0x50u);
        r.save(frame, ra, 0x60u);
        r.put(v1, lw(r.w(s0)+8u));
        r.put(v0, lw(r.w(s0)+12u));
        { const bool taken = r.get(v1) == r.get(v0); r.put(a2, r.get(v1)); if (taken) { goto L_128; } }
        { const bool taken = r.get(v1) == 0u; r.putw(v0, r.w(v1) + 0xffffffecu); if (taken) { goto L_70; } }
        r.put(a0, ::ga2::loadHeapWord(r.w(v0)));
        r.put(a1, ::ga2::loadHeapWord(r.w(v0)+8u));
        r.put(a2, lw(r.w(v0)+16u));
        ::ga2::storeHeapWord(r.w(v1), r.get(a0));
        ::ga2::storeHeapWord(r.w(v1)+8u, r.get(a1));
        st(r.w(v1)+16u, r.get(a2));
        r.put(a2, lw(r.w(s0)+8u));
    L_70:
        r.putw(a1, r.w(a2) + 0xffffffecu);
        r.put(v1, lui(0xccccu));
        r.putw(v0, r.w(a1) - r.w(s3));
        r.putw(a0, r.w(a2) + 0x14u);
        r.put(v1, r.get(v1) | 0xcccdu);
        r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
        st(r.w(s0)+8u, r.get(a0));
        r.put(a0, r.get(a2));
        r.mult(v0, r.get(v0), r.get(v1));
        r.put(t0, ::ga2::loadHeapWord(r.w(s5)));
        r.put(v1, ::ga2::loadHeapWord(r.w(s5)+8u));
        r.put(a2, lw(r.w(s5)+16u));
        ::ga2::storeHeapWord(frame, r.get(t0));
        ::ga2::storeHeapWord(frame+8u, r.get(v1));
        { const bool taken = static_cast<int64_t>(r.get(v0)) <= 0; ::ga2::store<uint32_t>(frame + 16u, static_cast<uint32_t>(r.get(a2))); if (taken) { goto L_fc; } }
    L_c0:
        r.putw(a0, r.w(a0) + 0xffffffecu);
        r.putw(a1, r.w(a1) + 0xffffffecu);
        r.put(t0, ::ga2::loadHeapWord(r.w(a1)));
        r.put(v1, ::ga2::loadHeapWord(r.w(a1)+8u));
        r.put(a2, lw(r.w(a1)+16u));
        ::ga2::storeHeapWord(r.w(a0), r.get(t0));
        ::ga2::storeHeapWord(r.w(a0)+8u, r.get(v1));
        r.putw(v0, r.w(v0) + 0xffffffffu);
        { const bool taken = static_cast<int64_t>(r.get(v0)) > 0; st(r.w(a0)+16u, r.get(a2)); if (taken) { r.loop(0xf4u, 0xc0u); goto L_c0; } }
    L_fc:
        r.put(t0, ::ga2::loadHeapWord(frame));
        r.put(v0, ::ga2::loadHeapWord(frame+8u));
        r.put(v1, lw(frame + 16u));
        ::ga2::storeHeapWord(r.w(s3), r.get(t0));
        ::ga2::storeHeapWord(r.w(s3)+8u, r.get(v0));
        st(r.w(s3)+16u, r.get(v1)); goto L_268;
    L_128:
        r.put(a1, lw(r.w(s0)+4u));
        r.put(a0, lui(0xccccu));
        r.put(a0, r.get(a0) | 0xcccdu);
        r.put(s4, 0x1ull);
        r.putw(v0, r.w(v1) - r.w(a1));
        r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
        r.mult(v0, r.get(v0), r.get(a0));
        r.putw(v1, r.w(v0) << 1);
        if (r.get(v0) != 0u) r.put(s4, r.get(v1));
        { const bool taken = r.get(s4) == 0u; r.put(v0, lui(labelHi)); if (taken) { goto L_190; } }
        r.putw(s2, r.w(s4) << 2);
        r.put(a3, lw(label));
        r.put(a0, lui(heapHi));
        r.putw(a1, r.w(s2) + r.w(s4));
        r.put(t0, lui(fileHi));
        r.putw(a1, r.w(a1) << 2);
        r.put(a0, sx(heap));
        r.put(t0, sx(file));
        r.put(a2, 0x10ull);
        r.put(t1, 0x7bull);
        r.jal(0x178u, kAddr_C00022);
        { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
        r.back();
        r.put(a1, lw(r.w(s0)+4u));
        r.put(s1, r.get(v0)); goto L_198;
    L_190:
        r.put(s1, r.get(zero));
        r.put(s2, r.get(zero));
    L_198:
        r.put(a0, r.get(a1));
        r.put(a1, r.get(s3));
        r.put(a2, r.get(s1));
        r.put(a3, r.get(zero));
        ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s1)));
        r.jal(0x1a8u, copyAddr);
        { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
        r.back();
        { const bool taken = r.get(v0) == 0u; r.put(v1, r.get(v0)); if (taken) { goto L_1e0; } }
        r.put(a1, ::ga2::loadHeapWord(r.w(s5)));
        r.put(a2, ::ga2::loadHeapWord(r.w(s5)+8u));
        r.put(a3, lw(r.w(s5)+16u));
        ::ga2::storeHeapWord(r.w(v0), r.get(a1));
        ::ga2::storeHeapWord(r.w(v0)+8u, r.get(a2));
        st(r.w(v0)+16u, r.get(a3));
    L_1e0:
        r.putw(v0, r.w(v1) + 0x14u);
        r.put(a1, lw(r.w(s0)+8u));
        r.put(a0, r.get(s3));
        r.put(a2, r.get(v0));
        r.put(a3, r.get(zero));
        ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
        r.jal(0x1f4u, copyAddr);
        { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
        r.back();
        r.put(a1, lw(r.w(s0)+4u));
        r.put(v1, lw(r.w(s0)+8u));
        r.put(s3, r.get(v0));
        ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(a1)));
        { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_234; } }
        r.putw(v0, r.w(v0) + 0x14u);
    L_218:
        if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x14u); r.loop(0x22cu, 0x218u); goto L_218; }
    L_234:
        { const bool taken = r.get(a1) == 0u; r.put(a0, lui(heapHi)); if (taken) { goto L_250; } }
        r.put(a2, lui(fileHi));
        r.put(a0, sx(heap));
        r.put(a2, sx(file));
        r.put(a3, 0x86ull);
        r.jal(0x248u, kAddr_C00024);
        r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
        r.back();
    L_250:
        r.putw(v0, r.w(s2) + r.w(s4));
        st(r.w(s0)+8u, r.get(s3));
        r.putw(v0, r.w(v0) << 2);
        st(r.w(s0)+4u, r.get(s1));
        r.putw(v0, r.w(s1) + r.w(v0));
        st(r.w(s0)+12u, r.get(v0));
    L_268:
        r.restore(frame, s0, 0x30u);
        r.restore(frame, s1, 0x38u);
        r.restore(frame, s2, 0x40u);
        r.restore(frame, s3, 0x48u);
        r.restore(frame, s4, 0x50u);
        r.restore(frame, s5, 0x58u);
        r.restore(frame, ra, 0x60u);
        r.putw(sp, frame + 112u);
        r.ret(0x284u);
        return;
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // The same with 0x18 byte records (unaligned doubleword copies of the tail record).
    void insertRecord18(uint32_t entry, uint32_t label, uint32_t file, CopyFn copyFn, uint32_t copyAddr, gptr<void> self,
                        gptr<void> position, gptr<const void> value)
    {
        using namespace ::ga2::t36;
        const uint32_t heap = kData_Heap_Default;
        const uint32_t labelHi = hi16(label), heapHi = hi16(heap), fileHi = hi16(file);
        // Plain C++: vector<0x18 byte record>::insert_aux of an RA_* repalloc container.
        if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
        {
            namespace rd = ::ga2::t36::rd;
            const auto allocate = [&](uint32_t bytes) {
                return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(label)),
                              gptr<const char>(file), 0x7bu).addr;
            };
            const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), file, 0x86u); };
            rd::vectorInsertAux<0x18u>(self.addr, position.addr, value.addr, allocate, release,
                                    [&](uint32_t first, uint32_t last, uint32_t dest) { return copyFn(first, last, dest).addr; });
            return;
        }
        // Guest entry: the stock listing instruction by instruction (register mirror), exact register/frame/cycle state.
        Regs r(entry);
        r.arg(a0, sx(self.addr));
        r.arg(a1, sx(position.addr));
        r.arg(a2, sx(value.addr));
        const uint32_t frame = r.enter(112u);
        r.save(frame, s0, 0x30u);
        r.put(s0, r.get(a0));
        r.save(frame, s3, 0x48u);
        r.put(s3, r.get(a1));
        r.save(frame, s5, 0x58u);
        r.put(s5, r.get(a2));
        r.save(frame, s1, 0x38u);
        r.save(frame, s2, 0x40u);
        r.save(frame, s4, 0x50u);
        r.save(frame, ra, 0x60u);
        r.put(v1, lw(r.w(s0)+8u));
        r.put(v0, lw(r.w(s0)+12u));
        { const bool taken = r.get(v1) == r.get(v0); r.put(a2, r.get(v1)); if (taken) { goto L_148; } }
        { const bool taken = r.get(v1) == 0u; r.putw(v0, r.w(v1) + 0xffffffe8u); if (taken) { goto L_78; } }
        r.put(a0, ::ga2::loadHeapWord(r.w(v0)));
        r.put(a1, ::ga2::loadHeapWord(r.w(v0)+8u));
        r.put(a2, ::ga2::loadHeapWord(r.w(v0)+16u));
        ::ga2::storeHeapWord(r.w(v1), r.get(a0));
        ::ga2::storeHeapWord(r.w(v1)+8u, r.get(a1));
        ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a2));
        r.put(a2, lw(r.w(s0)+8u));
    L_78:
        r.putw(a1, r.w(a2) + 0xffffffe8u);
        r.put(v1, lui(0xaaaau));
        r.putw(v0, r.w(a1) - r.w(s3));
        r.putw(a0, r.w(a2) + 0x18u);
        r.put(v1, r.get(v1) | 0xaaabu);
        r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
        st(r.w(s0)+8u, r.get(a0));
        r.put(a0, r.get(a2));
        r.mult(v0, r.get(v0), r.get(v1));
        r.put(t0, ::ga2::loadHeapWord(r.w(s5)));
        r.put(v1, ::ga2::loadHeapWord(r.w(s5)+8u));
        r.put(a2, ::ga2::loadHeapWord(r.w(s5)+16u));
        ::ga2::storeHeapWord(frame, r.get(t0));
        ::ga2::storeHeapWord(frame+8u, r.get(v1));
        ::ga2::storeHeapWord(frame+16u, r.get(a2));
        if (static_cast<int64_t>(r.get(v0)) <= 0) { goto L_114; }
    L_d0:
        r.putw(a0, r.w(a0) + 0xffffffe8u);
        r.putw(a1, r.w(a1) + 0xffffffe8u);
        r.put(t0, ::ga2::loadHeapWord(r.w(a1)));
        r.put(v1, ::ga2::loadHeapWord(r.w(a1)+8u));
        r.put(a2, ::ga2::loadHeapWord(r.w(a1)+16u));
        ::ga2::storeHeapWord(r.w(a0), r.get(t0));
        ::ga2::storeHeapWord(r.w(a0)+8u, r.get(v1));
        ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a2));
        r.putw(v0, r.w(v0) + 0xffffffffu);
        if (static_cast<int64_t>(r.get(v0)) > 0) { r.loop(0x10cu, 0xd0u); goto L_d0; }
    L_114:
        r.put(t0, ::ga2::loadHeapWord(frame));
        r.put(v0, ::ga2::loadHeapWord(frame+8u));
        r.put(v1, ::ga2::loadHeapWord(frame+16u));
        ::ga2::storeHeapWord(r.w(s3), r.get(t0));
        ::ga2::storeHeapWord(r.w(s3)+8u, r.get(v0));
        ::ga2::storeHeapWord(r.w(s3)+16u, r.get(v1));
         goto L_290;
    L_148:
        r.put(a1, lw(r.w(s0)+4u));
        r.put(a0, lui(0xaaaau));
        r.put(a0, r.get(a0) | 0xaaabu);
        r.put(s4, 0x1ull);
        r.putw(v0, r.w(v1) - r.w(a1));
        r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
        r.mult(v0, r.get(v0), r.get(a0));
        r.putw(v1, r.w(v0) << 1);
        if (r.get(v0) != 0u) r.put(s4, r.get(v1));
        { const bool taken = r.get(s4) == 0u; r.put(v0, lui(labelHi)); if (taken) { goto L_1b0; } }
        r.putw(s2, r.w(s4) << 1);
        r.put(a3, lw(label));
        r.put(a0, lui(heapHi));
        r.putw(a1, r.w(s2) + r.w(s4));
        r.put(t0, lui(fileHi));
        r.putw(a1, r.w(a1) << 3);
        r.put(a0, sx(heap));
        r.put(t0, sx(file));
        r.put(a2, 0x10ull);
        r.put(t1, 0x7bull);
        r.jal(0x198u, kAddr_C00022);
        { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
        r.back();
        r.put(a1, lw(r.w(s0)+4u));
        r.put(s1, r.get(v0)); goto L_1b8;
    L_1b0:
        r.put(s1, r.get(zero));
        r.put(s2, r.get(zero));
    L_1b8:
        r.put(a0, r.get(a1));
        r.put(a1, r.get(s3));
        r.put(a2, r.get(s1));
        r.put(a3, r.get(zero));
        ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(s1)));
        r.jal(0x1c8u, copyAddr);
        { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
        r.back();
        { const bool taken = r.get(v0) == 0u; r.put(v1, r.get(v0)); if (taken) { goto L_208; } }
        r.put(a1, ::ga2::loadHeapWord(r.w(s5)));
        r.put(a2, ::ga2::loadHeapWord(r.w(s5)+8u));
        r.put(a3, ::ga2::loadHeapWord(r.w(s5)+16u));
        ::ga2::storeHeapWord(r.w(v0), r.get(a1));
        ::ga2::storeHeapWord(r.w(v0)+8u, r.get(a2));
        ::ga2::storeHeapWord(r.w(v0)+16u, r.get(a3));
    L_208:
        r.putw(v0, r.w(v1) + 0x18u);
        r.put(a1, lw(r.w(s0)+8u));
        r.put(a0, r.get(s3));
        r.put(a2, r.get(v0));
        r.put(a3, r.get(zero));
        ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(v0)));
        r.jal(0x21cu, copyAddr);
        { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
        r.back();
        r.put(a1, lw(r.w(s0)+4u));
        r.put(v1, lw(r.w(s0)+8u));
        r.put(s3, r.get(v0));
        ::ga2::store<uint32_t>(frame + 32u, static_cast<uint32_t>(r.get(a1)));
        { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_25c; } }
        r.putw(v0, r.w(v0) + 0x18u);
    L_240:
        if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x18u); r.loop(0x254u, 0x240u); goto L_240; }
    L_25c:
        { const bool taken = r.get(a1) == 0u; r.put(a0, lui(heapHi)); if (taken) { goto L_278; } }
        r.put(a2, lui(fileHi));
        r.put(a0, sx(heap));
        r.put(a2, sx(file));
        r.put(a3, 0x86ull);
        r.jal(0x270u, kAddr_C00024);
        r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
        r.back();
    L_278:
        r.putw(v0, r.w(s2) + r.w(s4));
        st(r.w(s0)+8u, r.get(s3));
        r.putw(v0, r.w(v0) << 3);
        st(r.w(s0)+4u, r.get(s1));
        r.putw(v0, r.w(s1) + r.w(v0));
        st(r.w(s0)+12u, r.get(v0));
    L_290:
        r.restore(frame, s0, 0x30u);
        r.restore(frame, s1, 0x38u);
        r.restore(frame, s2, 0x40u);
        r.restore(frame, s3, 0x48u);
        r.restore(frame, s4, 0x50u);
        r.restore(frame, s5, 0x58u);
        r.restore(frame, ra, 0x60u);
        r.putw(sp, frame + 112u);
        r.ret(0x2acu);
        return;
    }
#endif
}

// orig zettai 0x0028da70, mugen-1 0x002a9d00, mugen-2 0x0028f580, eigou-1 0x002b7cc0, eigou-2 0x002aad80; cluster C06426
// vector<T>::insert_aux of the RA_PadVibrateDefine container (0x14 byte records).
void Game_PadVibrateDefineVectorInsert_C06426(gptr<void> self, gptr<void> position, gptr<const void> value)
{
    insertRecord14(kAddr_Game_PadVibrateDefineVectorInsert_C06426, kData_Label_PadVibrateDefine, kData_File_Repalloc_2e0348,
                   &Game_UninitCopy14_C06429, kAddr_Game_UninitCopy14_C06429, self, position, value);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0028e430, mugen-2 0x0028ff40; cluster C07278
// The same insertion for the RA_CommonWeapon container with its own label and copy callee (only zettai and mugen-2).
void Game_CommonWeaponVectorInsert_C07278(gptr<void> self, gptr<void> position, gptr<const void> value)
{
    insertRecord14(kAddr_Game_CommonWeaponVectorInsert_C07278, kData_Label_CommonWeapon_C07278, kData_File_Repalloc_2e0658,
                   &Game_UninitCopy14_C06228, kAddr_Game_UninitCopy14_C06228, self, position, value);
}

#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002aa8c0, eigou-1 0x002b88e8, eigou-2 0x002ab940; cluster C06440
// vector<T>::insert_aux of the RA_CommonWeapon container with 0x18 byte records (not on zettai and mugen-2).
void Game_CommonWeaponVectorInsert_C06440(gptr<void> self, gptr<void> position, gptr<const void> value)
{
    insertRecord18(kAddr_Game_CommonWeaponVectorInsert_C06440, kData_Label_CommonWeapon_C06440, kData_File_Repalloc_C06440,
                   &Game_UninitCopy18_C06441, kAddr_Game_UninitCopy18_C06441, self, position, value);
}
#endif

GA2_END_DISC_NS
