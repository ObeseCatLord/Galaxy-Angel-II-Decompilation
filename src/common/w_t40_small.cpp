// t40: small common-library routines: accessors, conditional releases, bit sets, block queries and hit tests.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "w_t40_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

namespace
{
    // The code address the node pool receives as its owner tag from C00617 (this is the address of C00566 on each disc).
    constexpr uint32_t kC00617Tag[]{0x120a98u, 0x120cb0u, 0x120b18u, 0x120cb0u, 0x120cb0u};
}

// orig zettai 0x102cb8, mugen-1 0x102d18, mugen-2 0x102d40, eigou-1 0x102d18, eigou-2 0x102d18; cluster C00042
// Returns the signed word at +0x38 (the load sits in the JR delay slot).
int32_t Common_GetWord_C00042(gptr<void> self)
{
    return field<int32_t>(self, 0x38);
}

// orig zettai 0x1212b8, mugen-1 0x1214d0, mugen-2 0x121338, eigou-1 0x1214d0, eigou-2 0x1214d0; cluster C00574
// Releases the payload through C00060 (tail jump) when bit 0 of flags is set; a1 leaves as flags & 1.
void Common_ReleaseIfFlagged_C00574(gptr<void> payload, uint64_t flags)
{
    Entry g(kAddr_Common_ReleaseIfFlagged_C00574, 0x10);
    g.put(A1, flags & 1u);
    if ((flags & 1u) == 0u)
    {
        g.leave(0x24u);
        return;
    }
    const uint64_t ep = g.tail(0x14u, kAddr_C00060);
    (void)C00060(payload);
    (void)g.resume(ep);
}

// orig zettai 0x12bd08, mugen-1 0x12c580, mugen-2 0x12c3c8, eigou-1 0x12c6e0, eigou-2 0x12c580; cluster C00760
// Tail-jumps to sceVu0InnerProduct with the same arguments and returns its float.
float Common_InnerProduct_C00760(gptr<float> a, gptr<float> b)
{
    Entry g(kAddr_Common_InnerProduct_C00760, 0x10);
    const uint64_t ep = g.tail(0x10u, kAddr_sceVu0InnerProduct);
    const float result = sceVu0InnerProduct(a, b);
    if (!g.resume(ep))
        return result;
    if (g)
    {
        // the callee is a pure function: finish its JR (entry + 0x1c) and the registers its tail leaves (qmfc2.ni v0; mtc1 f0)
        R5900Context *const ctx = ::ga2::g_env.ctx;
        ctx->r[2] = ::ga2::vu0::qmfc2(::ga2::vu0::reg(5));
        ctx->f[0] = result;
        ctx->branch_pc = kAddr_sceVu0InnerProduct + 0x1cu;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(g.get(RA));
    }
    return result;
}

// orig zettai 0x10b8a8, mugen-1 0x10b910, mugen-2 0x10b928, eigou-1 0x10b910, eigou-2 0x10b910; cluster C00195
// Returns a node to the node pool (C00038, owner tag = the address 0x20 before this function, mode 2) unless node is
// null (the whole register is tested).
void Common_ReleasePoolNode_C00195(uint64_t node)
{
    Entry g(kAddr_Common_ReleasePoolNode_C00195, 0x10);
    g.put(A2, node);
    if (node != 0u)
    {
        const uint32_t tag = kAddr_Common_ReleasePoolNode_C00195 - 0x20u;
        g.put32(A0, kData_Obj_NodePool_C00038);
        g.put32(A1, tag);
        g.put(A3, 0u);
        g.put32(T0, 2u);
        const uint64_t ep = g.call(0x24u, kAddr_Common_PoolPushNode_C00038, 0x2cu);
        (void)Common_PoolPushNode_C00038(gptr<void>(kData_Obj_NodePool_C00038), tag, static_cast<uint32_t>(node), 0u, 2u);
        if (!g.resume(ep))
            return;
    }
    g.leave(0x30u);
}

// orig zettai 0x1226c8, mugen-1 0x1228e0, mugen-2 0x122748, eigou-1 0x1228e0, eigou-2 0x1228e0; cluster C00617
// Replaces the reference held at +0x28 of obj (only while its word +8 is zero): the new value gets Axl_AddRef when nonzero,
// the old one goes back to the node pool (C00038, tag = C00566's address, mode 2) when nonzero. Returns 1, or 0 for a null
// obj or one whose +8 is set. obj and value are tested as whole registers.
uint32_t Common_ReplaceReference_C00617(uint64_t unk_a0, uint64_t obj, uint64_t value)
{
    (void)unk_a0;
    Entry g(kAddr_Common_ReplaceReference_C00617, 0x10);
    g.put(A0, value);
    const gptr<void> target(static_cast<uint32_t>(obj));
    if (obj == 0u || field<uint32_t>(target, 8) != 0u)
    {
        g.put(V0, 0u);
        g.leave(0x68u);
        return 0u;
    }
    const uint32_t old = field<uint32_t>(target, 0x28);
    field<uint32_t>(target, 0x28) = static_cast<uint32_t>(value);
    if (value != 0u)
    {
        const uint64_t ep = g.call(0x30u, kAddr_Axl_AddRef, 0x38u);
        Axl_AddRef(gptr<void>(static_cast<uint32_t>(value)));
        if (!g.resume(ep))
            return 0u;
    }
    if (old != 0u)
    {
        g.put32(A0, kData_Obj_NodePool_C00038);
        g.put32(A1, kC00617Tag[GA2_DISC]);
        g.put32(A2, old);
        g.put(A3, 0u);
        g.put32(T0, 2u);
        const uint64_t ep = g.call(0x54u, kAddr_Common_PoolPushNode_C00038, 0x5cu);
        (void)Common_PoolPushNode_C00038(gptr<void>(kData_Obj_NodePool_C00038), kC00617Tag[GA2_DISC], old, 0u, 2u);
        if (!g.resume(ep))
            return 0u;
    }
    g.put(V0, 1u);
    g.leave(0x68u);
    return 1u;
}

// orig zettai 0x220bf4, mugen-1 0x23a620, mugen-2 0x2226a8, eigou-1 0x247320, eigou-2 0x23b690; cluster C04514
// Sets (set nonzero) or clears bit index of the bit array at +0x78 of self (+0x70 holds the bit count). Returns 0 for an
// index below zero or not below the count (both whole-register signed tests), else 1. On zettai the entry is a NOP and the
// code starts 4 bytes later. The listing of the dossier ends at the first block; the whole function was read from the
// generated52 entry fragments of every disc (identical but for that NOP).
uint32_t Common_SetBit_C04514(gptr<void> self, int64_t index, uint64_t set)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t shift = 4u;
#else
    constexpr uint32_t shift = 0u;
#endif
    Entry g(kAddr_Common_SetBit_C04514, 0);
    g.put(A3, static_cast<uint64_t>(index));
    if (index < 0)
    {
        g.put(V0, 0u);
        g.leave(0x1cu + shift);
        return 0u;
    }
    const int64_t count = static_cast<int64_t>(field<int32_t>(self, 0x70));
    if (!(index < count))
    {
        g.put(V0, 0u);
        g.leave(0x1cu + shift);
        return 0u;
    }
    const uint32_t slot = field<uint32_t>(self, 0x78) +
                          static_cast<uint32_t>((static_cast<int32_t>(static_cast<uint32_t>(index)) >> 5) * 4);
    const uint32_t mask = 1u << (static_cast<uint32_t>(index) & 31u);
    if (set != 0u)
        field<uint32_t>(gptr<void>(slot), 0) |= mask;
    else
        field<uint32_t>(gptr<void>(slot), 0) &= ~mask;
    g.put(V0, 1u);
    g.leave(0x94u + shift);
    return 1u;
}

// orig zettai 0x102e38, mugen-1 0x102e98, mugen-2 0x102ec0, eigou-1 0x102e98, eigou-2 0x102e98; cluster C00043
// Reads the allocation header (+8 of the 0x10 bytes before payload; the owning block when its low 24 bits at bit 4 hold an
// offset). For a header whose type nibble is 2 it stores the word at +4 through outWord, copies the 15 bytes of the "no
// caller info" string to outA and outB (each only when non-null: whole-register tests) and returns 1; otherwise 0.
// The string text is evidence of the name (the program's string "NO_CALLER_INFO").
uint32_t Common_GetBlockCallerInfo_C00043(uint64_t unk_a0, gptr<void> payload, uint64_t outWord, uint64_t outA,
                                          uint64_t outB)
{
    (void)unk_a0;
    Entry g(kAddr_Common_GetBlockCallerInfo_C00043, 0);
    uint32_t block = payload.addr - 0x10u;
    uint32_t header = field<uint32_t>(gptr<void>(block), 8);
    const uint32_t offset = header & 0xfffff0u;
    if (offset != 0u)
    {
        block = payload.addr - offset - 0x10u;
        header = field<uint32_t>(gptr<void>(block), 8);
    }
    if ((header & 0xfu) != 2u)
    {
        g.put(V0, 0u);
        g.leave(0xd8u);
        return 0u;
    }
    if (outWord != 0u)
        field<uint32_t>(gptr<void>(static_cast<uint32_t>(outWord)), 0) = field<uint32_t>(gptr<void>(block), 4);
    const auto copyText = [](uint32_t to) {
        for (uint32_t i = 0; i != 15u; ++i)
            field<uint8_t>(gptr<void>(to), i) = field<uint8_t>(gptr<void>(kData_Str_C00043_noCaller), i);
    };
    if (outA != 0u)
        copyText(static_cast<uint32_t>(outA));
    if (outB != 0u)
        copyText(static_cast<uint32_t>(outB));
    g.put(V0, 1u);
    g.leave(0xd8u);
    return 1u;
}

// orig zettai 0x11c800, mugen-1 0x11ca18, mugen-2 0x11c880, eigou-1 0x11ca18, eigou-2 0x11ca18; cluster C00526
// Hit test of the point (x, y at +0 / +4 of point) against an edge anchor of the rectangle at rect (x +0x3c, y +0x40,
// width +0x4c, height +0x50): mode 0 anchors the bottom edge centre, 1 the top edge centre, 2 the right edge centre, 3 the
// left edge centre (the tested coordinate must not lie beyond the anchor); any other mode gives 0. On success the squared
// distance to the anchor goes to out and 1 is returned. mode is compared as a whole register.
uint32_t Common_RectAnchorDistance_C00526(gptr<float> out, gptr<const float> point, gptr<const void> rect, int64_t mode)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    Entry g(kAddr_Common_RectAnchorDistance_C00526, 0x10);
    const float px = field<float>(point, 0);
    const float py = field<float>(point, 4);
    const float rx = field<float>(rect, 0x3c);
    const float ry = field<float>(rect, 0x40);
    const float rw = field<float>(rect, 0x4c);
    const float rh = field<float>(rect, 0x50);
    float f0 = ctx->f[0], f1 = ctx->f[1], f2 = ctx->f[2], f3 = ctx->f[3];
    float anchorX, anchorY;
    bool beyond;
    const float half = 0.5f; // lui at,0x3f00
    switch (mode)
    {
    case 0:
        f0 = ry + rh;
        f2 = rw * half;
        f1 = rx + f2;
        f3 = half;
        anchorX = f1;
        anchorY = f0;
        beyond = py < anchorY;
        break;
    case 1:
        f1 = rw * half;
        f3 = ry;
        f0 = rx + f1;
        f2 = half;
        anchorX = f0;
        anchorY = ry;
        beyond = ry < py;
        break;
    case 2:
        f1 = rx + rw;
        f2 = rh * half;
        f0 = ry + f2;
        f3 = rw;
        anchorX = f1;
        anchorY = f0;
        beyond = px < anchorX;
        break;
    case 3:
        f1 = rh * half;
        f3 = rx;
        f0 = ry + f1;
        f2 = half;
        anchorX = rx;
        anchorY = f0;
        beyond = rx < px;
        break;
    default:
        g.put(V0, 0u);
        g.leave(0x150u);
        return 0u;
    }
    if (beyond)
    {
        g.put(V0, 0u);
        g.leave(0x150u);
        return 0u;
    }
    f0 = px - anchorX;
    f1 = py - anchorY;
    f0 = f0 * f0;
    f1 = f1 * f1;
    f0 = f0 + f1;
    field<float>(out, 0) = f0;
    ctx->f[0] = f0;
    ctx->f[1] = f1;
    ctx->f[2] = f2;
    ctx->f[3] = f3;
    ctx->f[4] = px;
    ctx->f[5] = py;
    g.put(V0, 1u);
    g.leave(0x150u);
    return 1u;
}
GA2_END_DISC_NS
