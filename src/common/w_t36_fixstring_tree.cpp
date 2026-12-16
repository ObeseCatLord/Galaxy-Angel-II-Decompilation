// t36: red-black tree node insertion for the RA_ReferManager maps keyed by a CFixString<64> (common/repalloc.h,
// vtbl_t10CFixString2ZScSc_64_; Ghidra files gap/common/scream_to_end_04 and gap/game/scream_to_end_02).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/w_t36_regs.h"
#include "ga2/w_t36_readable.h"
#include "ga2/w_t36_rb_fixup.h"
#include "heap_words.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    constexpr uint32_t hi16(uint32_t address) { return (address + 0x8000u) >> 16; }

    // Allocates a 0x5c byte node, copies the key string (length byte at +0x41 plus one) and the word at +0x48 into it,
    // links it under `parent` (left when `left` is nonzero, when the parent is the header, or when strcmp(key,
    // parent+0x10) < 0) and rebalances.
    uint64_t insertNode(uint32_t entry, uint32_t file, uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                        gptr<const void> key)
    {
        using namespace ::ga2::t36;
        const uint32_t heap = kData_Heap_Default, label = kData_Label_ReferManager, vtbl = kData_Vtbl_FixString64;
        const uint32_t labelHi = hi16(label), heapHi = hi16(heap), fileHi = hi16(file), vtblHi = hi16(vtbl);
        // Plain C++: red-black node insertion into a map keyed by CFixString<64> (RA_ReferManager, vtbl t10CFixString): strcmp orders the keys, the 0x5c byte node copies the string.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const uint64_t header = ::ga2::t36::sx(rd::ld32(tree.addr + 4u));
        const bool isHeader = parent == header;
        const bool insertLeft = isHeader || left != 0u ||
                                Libc_strcmp(gptr<const char>(key.addr), gptr<const char>(static_cast<uint32_t>(parent) + 0x10u)) < 0;
        const uint32_t node = rd::rbInsert(tree.addr, parent, isHeader, insertLeft, [&] {
            const uint32_t made = C00022(gptr<void>(kData_Heap_Default), 0x5cu, 0x10u,
                                         gptr<const char>(rd::ld32(kData_Label_ReferManager)), gptr<const char>(file), 0x7bu).addr;
            if (const uint32_t value = made + 0x10u)
            {
                // the CFixString<64> value: vtable at +0x44, the text (length + 1 bytes), the length byte and the word at +0x48
                rd::st32(value + 0x44u, kData_Vtbl_FixString64);
                const uint32_t length = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(::ga2::load<uint8_t>(key.addr + 0x41u)))) + 1u;
                Libc_memcpy(gptr<void>(value), gptr<const void>(key.addr), length);
                ::ga2::store<uint8_t>(value + 0x41u, ::ga2::load<uint8_t>(key.addr + 0x41u));
                rd::st32(value + 0x48u, rd::ld32(key.addr + 0x48u));
            }
            return made;
        });
        rd::st32(static_cast<uint32_t>(result), node);
        return result;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
        r.arg(a0, result);
        r.arg(a1, sx(tree.addr));
        r.arg(a2, left);
        r.arg(a3, parent);
        r.arg(t0, sx(key.addr));
        const uint32_t frame = r.enter(64u);
        r.save(frame, s1, 0x8u);
        r.put(s1, r.get(t0));
        r.save(frame, s2, 0x10u);
        r.put(s2, r.get(a3));
        r.save(frame, s4, 0x20u);
        r.put(s4, r.get(a1));
        r.save(frame, s5, 0x28u);
        r.save(frame, s0, 0x0u);
        r.save(frame, s3, 0x18u);
        r.save(frame, ra, 0x30u);
        r.put(v0, lw(r.w(s4)+4u));
        { const bool taken = r.get(s2) == r.get(v0); r.put(s5, r.get(a0)); if (taken) { goto L_54; } }
        { const bool taken = r.get(a2) != 0u; r.put(v0, lui(labelHi)); if (taken) { goto L_58; } }
        r.put(a0, r.get(s1));
        r.putw(a1, r.w(s2) + 0x10u);
        r.jal(0x44u, kAddr_Libc_strcmp);
        { const int32_t c = Libc_strcmp(gptr<const char>(r.w(a0)), gptr<const char>(r.w(a1))); r.put(v0, sx(static_cast<uint32_t>(c))); }
        r.back();
        { const bool taken = static_cast<int64_t>(r.get(v0)) >= 0; r.put(v0, lui(labelHi)); if (taken) { goto L_f8; } }
    L_54:
        r.put(v0, lui(labelHi));
    L_58:
        r.put(a0, lui(heapHi));
        r.put(a3, lw(label));
        r.put(t0, lui(fileHi));
        r.put(a0, sx(heap));
        r.put(t0, sx(file));
        r.put(a1, 0x5cull);
        r.put(a2, 0x10ull);
        r.put(t1, 0x7bull);
        r.jal(0x74u, kAddr_C00022);
        { const auto node = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(node.addr)); }
        r.back();
        r.put(s3, r.get(v0));
        r.putw(s0, r.w(s3) + 0x10u);
        { const bool taken = r.get(s0) == 0u; r.put(v0, lui(vtblHi)); if (taken) { goto L_b8; } }
        r.put(a0, r.get(s0));
        r.put(v0, sx(vtbl));
        r.put(a1, r.get(s1));
        st(r.w(s0)+68u, r.get(v0));
        r.put(a2, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int8_t>(::ga2::load<uint8_t>(r.w(s1)+65u)))));
        r.putw(a2, r.w(a2) + 0x1u);
        r.jal(0xa0u, kAddr_Libc_memcpy);
        { const auto d = Libc_memcpy(gptr<void>(r.w(a0)), gptr<const void>(r.w(a1)), r.w(a2)); r.put(v0, sx(d.addr)); }
        r.back();
        r.put(v1, ::ga2::load<uint8_t>(r.w(s1)+65u));
        ::ga2::store<uint8_t>(r.w(s0)+65u, static_cast<uint8_t>(r.get(v1)));
        r.put(v0, lw(r.w(s1)+72u));
        st(r.w(s0)+72u, r.get(v0));
    L_b8:
        r.put(t1, r.get(s3));
        st(r.w(s2)+8u, r.get(t1));
        r.put(v0, lw(r.w(s4)+4u));
        { const bool taken = r.get(s2) != r.get(v0); r.putw(v1, r.w(v0) + 0x8u); if (taken) { goto L_e0; } }
        st(r.w(s2)+4u, r.get(t1));
        r.put(v0, lw(r.w(s4)+4u));
        st(r.w(v0)+12u, r.get(t1)); goto L_174;
    L_e0:
        r.put(v0, lw(r.w(v1)));
        if (r.get(s2) == r.get(v0)) { st(r.w(v1), r.get(t1)); goto L_174; }
        r.putw(v1, r.w(t1) + 0x4u); goto L_178;
    L_f8:
        r.put(a0, lui(heapHi));
        r.put(a3, lw(label));
        r.put(t0, lui(fileHi));
        r.put(a0, sx(heap));
        r.put(t0, sx(file));
        r.put(a1, 0x5cull);
        r.put(a2, 0x10ull);
        r.put(t1, 0x7bull);
        r.jal(0x114u, kAddr_C00022);
        { const auto node = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(node.addr)); }
        r.back();
        r.put(s3, r.get(v0));
        r.putw(s0, r.w(s3) + 0x10u);
        { const bool taken = r.get(s0) == 0u; r.put(v0, lui(vtblHi)); if (taken) { goto L_158; } }
        r.put(a0, r.get(s0));
        r.put(v0, sx(vtbl));
        r.put(a1, r.get(s1));
        st(r.w(s0)+68u, r.get(v0));
        r.put(a2, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int8_t>(::ga2::load<uint8_t>(r.w(s1)+65u)))));
        r.putw(a2, r.w(a2) + 0x1u);
        r.jal(0x140u, kAddr_Libc_memcpy);
        { const auto d = Libc_memcpy(gptr<void>(r.w(a0)), gptr<const void>(r.w(a1)), r.w(a2)); r.put(v0, sx(d.addr)); }
        r.back();
        r.put(v1, ::ga2::load<uint8_t>(r.w(s1)+65u));
        ::ga2::store<uint8_t>(r.w(s0)+65u, static_cast<uint8_t>(r.get(v1)));
        r.put(v0, lw(r.w(s1)+72u));
        st(r.w(s0)+72u, r.get(v0));
    L_158:
        r.put(t1, r.get(s3));
        st(r.w(s2)+12u, r.get(t1));
        r.put(v0, lw(r.w(s4)+4u));
        r.putw(v0, r.w(v0) + 0xcu);
        r.put(v1, lw(r.w(v0)));
        if (r.get(s2) == r.get(v1)) { st(r.w(v0), r.get(t1)); goto L_174; }
    L_174:
        r.putw(v1, r.w(t1) + 0x4u);
    L_178:
        rbFixup<s2, s4, s5>(r, 0x178u);
        r.restore(frame, s0, 0x0u);
        r.restore(frame, s1, 0x8u);
        r.restore(frame, s2, 0x10u);
        r.restore(frame, s3, 0x18u);
        r.restore(frame, s4, 0x20u);
        r.restore(frame, s5, 0x28u);
        r.restore(frame, ra, 0x30u);
        r.putw(sp, frame + 64u);
        r.ret(0x3d0u);
        return r.get(v0);
    }
}

// orig zettai 0x00282e28, mugen-1 0x0029e988, mugen-2 0x002848e8, eigou-1 0x002ab708, eigou-2 0x0029fa08; cluster C06172
// Node insertion of a CFixString<64> keyed RA_ReferManager map (common/repalloc.h file string 0x2d9ed0 on zettai).
uint64_t Common_FixStringTreeInsert_C06172(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                                           gptr<const void> key)
{
    return insertNode(kAddr_Common_FixStringTreeInsert_C06172, kData_File_Repalloc_2d9ed0, result, tree, left, parent, key);
}

// orig zettai 0x002833a0, mugen-1 0x0029ef00, mugen-2 0x00284e60, eigou-1 0x002abc80, eigou-2 0x0029ff80; cluster C06174
// The same insertion as C06172 (a second instantiation with identical code).
uint64_t Common_FixStringTreeInsert_C06174(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                                           gptr<const void> key)
{
    return insertNode(kAddr_Common_FixStringTreeInsert_C06174, kData_File_Repalloc_2d9ed0, result, tree, left, parent, key);
}

// orig zettai 0x00289548, mugen-1 0x002a5630, mugen-2 0x0028b058, eigou-1 0x002b32e8, eigou-2 0x002a66b0; cluster C06343
// The same insertion with the file string 0x2dee68 (Ghidra file gap/game/scream_to_end_02).
uint64_t Common_FixStringTreeInsert_C06343(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                                           gptr<const void> key)
{
    return insertNode(kAddr_Common_FixStringTreeInsert_C06343, kData_File_Repalloc_2dee68, result, tree, left, parent, key);
}

GA2_END_DISC_NS
