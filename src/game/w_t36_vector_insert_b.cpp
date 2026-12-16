// t36: vector<T>::insert_aux of RA_* repalloc containers with larger records (common/repalloc.h; Ghidra files
// gap/game/scream_to_end_02 and _04). The vector is the triple at +4 (begin), +8 (end), +0xc (capacity); the stock
// code differs between discs, so each distinct listing is its own block.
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
// orig zettai 0x00287cc0, mugen-1 0x002a3f08, mugen-2 0x002897d0, eigou-1 0x002b0ec8, eigou-2 0x002a4f88; cluster C06325
// vector insert_aux of the RA_CommonWeaponInfo container (0x80 byte records, copied through C06367).
void Game_CommonWeaponInfoVectorInsert_C06325(gptr<void> self, gptr<void> position, gptr<const void> value)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_CommonWeaponInfoVectorInsert_C06325;
    constexpr uint32_t copyAddr = kAddr_Game_UninitCopyRecords_C06367;
    const auto copyFn = &Game_UninitCopyRecords_C06367;
    // Plain C++: vector<0x80 byte record>::insert_aux of the RA_CommonWeaponInfo container.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(kData_Label_CommonWeaponInfo)),
                          gptr<const char>(kData_File_Repalloc_2dee68), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), kData_File_Repalloc_2dee68, 0x86u); };
        // 0x7c bytes on zettai and mugen-2, 0x80 on the other discs
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t record = 0x7cu;
#else
        constexpr uint32_t record = 0x80u;
#endif
        rd::vectorInsertAux<record>(self.addr, position.addr, value.addr, allocate, release,
                                [&](uint32_t first, uint32_t last, uint32_t dest) { return copyFn(first, last, dest).addr; });
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(position.addr));
    r.arg(a2, sx(value.addr));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t frame = r.enter(208u);
    r.save(frame, s0, 0x90u);
    r.put(s0, r.get(a0));
    r.save(frame, s2, 0xa0u);
    r.put(s2, r.get(a2));
    r.save(frame, s5, 0xb8u);
    r.put(s5, r.get(a1));
    r.save(frame, s1, 0x98u);
    r.save(frame, s3, 0xa8u);
    r.save(frame, s4, 0xb0u);
    r.save(frame, ra, 0xc0u);
    r.put(a1, lw(r.w(s0)+8u));
    r.put(v0, lw(r.w(s0)+12u));
    { const bool taken = r.get(a1) == r.get(v0); r.put(v1, r.get(a1)); if (taken) { goto L_420; } }
    { const bool taken = r.get(a1) == 0u; r.putw(v0, r.w(a1) + 0xffffff84u); if (taken) { goto L_12c; } }
    r.put(v1, r.get(v0));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(a1)); if (taken) { goto L_b8; } }
    r.putw(v0, r.w(a1) + 0xffffffe4u);
L_5c:
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0xa8u, 0x5cu); goto L_5c; } }
     goto L_f0;
L_b8:
    r.putw(v0, r.w(a1) + 0xffffffe4u);
L_bc:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(a1, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(a1));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0xe8u, 0xbcu); goto L_bc; } }
L_f0:
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t1, lw(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(t0));
    st(r.w(a0)+24u, r.get(t1));
    r.put(v1, lw(r.w(s0)+8u));
L_12c:
    r.putw(v0, r.w(v1) + 0x7cu);
    r.put(v1, r.get(s2) & 0x7u);
    st(r.w(s0)+8u, r.get(v0));
    r.put(v0, r.get(s2));
    { const bool taken = r.get(v1) == 0u; r.put(a1, sx(frame)); if (taken) { goto L_1a8; } }
    r.putw(v1, r.w(s2) + 0x60u);
L_148:
    r.put(t2, ::ga2::loadHeapWord(r.w(v0)));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a0, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(a0));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(a2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x194u, 0x148u); goto L_148; } }
    r.put(a0, lw(r.w(s0)+8u)); goto L_1e4;
L_1a8:
    r.putw(v1, r.w(s2) + 0x60u);
L_1ac:
    r.put(a3, ::ga2::load<uint64_t>(r.w(v0)));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v0)+8u));
    r.put(t1, ::ga2::load<uint64_t>(r.w(v0)+16u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v0)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(a3));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t0));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x1d8u, 0x1acu); goto L_1ac; } }
    r.put(a0, lw(r.w(s0)+8u));
L_1e4:
    r.put(v1, lui(0xbdefu));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(t0, lw(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(a3));
    r.put(v1, r.get(v1) | 0x7bdfu);
    st(r.w(a1)+24u, r.get(t0));
    r.putw(a3, r.w(a0) + 0xffffff08u);
    r.putw(v0, r.w(a3) - r.w(s5));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(a2, r.get(v0), r.get(v1));
    { const bool taken = static_cast<int64_t>(r.get(a2)) <= 0; r.putw(a0, r.w(a0) + 0xffffff84u); if (taken) { goto L_334; } }
L_240:
    r.putw(a0, r.w(a0) + 0xffffff84u);
    r.putw(a3, r.w(a3) + 0xffffff84u);
    r.put(a1, r.get(a0));
    r.put(v1, r.get(a3));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(v1) + 0x60u); if (taken) { goto L_2c0; } }
L_260:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(t2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x2acu, 0x260u); goto L_260; } }
     goto L_2f4;
L_2c0:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x2ecu, 0x2c0u); goto L_2c0; } }
L_2f4:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(t2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(v0, lw(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(t3));
    r.putw(a2, r.w(a2) + 0xffffffffu);
    { const bool taken = static_cast<int64_t>(r.get(a2)) > 0; st(r.w(a1)+24u, r.get(v0)); if (taken) { r.loop(0x32cu, 0x240u); goto L_240; } }
L_334:
    r.put(a0, r.get(s5));
    r.put(v0, r.get(a0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(v1, sx(frame)); if (taken) { goto L_3a8; } }
    r.putw(v0, frame + 0x60u);
L_348:
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x394u, 0x348u); goto L_348; } }
     goto L_3e0;
L_3a8:
    r.putw(v0, frame + 0x60u);
L_3ac:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(a1, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(a1));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x3d8u, 0x3acu); goto L_3ac; } }
L_3e0:
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t1, lw(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(t0));
    st(r.w(a0)+24u, r.get(t1)); goto L_620;
L_420:
    r.put(a2, lw(r.w(s0)+4u));
    r.put(a0, lui(0xbdefu));
    r.put(a0, r.get(a0) | 0x7bdfu);
    r.put(s4, 0x1ull);
    r.putw(v0, r.w(a1) - r.w(a2));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(v0, r.get(v0), r.get(a0));
    r.putw(v1, r.w(v0) << 1);
    if (r.get(v0) != 0u) r.put(s4, r.get(v1));
    { const bool taken = r.get(s4) == 0u; r.put(v0, lui(hi16(kData_Label_CommonWeaponInfo))); if (taken) { goto L_488; } }
    r.putw(s3, r.w(s4) << 5);
    r.put(a3, lw(kData_Label_CommonWeaponInfo));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.putw(a1, r.w(s3) - r.w(s4));
    r.put(t0, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a2, 0x10ull);
    r.put(a0, sx(kData_Heap_Default));
    r.putw(a1, r.w(a1) << 2);
    r.put(t0, sx(kData_File_Repalloc_2dee68));
    r.put(t1, 0x7bull);
    r.jal(0x470u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a2, lw(r.w(s0)+4u));
    r.put(s1, r.get(v0)); goto L_490;
L_488:
    r.put(s1, r.get(zero));
    r.put(s3, r.get(zero));
L_490:
    r.put(a0, r.get(a2));
    r.put(a2, r.get(s1));
    r.put(a1, r.get(s5));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 128u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0x4a0u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(v0)); if (taken) { goto L_594; } }
    r.put(v1, r.get(v0));
    r.put(a2, r.get(s2));
    r.put(v0, r.get(a2) | r.get(v1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(a2) + 0x60u); if (taken) { goto L_528; } }
L_4c8:
    r.put(t2, ::ga2::loadHeapWord(r.w(a2)));
    r.put(t3, ::ga2::loadHeapWord(r.w(a2)+8u));
    r.put(a1, ::ga2::loadHeapWord(r.w(a2)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(a2)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(t2));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x514u, 0x4c8u); goto L_4c8; } }
     goto L_55c;
L_528:
    r.put(t0, ::ga2::load<uint64_t>(r.w(a2)));
    r.put(t1, ::ga2::load<uint64_t>(r.w(a2)+8u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(a2)+16u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(a2)+24u));
    ::ga2::store<uint64_t>(r.w(v1), r.get(t0));
    ::ga2::store<uint64_t>(r.w(v1)+8u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(v1)+16u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(v1)+24u, r.get(t3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x554u, 0x528u); goto L_528; } }
L_55c:
    r.put(v0, ::ga2::loadHeapWord(r.w(a2)));
    r.put(a1, ::ga2::loadHeapWord(r.w(a2)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(a2)+16u));
    r.put(t0, lw(r.w(a2)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(v0));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a3));
    st(r.w(v1)+24u, r.get(t0));
L_594:
    r.putw(v0, r.w(a0) + 0x7cu);
    r.put(a0, r.get(s5));
    r.put(a1, lw(r.w(s0)+8u));
    r.put(a2, r.get(v0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 128u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x5a8u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s0)+4u));
    r.put(v1, lw(r.w(s0)+8u));
    r.put(s2, r.get(v0));
    ::ga2::store<uint32_t>(frame + 128u, static_cast<uint32_t>(r.get(a1)));
    { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_5ec; } }
    r.putw(v0, r.w(v0) + 0x7cu);
L_5d0:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x7cu); r.loop(0x5e4u, 0x5d0u); goto L_5d0; }
L_5ec:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_608; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2dee68));
    r.put(a3, 0x86ull);
    r.jal(0x600u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_608:
    r.putw(v0, r.w(s3) - r.w(s4));
    st(r.w(s0)+8u, r.get(s2));
    r.putw(v0, r.w(v0) << 2);
    st(r.w(s0)+4u, r.get(s1));
    r.putw(v0, r.w(s1) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
L_620:
    r.restore(frame, s0, 0x90u);
    r.restore(frame, s1, 0x98u);
    r.restore(frame, s2, 0xa0u);
    r.restore(frame, s3, 0xa8u);
    r.restore(frame, s4, 0xb0u);
    r.restore(frame, s5, 0xb8u);
    r.restore(frame, ra, 0xc0u);
    r.putw(sp, frame + 208u);
    r.ret(0x63cu);
    return;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t frame = r.enter(192u);
    r.save(frame, s0, 0x90u);
    r.put(s0, r.get(a0));
    r.save(frame, s2, 0xa0u);
    r.put(s2, r.get(a2));
    r.save(frame, s4, 0xb0u);
    r.put(s4, r.get(a1));
    r.save(frame, s1, 0x98u);
    r.save(frame, s3, 0xa8u);
    r.save(frame, ra, 0xb8u);
    r.put(a3, lw(r.w(s0)+8u));
    r.put(v0, lw(r.w(s0)+12u));
    { const bool taken = r.get(a3) == r.get(v0); r.put(v1, r.get(a3)); if (taken) { goto L_320; } }
    { const bool taken = r.get(a3) == 0u; r.putw(v0, r.w(a3) + 0xffffff80u); if (taken) { goto L_e8; } }
    r.put(v1, r.get(v0));
    r.put(v0, r.get(v1) | r.get(a3));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(a3)); if (taken) { goto L_b0; } }
L_54:
    r.put(v0, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(v0));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(a3); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0xa0u, 0x54u); goto L_54; } }
    r.put(v1, lw(r.w(s0)+8u)); goto L_e8;
L_b0:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(v0, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(v0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(a3); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0xdcu, 0xb0u); goto L_b0; } }
    r.put(v1, lw(r.w(s0)+8u));
L_e8:
    r.putw(v0, r.w(v1) + 0x80u);
    r.put(v1, r.get(s2) & 0x7u);
    st(r.w(s0)+8u, r.get(v0));
    r.put(v0, r.get(s2));
    { const bool taken = r.get(v1) == 0u; r.put(a0, sx(frame)); if (taken) { goto L_160; } }
    r.putw(v1, r.w(s2) + 0x80u);
L_104:
    r.put(a1, ::ga2::loadHeapWord(r.w(v0)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x150u, 0x104u); goto L_104; } }
    r.put(v1, lw(r.w(s0)+8u)); goto L_19c;
L_160:
    r.putw(v1, r.w(s2) + 0x80u);
L_164:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v0)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v0)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v0)+16u));
    r.put(a1, ::ga2::load<uint64_t>(r.w(v0)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(a1));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x190u, 0x164u); goto L_164; } }
    r.put(v1, lw(r.w(s0)+8u));
L_19c:
    r.putw(t0, r.w(v1) + 0xffffff00u);
    r.putw(v0, r.w(t0) - r.w(s4));
    r.putw(a3, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 7));
    { const bool taken = static_cast<int64_t>(r.get(a3)) <= 0; r.putw(v1, r.w(v1) + 0xffffff80u); if (taken) { goto L_270; } }
    r.putw(v1, r.w(v1) + 0xffffff80u);
L_1b8:
    r.putw(t0, r.w(t0) + 0xffffff80u);
    r.put(a2, r.get(v1));
    r.put(a1, r.get(t0));
    r.put(v0, r.get(a1) | r.get(a2));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(a1) + 0x80u); if (taken) { goto L_230; } }
L_1d4:
    r.put(t1, ::ga2::loadHeapWord(r.w(a1)));
    r.put(t2, ::ga2::loadHeapWord(r.w(a1)+8u));
    r.put(t3, ::ga2::loadHeapWord(r.w(a1)+16u));
    r.put(a0, ::ga2::loadHeapWord(r.w(a1)+24u));
    ::ga2::storeHeapWord(r.w(a2), r.get(t1));
    ::ga2::storeHeapWord(r.w(a2)+8u, r.get(t2));
    ::ga2::storeHeapWord(r.w(a2)+16u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a2)+24u, r.get(a0));
    r.putw(a1, r.w(a1) + 0x20u);
    { const bool taken = r.get(a1) != r.get(v0); r.putw(a2, r.w(a2) + 0x20u); if (taken) { r.loop(0x220u, 0x1d4u); goto L_1d4; } }
    r.putw(a3, r.w(a3) + 0xffffffffu); goto L_268;
L_230:
    r.put(t1, ::ga2::load<uint64_t>(r.w(a1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(a1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(a1)+16u));
    r.put(a0, ::ga2::load<uint64_t>(r.w(a1)+24u));
    ::ga2::store<uint64_t>(r.w(a2), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a2)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a2)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a2)+24u, r.get(a0));
    r.putw(a1, r.w(a1) + 0x20u);
    { const bool taken = r.get(a1) != r.get(v0); r.putw(a2, r.w(a2) + 0x20u); if (taken) { r.loop(0x25cu, 0x230u); goto L_230; } }
    r.putw(a3, r.w(a3) + 0xffffffffu);
L_268:
    { const bool taken = static_cast<int64_t>(r.get(a3)) > 0; r.putw(v1, r.w(v1) + 0xffffff80u); if (taken) { r.loop(0x268u, 0x1b8u); goto L_1b8; } }
L_270:
    r.put(a0, r.get(s4));
    r.put(v0, r.get(a0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(v1, sx(frame)); if (taken) { goto L_2e0; } }
    r.putw(v0, frame + 0x80u);
L_284:
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x2d0u, 0x284u); goto L_284; } }
    r.restore(frame, s0, 0x90u); goto L_4cc;
L_2e0:
    r.putw(v0, frame + 0x80u);
L_2e4:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(a1, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(a1));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x310u, 0x2e4u); goto L_2e4; } }
    r.restore(frame, s0, 0x90u); goto L_4cc;
L_320:
    r.put(a0, lw(r.w(s0)+4u));
    r.put(a1, 0x1ull);
    r.putw(v0, r.w(a3) - r.w(a0));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 7));
    r.putw(v1, r.w(v0) << 1);
    if (r.get(v0) != 0u) r.put(a1, r.get(v1));
    { const bool taken = r.get(a1) == 0u; r.put(v0, lui(hi16(kData_Label_CommonWeaponInfo))); if (taken) { goto L_378; } }
    r.putw(s3, r.w(a1) << 7);
    r.put(a3, lw(kData_Label_CommonWeaponInfo));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.put(t0, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(t0, sx(kData_File_Repalloc_2dee68));
    r.put(a1, r.get(s3));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x360u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a0, lw(r.w(s0)+4u));
    r.put(s1, r.get(v0)); goto L_380;
L_378:
    r.put(s1, r.get(zero));
    r.put(s3, r.get(zero));
L_380:
    r.put(a1, r.get(s4));
    r.put(a2, r.get(s1));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 128u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0x38cu, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(v0)); if (taken) { goto L_444; } }
    r.put(v1, r.get(v0));
    r.put(a2, r.get(s2));
    r.put(v0, r.get(a2) | r.get(v1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(a2) + 0x80u); if (taken) { goto L_410; } }
L_3b4:
    r.put(a3, ::ga2::loadHeapWord(r.w(a2)));
    r.put(t0, ::ga2::loadHeapWord(r.w(a2)+8u));
    r.put(t1, ::ga2::loadHeapWord(r.w(a2)+16u));
    r.put(t2, ::ga2::loadHeapWord(r.w(a2)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(a3));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(t0));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(t1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(t2));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x400u, 0x3b4u); goto L_3b4; } }
    r.putw(v0, r.w(a0) + 0x80u); goto L_448;
L_410:
    r.put(t3, ::ga2::load<uint64_t>(r.w(a2)));
    r.put(a1, ::ga2::load<uint64_t>(r.w(a2)+8u));
    r.put(a3, ::ga2::load<uint64_t>(r.w(a2)+16u));
    r.put(t0, ::ga2::load<uint64_t>(r.w(a2)+24u));
    ::ga2::store<uint64_t>(r.w(v1), r.get(t3));
    ::ga2::store<uint64_t>(r.w(v1)+8u, r.get(a1));
    ::ga2::store<uint64_t>(r.w(v1)+16u, r.get(a3));
    ::ga2::store<uint64_t>(r.w(v1)+24u, r.get(t0));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x43cu, 0x410u); goto L_410; } }
L_444:
    r.putw(v0, r.w(a0) + 0x80u);
L_448:
    r.put(a0, r.get(s4));
    r.put(a1, lw(r.w(s0)+8u));
    r.put(a2, r.get(v0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 128u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x458u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s0)+4u));
    r.put(v1, lw(r.w(s0)+8u));
    r.put(s2, r.get(v0));
    ::ga2::store<uint32_t>(frame + 128u, static_cast<uint32_t>(r.get(a1)));
    { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_49c; } }
    r.putw(v0, r.w(v0) + 0x80u);
L_480:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x80u); r.loop(0x494u, 0x480u); goto L_480; }
L_49c:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_4b8; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2dee68));
    r.put(a3, 0x86ull);
    r.jal(0x4b0u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_4b8:
    r.putw(v0, r.w(s1) + r.w(s3));
    st(r.w(s0)+8u, r.get(s2));
    st(r.w(s0)+12u, r.get(v0));
    st(r.w(s0)+4u, r.get(s1));
    r.restore(frame, s0, 0x90u);
L_4cc:
    r.restore(frame, s1, 0x98u);
    r.restore(frame, s2, 0xa0u);
    r.restore(frame, s3, 0xa8u);
    r.restore(frame, s4, 0xb0u);
    r.restore(frame, ra, 0xb8u);
    r.putw(sp, frame + 192u);
    r.ret(0x4e0u);
    return;
#endif
}

GA2_END_DISC_NS
