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
// orig zettai 0x00287740, mugen-1 0x002a3950, mugen-2 0x00289250, eigou-1 0x002b08c0, eigou-2 0x002a49d0; cluster C06324
// vector insert_aux of the RA_EnemyWeaponInfo container (0x48 byte records, copied through C06366): with room the tail moves up one record, at capacity a buffer of twice the count (or one record) is allocated, the records are copied around the new one and the old buffer is released.
void Game_EnemyWeaponInfoVectorInsert_C06324(gptr<void> self, gptr<void> position, gptr<const void> value)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_EnemyWeaponInfoVectorInsert_C06324;
    constexpr uint32_t copyAddr = kAddr_Game_UninitCopyRecords_C06366;
    const auto copyFn = &Game_UninitCopyRecords_C06366;
    // Plain C++: vector<0x48 byte record>::insert_aux of the RA_EnemyWeaponInfo container.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(kData_Label_EnemyWeaponInfo)),
                          gptr<const char>(kData_File_Repalloc_2dee68), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), kData_File_Repalloc_2dee68, 0x86u); };
        // the record grew between releases: 0x48 bytes on zettai and mugen-2, 0x8c on mugen-1 and eigou-2, 0x94 on eigou-1
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t record = 0x48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t record = 0x94u;
#else
        constexpr uint32_t record = 0x8cu;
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
    const uint32_t frame = r.enter(160u);
    r.save(frame, s0, 0x60u);
    r.put(s0, r.get(a0));
    r.save(frame, s2, 0x70u);
    r.put(s2, r.get(a2));
    r.save(frame, s5, 0x88u);
    r.put(s5, r.get(a1));
    r.save(frame, s1, 0x68u);
    r.save(frame, s3, 0x78u);
    r.save(frame, s4, 0x80u);
    r.save(frame, ra, 0x90u);
    r.put(a1, lw(r.w(s0)+8u));
    r.put(v0, lw(r.w(s0)+12u));
    { const bool taken = r.get(a1) == r.get(v0); r.put(v1, r.get(a1)); if (taken) { goto L_380; } }
    { const bool taken = r.get(a1) == 0u; r.putw(v0, r.w(a1) + 0xffffffb8u); if (taken) { goto L_104; } }
    r.put(v1, r.get(v0));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(a1)); if (taken) { goto L_b8; } }
    r.putw(v0, r.w(a1) + 0xfffffff8u);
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
    r.putw(v0, r.w(a1) + 0xfffffff8u);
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
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
    r.put(v1, lw(r.w(s0)+8u));
L_104:
    r.putw(v0, r.w(v1) + 0x48u);
    r.put(v1, r.get(s2) & 0x7u);
    st(r.w(s0)+8u, r.get(v0));
    r.put(v0, r.get(s2));
    { const bool taken = r.get(v1) == 0u; r.put(a1, sx(frame)); if (taken) { goto L_180; } }
    r.putw(v1, r.w(s2) + 0x40u);
L_120:
    r.put(t2, ::ga2::loadHeapWord(r.w(v0)));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a0, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(a0));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(a2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x16cu, 0x120u); goto L_120; } }
    r.put(a0, lw(r.w(s0)+8u)); goto L_1bc;
L_180:
    r.putw(v1, r.w(s2) + 0x40u);
L_184:
    r.put(a3, ::ga2::load<uint64_t>(r.w(v0)));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v0)+8u));
    r.put(t1, ::ga2::load<uint64_t>(r.w(v0)+16u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v0)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(a3));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t0));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x1b0u, 0x184u); goto L_184; } }
    r.put(a0, lw(r.w(s0)+8u));
L_1bc:
    r.put(v1, lui(0x38e3u));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)));
    ::ga2::storeHeapWord(r.w(a1), r.get(t3));
    r.put(v1, r.get(v1) | 0x8e39u);
    r.putw(a3, r.w(a0) + 0xffffff70u);
    r.putw(v0, r.w(a3) - r.w(s5));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    r.mult(a2, r.get(v0), r.get(v1));
    { const bool taken = static_cast<int64_t>(r.get(a2)) <= 0; r.putw(a0, r.w(a0) + 0xffffffb8u); if (taken) { goto L_2bc; } }
L_1f0:
    r.putw(a0, r.w(a0) + 0xffffffb8u);
    r.putw(a3, r.w(a3) + 0xffffffb8u);
    r.put(a1, r.get(a0));
    r.put(v1, r.get(a3));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(v1) + 0x40u); if (taken) { goto L_270; } }
L_210:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(t2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x25cu, 0x210u); goto L_210; } }
     goto L_2a4;
L_270:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x29cu, 0x270u); goto L_270; } }
L_2a4:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    r.putw(a2, r.w(a2) + 0xffffffffu);
    if (static_cast<int64_t>(r.get(a2)) > 0) { r.loop(0x2b4u, 0x1f0u); goto L_1f0; }
L_2bc:
    r.put(a0, r.get(s5));
    r.put(v0, r.get(a0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(v1, sx(frame)); if (taken) { goto L_330; } }
    r.putw(v0, frame + 0x40u);
L_2d0:
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x31cu, 0x2d0u); goto L_2d0; } }
     goto L_368;
L_330:
    r.putw(v0, frame + 0x40u);
L_334:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(a1, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(a1));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x360u, 0x334u); goto L_334; } }
L_368:
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)));
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
     goto L_558;
L_380:
    r.put(a2, lw(r.w(s0)+4u));
    r.put(a0, lui(0x38e3u));
    r.put(a0, r.get(a0) | 0x8e39u);
    r.put(s4, 0x1ull);
    r.putw(v0, r.w(a1) - r.w(a2));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    r.mult(v0, r.get(v0), r.get(a0));
    r.putw(v1, r.w(v0) << 1);
    if (r.get(v0) != 0u) r.put(s4, r.get(v1));
    { const bool taken = r.get(s4) == 0u; r.put(v0, lui(hi16(kData_Label_EnemyWeaponInfo))); if (taken) { goto L_3e8; } }
    r.putw(s3, r.w(s4) << 3);
    r.put(a3, lw(kData_Label_EnemyWeaponInfo));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.putw(a1, r.w(s3) + r.w(s4));
    r.put(t0, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a2, 0x10ull);
    r.put(a0, sx(kData_Heap_Default));
    r.putw(a1, r.w(a1) << 3);
    r.put(t0, sx(kData_File_Repalloc_2dee68));
    r.put(t1, 0x7bull);
    r.jal(0x3d0u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a2, lw(r.w(s0)+4u));
    r.put(s1, r.get(v0)); goto L_3f0;
L_3e8:
    r.put(s1, r.get(zero));
    r.put(s3, r.get(zero));
L_3f0:
    r.put(a0, r.get(a2));
    r.put(a2, r.get(s1));
    r.put(a1, r.get(s5));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 80u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0x400u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(v0)); if (taken) { goto L_4cc; } }
    r.put(v1, r.get(v0));
    r.put(a2, r.get(s2));
    r.put(v0, r.get(a2) | r.get(v1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(a2) + 0x40u); if (taken) { goto L_488; } }
L_428:
    r.put(t2, ::ga2::loadHeapWord(r.w(a2)));
    r.put(t3, ::ga2::loadHeapWord(r.w(a2)+8u));
    r.put(a1, ::ga2::loadHeapWord(r.w(a2)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(a2)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(t2));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x474u, 0x428u); goto L_428; } }
     goto L_4bc;
L_488:
    r.put(t0, ::ga2::load<uint64_t>(r.w(a2)));
    r.put(t1, ::ga2::load<uint64_t>(r.w(a2)+8u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(a2)+16u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(a2)+24u));
    ::ga2::store<uint64_t>(r.w(v1), r.get(t0));
    ::ga2::store<uint64_t>(r.w(v1)+8u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(v1)+16u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(v1)+24u, r.get(t3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x4b4u, 0x488u); goto L_488; } }
L_4bc:
    r.put(v0, ::ga2::loadHeapWord(r.w(a2)));
    ::ga2::storeHeapWord(r.w(v1), r.get(v0));
L_4cc:
    r.putw(v0, r.w(a0) + 0x48u);
    r.put(a0, r.get(s5));
    r.put(a1, lw(r.w(s0)+8u));
    r.put(a2, r.get(v0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 80u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x4e0u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s0)+4u));
    r.put(v1, lw(r.w(s0)+8u));
    r.put(s2, r.get(v0));
    ::ga2::store<uint32_t>(frame + 80u, static_cast<uint32_t>(r.get(a1)));
    { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_524; } }
    r.putw(v0, r.w(v0) + 0x48u);
L_508:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x48u); r.loop(0x51cu, 0x508u); goto L_508; }
L_524:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_540; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2dee68));
    r.put(a3, 0x86ull);
    r.jal(0x538u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_540:
    r.putw(v0, r.w(s3) + r.w(s4));
    st(r.w(s0)+8u, r.get(s2));
    r.putw(v0, r.w(v0) << 3);
    st(r.w(s0)+4u, r.get(s1));
    r.putw(v0, r.w(s1) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
L_558:
    r.restore(frame, s0, 0x60u);
    r.restore(frame, s1, 0x68u);
    r.restore(frame, s2, 0x70u);
    r.restore(frame, s3, 0x78u);
    r.restore(frame, s4, 0x80u);
    r.restore(frame, s5, 0x88u);
    r.restore(frame, ra, 0x90u);
    r.putw(sp, frame + 160u);
    r.ret(0x574u);
    return;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t frame = r.enter(224u);
    r.save(frame, s0, 0xa0u);
    r.put(s0, r.get(a0));
    r.save(frame, s2, 0xb0u);
    r.put(s2, r.get(a2));
    r.save(frame, s5, 0xc8u);
    r.put(s5, r.get(a1));
    r.save(frame, s1, 0xa8u);
    r.save(frame, s3, 0xb8u);
    r.save(frame, s4, 0xc0u);
    r.save(frame, ra, 0xd0u);
    r.put(a1, lw(r.w(s0)+8u));
    r.put(v0, lw(r.w(s0)+12u));
    { const bool taken = r.get(a1) == r.get(v0); r.put(v1, r.get(a1)); if (taken) { goto L_3a0; } }
    { const bool taken = r.get(a1) == 0u; r.putw(v0, r.w(a1) + 0xffffff74u); if (taken) { goto L_10c; } }
    r.put(v1, r.get(v0));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(a1)); if (taken) { goto L_b8; } }
    r.putw(v0, r.w(a1) + 0xfffffff4u);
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
    r.putw(v0, r.w(a1) + 0xfffffff4u);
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
    r.put(a3, lw(r.w(v1)+8u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
    st(r.w(a0)+8u, r.get(a3));
    r.put(v1, lw(r.w(s0)+8u));
L_10c:
    r.putw(v0, r.w(v1) + 0x8cu);
    r.put(v1, r.get(s2) & 0x7u);
    st(r.w(s0)+8u, r.get(v0));
    r.put(v0, r.get(s2));
    { const bool taken = r.get(v1) == 0u; r.put(a1, sx(frame)); if (taken) { goto L_188; } }
    r.putw(v1, r.w(s2) + 0x80u);
L_128:
    r.put(t2, ::ga2::loadHeapWord(r.w(v0)));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a0, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(a0));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(a2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x174u, 0x128u); goto L_128; } }
    r.put(a0, lw(r.w(s0)+8u)); goto L_1c4;
L_188:
    r.putw(v1, r.w(s2) + 0x80u);
L_18c:
    r.put(a3, ::ga2::load<uint64_t>(r.w(v0)));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v0)+8u));
    r.put(t1, ::ga2::load<uint64_t>(r.w(v0)+16u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v0)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(a3));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t0));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x1b8u, 0x18cu); goto L_18c; } }
    r.put(a0, lw(r.w(s0)+8u));
L_1c4:
    r.put(v1, lui(0x8af8u));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)));
    r.put(a2, lw(r.w(v0)+8u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t3));
    r.put(v1, r.get(v1) | 0xaf8bu);
    st(r.w(a1)+8u, r.get(a2));
    r.putw(a3, r.w(a0) + 0xfffffee8u);
    r.putw(v0, r.w(a3) - r.w(s5));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(a2, r.get(v0), r.get(v1));
    { const bool taken = static_cast<int64_t>(r.get(a2)) <= 0; r.putw(a0, r.w(a0) + 0xffffff74u); if (taken) { goto L_2d4; } }
L_200:
    r.putw(a0, r.w(a0) + 0xffffff74u);
    r.putw(a3, r.w(a3) + 0xffffff74u);
    r.put(a1, r.get(a0));
    r.put(v1, r.get(a3));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(v1) + 0x80u); if (taken) { goto L_280; } }
L_220:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(t2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x26cu, 0x220u); goto L_220; } }
     goto L_2b4;
L_280:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x2acu, 0x280u); goto L_280; } }
L_2b4:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(t2, lw(r.w(v1)+8u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    r.putw(a2, r.w(a2) + 0xffffffffu);
    { const bool taken = static_cast<int64_t>(r.get(a2)) > 0; st(r.w(a1)+8u, r.get(t2)); if (taken) { r.loop(0x2ccu, 0x200u); goto L_200; } }
L_2d4:
    r.put(a0, r.get(s5));
    r.put(v0, r.get(a0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(v1, sx(frame)); if (taken) { goto L_348; } }
    r.putw(v0, frame + 0x80u);
L_2e8:
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x334u, 0x2e8u); goto L_2e8; } }
     goto L_380;
L_348:
    r.putw(v0, frame + 0x80u);
L_34c:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(a1, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(a1));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x378u, 0x34cu); goto L_34c; } }
L_380:
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a3, lw(r.w(v1)+8u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
    st(r.w(a0)+8u, r.get(a3)); goto L_590;
L_3a0:
    r.put(a2, lw(r.w(s0)+4u));
    r.put(a0, lui(0x8af8u));
    r.put(a0, r.get(a0) | 0xaf8bu);
    r.put(s3, 0x1ull);
    r.putw(v0, r.w(a1) - r.w(a2));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(v0, r.get(v0), r.get(a0));
    r.putw(v1, r.w(v0) << 1);
    if (r.get(v0) != 0u) r.put(s3, r.get(v1));
    { const bool taken = r.get(s3) == 0u; r.putw(s4, r.w(s3) << 3); if (taken) { goto L_410; } }
    r.put(v0, lui(hi16(kData_Label_EnemyWeaponInfo)));
    r.putw(a1, r.w(s4) + r.w(s3));
    r.put(a3, lw(kData_Label_EnemyWeaponInfo));
    r.putw(a1, r.w(a1) << 2);
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.putw(a1, r.w(a1) - r.w(s3));
    r.put(t0, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a2, 0x10ull);
    r.put(a0, sx(kData_Heap_Default));
    r.putw(a1, r.w(a1) << 2);
    r.put(t0, sx(kData_File_Repalloc_2dee68));
    r.put(t1, 0x7bull);
    r.jal(0x3f8u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a2, lw(r.w(s0)+4u));
    r.put(s1, r.get(v0)); goto L_418;
L_410:
    r.put(s1, r.get(zero));
    r.put(s4, r.get(zero));
L_418:
    r.put(a0, r.get(a2));
    r.put(a2, r.get(s1));
    r.put(a1, r.get(s5));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 144u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0x428u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(v0)); if (taken) { goto L_4fc; } }
    r.put(v1, r.get(v0));
    r.put(a2, r.get(s2));
    r.put(v0, r.get(a2) | r.get(v1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(a2) + 0x80u); if (taken) { goto L_4b0; } }
L_450:
    r.put(t2, ::ga2::loadHeapWord(r.w(a2)));
    r.put(t3, ::ga2::loadHeapWord(r.w(a2)+8u));
    r.put(a1, ::ga2::loadHeapWord(r.w(a2)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(a2)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(t2));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x49cu, 0x450u); goto L_450; } }
     goto L_4e4;
L_4b0:
    r.put(t0, ::ga2::load<uint64_t>(r.w(a2)));
    r.put(t1, ::ga2::load<uint64_t>(r.w(a2)+8u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(a2)+16u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(a2)+24u));
    ::ga2::store<uint64_t>(r.w(v1), r.get(t0));
    ::ga2::store<uint64_t>(r.w(v1)+8u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(v1)+16u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(v1)+24u, r.get(t3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x4dcu, 0x4b0u); goto L_4b0; } }
L_4e4:
    r.put(v0, ::ga2::loadHeapWord(r.w(a2)));
    r.put(a1, lw(r.w(a2)+8u));
    ::ga2::storeHeapWord(r.w(v1), r.get(v0));
    st(r.w(v1)+8u, r.get(a1));
L_4fc:
    r.putw(v0, r.w(a0) + 0x8cu);
    r.put(a0, r.get(s5));
    r.put(a1, lw(r.w(s0)+8u));
    r.put(a2, r.get(v0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 144u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x510u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s0)+4u));
    r.put(v1, lw(r.w(s0)+8u));
    r.put(s2, r.get(v0));
    ::ga2::store<uint32_t>(frame + 144u, static_cast<uint32_t>(r.get(a1)));
    { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_554; } }
    r.putw(v0, r.w(v0) + 0x8cu);
L_538:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x8cu); r.loop(0x54cu, 0x538u); goto L_538; }
L_554:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_570; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2dee68));
    r.put(a3, 0x86ull);
    r.jal(0x568u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_570:
    r.putw(v0, r.w(s4) + r.w(s3));
    st(r.w(s0)+8u, r.get(s2));
    r.putw(v0, r.w(v0) << 2);
    st(r.w(s0)+4u, r.get(s1));
    r.putw(v0, r.w(v0) - r.w(s3));
    r.putw(v0, r.w(v0) << 2);
    r.putw(v0, r.w(s1) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
L_590:
    r.restore(frame, s0, 0xa0u);
    r.restore(frame, s1, 0xa8u);
    r.restore(frame, s2, 0xb0u);
    r.restore(frame, s3, 0xb8u);
    r.restore(frame, s4, 0xc0u);
    r.restore(frame, s5, 0xc8u);
    r.restore(frame, ra, 0xd0u);
    r.putw(sp, frame + 224u);
    r.ret(0x5acu);
    return;
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t frame = r.enter(240u);
    r.save(frame, s0, 0xb0u);
    r.put(s0, r.get(a0));
    r.save(frame, s2, 0xc0u);
    r.put(s2, r.get(a2));
    r.save(frame, s5, 0xd8u);
    r.put(s5, r.get(a1));
    r.save(frame, s1, 0xb8u);
    r.save(frame, s3, 0xc8u);
    r.save(frame, s4, 0xd0u);
    r.save(frame, ra, 0xe0u);
    r.put(a1, lw(r.w(s0)+8u));
    r.put(v0, lw(r.w(s0)+12u));
    { const bool taken = r.get(a1) == r.get(v0); r.put(v1, r.get(a1)); if (taken) { goto L_3e0; } }
    { const bool taken = r.get(a1) == 0u; r.putw(v0, r.w(a1) + 0xffffff6cu); if (taken) { goto L_11c; } }
    r.put(v1, r.get(v0));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(a1)); if (taken) { goto L_b8; } }
    r.putw(v0, r.w(a1) + 0xffffffecu);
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
    r.putw(v0, r.w(a1) + 0xffffffecu);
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
    r.put(t0, lw(r.w(v1)+16u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a3));
    st(r.w(a0)+16u, r.get(t0));
    r.put(v1, lw(r.w(s0)+8u));
L_11c:
    r.putw(v0, r.w(v1) + 0x94u);
    r.put(v1, r.get(s2) & 0x7u);
    st(r.w(s0)+8u, r.get(v0));
    r.put(v0, r.get(s2));
    { const bool taken = r.get(v1) == 0u; r.put(a1, sx(frame)); if (taken) { goto L_198; } }
    r.putw(v1, r.w(s2) + 0x80u);
L_138:
    r.put(t2, ::ga2::loadHeapWord(r.w(v0)));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a0, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(a0));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(a2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x184u, 0x138u); goto L_138; } }
    r.put(a0, lw(r.w(s0)+8u)); goto L_1d4;
L_198:
    r.putw(v1, r.w(s2) + 0x80u);
L_19c:
    r.put(a3, ::ga2::load<uint64_t>(r.w(v0)));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v0)+8u));
    r.put(t1, ::ga2::load<uint64_t>(r.w(v0)+16u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v0)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(a3));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t0));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t2));
    r.putw(v0, r.w(v0) + 0x20u);
    { const bool taken = r.get(v0) != r.get(v1); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x1c8u, 0x19cu); goto L_19c; } }
    r.put(a0, lw(r.w(s0)+8u));
L_1d4:
    r.put(v1, lui(0x914cu));
    r.put(t3, ::ga2::loadHeapWord(r.w(v0)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a3, lw(r.w(v0)+16u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(a2));
    r.put(v1, r.get(v1) | 0x1badu);
    st(r.w(a1)+16u, r.get(a3));
    r.putw(a3, r.w(a0) + 0xfffffed8u);
    r.putw(v0, r.w(a3) - r.w(s5));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(a2, r.get(v0), r.get(v1));
    { const bool taken = static_cast<int64_t>(r.get(a2)) <= 0; r.putw(a0, r.w(a0) + 0xffffff6cu); if (taken) { goto L_304; } }
L_220:
    r.putw(a0, r.w(a0) + 0xffffff6cu);
    r.putw(a3, r.w(a3) + 0xffffff6cu);
    r.put(a1, r.get(a0));
    r.put(v1, r.get(a3));
    r.put(v0, r.get(v1) | r.get(a1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(v1) + 0x80u); if (taken) { goto L_2a0; } }
L_240:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(t2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t2));
    ::ga2::storeHeapWord(r.w(a1)+16u, r.get(t3));
    ::ga2::storeHeapWord(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x28cu, 0x240u); goto L_240; } }
     goto L_2d4;
L_2a0:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(t0, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a1), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a1)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a1)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a1)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a1, r.w(a1) + 0x20u); if (taken) { r.loop(0x2ccu, 0x2a0u); goto L_2a0; } }
L_2d4:
    r.put(t1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(t2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t3, lw(r.w(v1)+16u));
    ::ga2::storeHeapWord(r.w(a1), r.get(t1));
    ::ga2::storeHeapWord(r.w(a1)+8u, r.get(t2));
    r.putw(a2, r.w(a2) + 0xffffffffu);
    { const bool taken = static_cast<int64_t>(r.get(a2)) > 0; st(r.w(a1)+16u, r.get(t3)); if (taken) { r.loop(0x2fcu, 0x220u); goto L_220; } }
L_304:
    r.put(a0, r.get(s5));
    r.put(v0, r.get(a0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.put(v1, sx(frame)); if (taken) { goto L_378; } }
    r.putw(v0, frame + 0x80u);
L_318:
    r.put(a1, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(v1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a1));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(t0));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x364u, 0x318u); goto L_318; } }
     goto L_3b0;
L_378:
    r.putw(v0, frame + 0x80u);
L_37c:
    r.put(t1, ::ga2::load<uint64_t>(r.w(v1)));
    r.put(t2, ::ga2::load<uint64_t>(r.w(v1)+8u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(v1)+16u));
    r.put(a1, ::ga2::load<uint64_t>(r.w(v1)+24u));
    ::ga2::store<uint64_t>(r.w(a0), r.get(t1));
    ::ga2::store<uint64_t>(r.w(a0)+8u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(a0)+16u, r.get(t3));
    ::ga2::store<uint64_t>(r.w(a0)+24u, r.get(a1));
    r.putw(v1, r.w(v1) + 0x20u);
    { const bool taken = r.get(v1) != r.get(v0); r.putw(a0, r.w(a0) + 0x20u); if (taken) { r.loop(0x3a8u, 0x37cu); goto L_37c; } }
L_3b0:
    r.put(a2, ::ga2::loadHeapWord(r.w(v1)));
    r.put(a3, ::ga2::loadHeapWord(r.w(v1)+8u));
    r.put(t0, lw(r.w(v1)+16u));
    ::ga2::storeHeapWord(r.w(a0), r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(a3));
    st(r.w(a0)+16u, r.get(t0)); goto L_5e0;
L_3e0:
    r.put(a2, lw(r.w(s0)+4u));
    r.put(a0, lui(0x914cu));
    r.put(a0, r.get(a0) | 0x1badu);
    r.put(s3, 0x1ull);
    r.putw(v0, r.w(a1) - r.w(a2));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.mult(v0, r.get(v0), r.get(a0));
    r.putw(v1, r.w(v0) << 1);
    if (r.get(v0) != 0u) r.put(s3, r.get(v1));
    { const bool taken = r.get(s3) == 0u; r.putw(s4, r.w(s3) << 3); if (taken) { goto L_450; } }
    r.put(v0, lui(hi16(kData_Label_EnemyWeaponInfo)));
    r.putw(a1, r.w(s4) + r.w(s3));
    r.put(a3, lw(kData_Label_EnemyWeaponInfo));
    r.putw(a1, r.w(a1) << 2);
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.putw(a1, r.w(a1) + r.w(s3));
    r.put(t0, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a2, 0x10ull);
    r.put(a0, sx(kData_Heap_Default));
    r.putw(a1, r.w(a1) << 2);
    r.put(t0, sx(kData_File_Repalloc_2dee68));
    r.put(t1, 0x7bull);
    r.jal(0x438u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a2, lw(r.w(s0)+4u));
    r.put(s1, r.get(v0)); goto L_458;
L_450:
    r.put(s1, r.get(zero));
    r.put(s4, r.get(zero));
L_458:
    r.put(a0, r.get(a2));
    r.put(a2, r.get(s1));
    r.put(a1, r.get(s5));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 160u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0x468u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    { const bool taken = r.get(v0) == 0u; r.put(a0, r.get(v0)); if (taken) { goto L_54c; } }
    r.put(v1, r.get(v0));
    r.put(a2, r.get(s2));
    r.put(v0, r.get(a2) | r.get(v1));
    r.put(v0, r.get(v0) & 0x7u);
    { const bool taken = r.get(v0) == 0u; r.putw(v0, r.w(a2) + 0x80u); if (taken) { goto L_4f0; } }
L_490:
    r.put(t2, ::ga2::loadHeapWord(r.w(a2)));
    r.put(t3, ::ga2::loadHeapWord(r.w(a2)+8u));
    r.put(a1, ::ga2::loadHeapWord(r.w(a2)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(a2)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(t2));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(t3));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x4dcu, 0x490u); goto L_490; } }
     goto L_524;
L_4f0:
    r.put(t0, ::ga2::load<uint64_t>(r.w(a2)));
    r.put(t1, ::ga2::load<uint64_t>(r.w(a2)+8u));
    r.put(t2, ::ga2::load<uint64_t>(r.w(a2)+16u));
    r.put(t3, ::ga2::load<uint64_t>(r.w(a2)+24u));
    ::ga2::store<uint64_t>(r.w(v1), r.get(t0));
    ::ga2::store<uint64_t>(r.w(v1)+8u, r.get(t1));
    ::ga2::store<uint64_t>(r.w(v1)+16u, r.get(t2));
    ::ga2::store<uint64_t>(r.w(v1)+24u, r.get(t3));
    r.putw(a2, r.w(a2) + 0x20u);
    { const bool taken = r.get(a2) != r.get(v0); r.putw(v1, r.w(v1) + 0x20u); if (taken) { r.loop(0x51cu, 0x4f0u); goto L_4f0; } }
L_524:
    r.put(v0, ::ga2::loadHeapWord(r.w(a2)));
    r.put(a1, ::ga2::loadHeapWord(r.w(a2)+8u));
    r.put(a3, lw(r.w(a2)+16u));
    ::ga2::storeHeapWord(r.w(v1), r.get(v0));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(a1));
    st(r.w(v1)+16u, r.get(a3));
L_54c:
    r.putw(v0, r.w(a0) + 0x94u);
    r.put(a0, r.get(s5));
    r.put(a1, lw(r.w(s0)+8u));
    r.put(a2, r.get(v0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 160u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x560u, copyAddr);
    { const auto p = copyFn(r.get(a0), r.get(a1), r.get(a2)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s0)+4u));
    r.put(v1, lw(r.w(s0)+8u));
    r.put(s2, r.get(v0));
    ::ga2::store<uint32_t>(frame + 160u, static_cast<uint32_t>(r.get(a1)));
    { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_5a4; } }
    r.putw(v0, r.w(v0) + 0x94u);
L_588:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x94u); r.loop(0x59cu, 0x588u); goto L_588; }
L_5a4:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_5c0; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2dee68)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2dee68));
    r.put(a3, 0x86ull);
    r.jal(0x5b8u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_5c0:
    r.putw(v0, r.w(s4) + r.w(s3));
    st(r.w(s0)+8u, r.get(s2));
    r.putw(v0, r.w(v0) << 2);
    st(r.w(s0)+4u, r.get(s1));
    r.putw(v0, r.w(v0) + r.w(s3));
    r.putw(v0, r.w(v0) << 2);
    r.putw(v0, r.w(s1) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
L_5e0:
    r.restore(frame, s0, 0xb0u);
    r.restore(frame, s1, 0xb8u);
    r.restore(frame, s2, 0xc0u);
    r.restore(frame, s3, 0xc8u);
    r.restore(frame, s4, 0xd0u);
    r.restore(frame, s5, 0xd8u);
    r.restore(frame, ra, 0xe0u);
    r.putw(sp, frame + 240u);
    r.ret(0x5fcu);
    return;
#endif
}

GA2_END_DISC_NS
