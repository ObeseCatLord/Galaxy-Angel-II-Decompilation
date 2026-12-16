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
// orig zettai 0x0028d678, mugen-1 0x002a9908, mugen-2 0x0028f188, eigou-1 0x002b78c8, eigou-2 0x002aa988; cluster C06425
// vector insert_aux of the RA_CameraVibrateDefine container (0x38 byte records, copied through Common_CopyRange38).
void Game_CameraVibrateDefineVectorInsert_C06425(gptr<void> self, gptr<void> position, gptr<const void> value)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Game_CameraVibrateDefineVectorInsert_C06425;
    constexpr uint32_t copyAddr = kAddr_Common_CopyRange38;
    const auto copyFn = &Common_CopyRange38;
    // Plain C++: vector<0x38 byte record>::insert_aux of the RA_CameraVibrateDefine container.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const auto allocate = [&](uint32_t bytes) {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::load<uint32_t>(kData_Label_CameraVibrateDefine)),
                          gptr<const char>(kData_File_Repalloc_2e0348), 0x7bu).addr;
        };
        const auto release = [&](uint32_t p) { C00024(gptr<void>(kData_Heap_Default), gptr<void>(p), kData_File_Repalloc_2e0348, 0x86u); };
        rd::vectorInsertAux<0x38u>(self.addr, position.addr, value.addr, allocate, release,
                                [&](uint32_t first, uint32_t last, uint32_t dest) { return copyFn(gptr<void>(first), gptr<void>(last), gptr<void>(dest)).addr; });
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(position.addr));
    r.arg(a2, sx(value.addr));
    const uint32_t frame = r.enter(144u);
    r.save(frame, s0, 0x50u);
    r.put(s0, r.get(a0));
    r.save(frame, s3, 0x68u);
    r.put(s3, r.get(a1));
    r.save(frame, s5, 0x78u);
    r.put(s5, r.get(a2));
    r.save(frame, s1, 0x58u);
    r.save(frame, s2, 0x60u);
    r.save(frame, s4, 0x70u);
    r.save(frame, ra, 0x80u);
    r.put(v1, lw(r.w(s0)+8u));
    r.put(v0, lw(r.w(s0)+12u));
    { const bool taken = r.get(v1) == r.get(v0); r.put(a2, r.get(v1)); if (taken) { goto L_248; } }
    { const bool taken = r.get(v1) == 0u; r.putw(v0, r.w(v1) + 0xffffffc8u); if (taken) { goto L_b8; } }
    r.put(a0, ::ga2::loadHeapWord(r.w(v0)));
    r.put(a1, ::ga2::loadHeapWord(r.w(v0)+8u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(v0)+24u));
    ::ga2::storeHeapWord(r.w(v1), r.get(a0));
    ::ga2::storeHeapWord(r.w(v1)+8u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+16u, r.get(a2));
    ::ga2::storeHeapWord(r.w(v1)+24u, r.get(a3));
    r.put(a0, ::ga2::loadHeapWord(r.w(v0)+32u));
    r.put(a1, ::ga2::loadHeapWord(r.w(v0)+40u));
    r.put(a2, ::ga2::loadHeapWord(r.w(v0)+48u));
    ::ga2::storeHeapWord(r.w(v1)+32u, r.get(a0));
    ::ga2::storeHeapWord(r.w(v1)+40u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v1)+48u, r.get(a2));
    r.put(a2, lw(r.w(s0)+8u));
L_b8:
    r.putw(a1, r.w(a2) + 0xffffffc8u);
    r.put(v1, lui(0xb6dbu));
    r.putw(v0, r.w(a1) - r.w(s3));
    r.putw(a0, r.w(a2) + 0x38u);
    r.put(v1, r.get(v1) | 0x6db7u);
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    st(r.w(s0)+8u, r.get(a0));
    r.put(a0, r.get(a2));
    r.mult(v0, r.get(v0), r.get(v1));
    r.put(t0, ::ga2::loadHeapWord(r.w(s5)));
    r.put(v1, ::ga2::loadHeapWord(r.w(s5)+8u));
    r.put(a2, ::ga2::loadHeapWord(r.w(s5)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(s5)+24u));
    ::ga2::storeHeapWord(frame, r.get(t0));
    ::ga2::storeHeapWord(frame+8u, r.get(v1));
    ::ga2::storeHeapWord(frame+16u, r.get(a2));
    ::ga2::storeHeapWord(frame+24u, r.get(a3));
    r.put(t0, ::ga2::loadHeapWord(r.w(s5)+32u));
    r.put(v1, ::ga2::loadHeapWord(r.w(s5)+40u));
    r.put(a2, ::ga2::loadHeapWord(r.w(s5)+48u));
    ::ga2::storeHeapWord(frame+32u, r.get(t0));
    ::ga2::storeHeapWord(frame+40u, r.get(v1));
    ::ga2::storeHeapWord(frame+48u, r.get(a2));
    if (static_cast<int64_t>(r.get(v0)) <= 0) { goto L_1d4; }
L_150:
    r.putw(a0, r.w(a0) + 0xffffffc8u);
    r.putw(a1, r.w(a1) + 0xffffffc8u);
    r.put(t0, ::ga2::loadHeapWord(r.w(a1)));
    r.put(v1, ::ga2::loadHeapWord(r.w(a1)+8u));
    r.put(a2, ::ga2::loadHeapWord(r.w(a1)+16u));
    r.put(a3, ::ga2::loadHeapWord(r.w(a1)+24u));
    ::ga2::storeHeapWord(r.w(a0), r.get(t0));
    ::ga2::storeHeapWord(r.w(a0)+8u, r.get(v1));
    ::ga2::storeHeapWord(r.w(a0)+16u, r.get(a2));
    ::ga2::storeHeapWord(r.w(a0)+24u, r.get(a3));
    r.put(t0, ::ga2::loadHeapWord(r.w(a1)+32u));
    r.put(v1, ::ga2::loadHeapWord(r.w(a1)+40u));
    r.put(a2, ::ga2::loadHeapWord(r.w(a1)+48u));
    ::ga2::storeHeapWord(r.w(a0)+32u, r.get(t0));
    ::ga2::storeHeapWord(r.w(a0)+40u, r.get(v1));
    ::ga2::storeHeapWord(r.w(a0)+48u, r.get(a2));
    r.putw(v0, r.w(v0) + 0xffffffffu);
    if (static_cast<int64_t>(r.get(v0)) > 0) { r.loop(0x1ccu, 0x150u); goto L_150; }
L_1d4:
    r.put(t0, ::ga2::loadHeapWord(frame));
    r.put(v0, ::ga2::loadHeapWord(frame+8u));
    r.put(v1, ::ga2::loadHeapWord(frame+16u));
    r.put(a0, ::ga2::loadHeapWord(frame+24u));
    ::ga2::storeHeapWord(r.w(s3), r.get(t0));
    ::ga2::storeHeapWord(r.w(s3)+8u, r.get(v0));
    ::ga2::storeHeapWord(r.w(s3)+16u, r.get(v1));
    ::ga2::storeHeapWord(r.w(s3)+24u, r.get(a0));
    r.put(t0, ::ga2::loadHeapWord(frame+32u));
    r.put(v0, ::ga2::loadHeapWord(frame+40u));
    r.put(v1, ::ga2::loadHeapWord(frame+48u));
    ::ga2::storeHeapWord(r.w(s3)+32u, r.get(t0));
    ::ga2::storeHeapWord(r.w(s3)+40u, r.get(v0));
    ::ga2::storeHeapWord(r.w(s3)+48u, r.get(v1));
     goto L_3d0;
L_248:
    r.put(a1, lw(r.w(s0)+4u));
    r.put(a0, lui(0xb6dbu));
    r.put(a0, r.get(a0) | 0x6db7u);
    r.put(s4, 0x1ull);
    r.putw(v0, r.w(v1) - r.w(a1));
    r.putw(v0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 3));
    r.mult(v0, r.get(v0), r.get(a0));
    r.putw(v1, r.w(v0) << 1);
    if (r.get(v0) != 0u) r.put(s4, r.get(v1));
    { const bool taken = r.get(s4) == 0u; r.put(v0, lui(hi16(kData_Label_CameraVibrateDefine))); if (taken) { goto L_2b0; } }
    r.putw(s2, r.w(s4) << 3);
    r.put(a3, lw(kData_Label_CameraVibrateDefine));
    r.put(a0, lui(hi16(kData_Heap_Default)));
    r.putw(a1, r.w(s2) - r.w(s4));
    r.put(t0, lui(hi16(kData_File_Repalloc_2e0348)));
    r.putw(a1, r.w(a1) << 3);
    r.put(a0, sx(kData_Heap_Default));
    r.put(t0, sx(kData_File_Repalloc_2e0348));
    r.put(a2, 0x10ull);
    r.put(t1, 0x7bull);
    r.jal(0x298u, kAddr_C00022);
    { const auto p = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s0)+4u));
    r.put(s1, r.get(v0)); goto L_2b8;
L_2b0:
    r.put(s1, r.get(zero));
    r.put(s2, r.get(zero));
L_2b8:
    r.put(a0, r.get(a1));
    r.put(a1, r.get(s3));
    r.put(a2, r.get(s1));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(s1)));
    r.jal(0x2c8u, copyAddr);
    { const auto p = copyFn(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<void>(r.w(a2))); r.put(v0, sx(p.addr)); }
    r.back();
    { const bool taken = r.get(v0) == 0u; r.put(v1, r.get(v0)); if (taken) { goto L_348; } }
    r.put(a1, ::ga2::loadHeapWord(r.w(s5)));
    r.put(a2, ::ga2::loadHeapWord(r.w(s5)+8u));
    r.put(a3, ::ga2::loadHeapWord(r.w(s5)+16u));
    r.put(t0, ::ga2::loadHeapWord(r.w(s5)+24u));
    ::ga2::storeHeapWord(r.w(v0), r.get(a1));
    ::ga2::storeHeapWord(r.w(v0)+8u, r.get(a2));
    ::ga2::storeHeapWord(r.w(v0)+16u, r.get(a3));
    ::ga2::storeHeapWord(r.w(v0)+24u, r.get(t0));
    r.put(a1, ::ga2::loadHeapWord(r.w(s5)+32u));
    r.put(a2, ::ga2::loadHeapWord(r.w(s5)+40u));
    r.put(a3, ::ga2::loadHeapWord(r.w(s5)+48u));
    ::ga2::storeHeapWord(r.w(v0)+32u, r.get(a1));
    ::ga2::storeHeapWord(r.w(v0)+40u, r.get(a2));
    ::ga2::storeHeapWord(r.w(v0)+48u, r.get(a3));
L_348:
    r.putw(v0, r.w(v1) + 0x38u);
    r.put(a1, lw(r.w(s0)+8u));
    r.put(a0, r.get(s3));
    r.put(a2, r.get(v0));
    r.put(a3, r.get(zero));
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(v0)));
    r.jal(0x35cu, copyAddr);
    { const auto p = copyFn(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<void>(r.w(a2))); r.put(v0, sx(p.addr)); }
    r.back();
    r.put(a1, lw(r.w(s0)+4u));
    r.put(v1, lw(r.w(s0)+8u));
    r.put(s3, r.get(v0));
    ::ga2::store<uint32_t>(frame + 64u, static_cast<uint32_t>(r.get(a1)));
    { const bool taken = r.get(a1) == r.get(v1); r.put(v0, r.get(a1)); if (taken) { goto L_39c; } }
    r.putw(v0, r.w(v0) + 0x38u);
L_380:
    if (r.get(v0) != r.get(v1)) { r.putw(v0, r.w(v0) + 0x38u); r.loop(0x394u, 0x380u); goto L_380; }
L_39c:
    { const bool taken = r.get(a1) == 0u; r.put(a0, lui(hi16(kData_Heap_Default))); if (taken) { goto L_3b8; } }
    r.put(a2, lui(hi16(kData_File_Repalloc_2e0348)));
    r.put(a0, sx(kData_Heap_Default));
    r.put(a2, sx(kData_File_Repalloc_2e0348));
    r.put(a3, 0x86ull);
    r.jal(0x3b0u, kAddr_C00024);
    r.put(v0, C00024(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), r.get(a2), r.get(a3)));
    r.back();
L_3b8:
    r.putw(v0, r.w(s2) - r.w(s4));
    st(r.w(s0)+8u, r.get(s3));
    r.putw(v0, r.w(v0) << 3);
    st(r.w(s0)+4u, r.get(s1));
    r.putw(v0, r.w(s1) + r.w(v0));
    st(r.w(s0)+12u, r.get(v0));
L_3d0:
    r.restore(frame, s0, 0x50u);
    r.restore(frame, s1, 0x58u);
    r.restore(frame, s2, 0x60u);
    r.restore(frame, s3, 0x68u);
    r.restore(frame, s4, 0x70u);
    r.restore(frame, s5, 0x78u);
    r.restore(frame, ra, 0x80u);
    r.putw(sp, frame + 144u);
    r.ret(0x3ecu);
    return;
}

GA2_END_DISC_NS
