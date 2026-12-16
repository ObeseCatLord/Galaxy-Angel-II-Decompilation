// t37: CIdxRead float lookups (C00244, C00267) and the entry-pool push C00038.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;
using ::ga2::types::IdxData;
using ::ga2::types::IdxKey;
using namespace ::ga2t37;

// orig zettai 0x0010f5a0, mugen-1 0x0010f608, mugen-2 0x0010f620, eigou-1 0x0010f608, eigou-2 0x0010f608; cluster C00244
// The value text of the first key whose id equals id in the selected section (null when none), parsed with strtod
// and narrowed to float; def when there is no value. The id is compared as a whole 64-bit register (BEQ v0,t0).
float CIdxRead_GetFloatFromIdx_C00244(gptr<CIdxRead> self, int64_t id, float def)
{
    T37Entry g(kAddr_CIdxRead_GetFloatFromIdx_C00244, 0x10);
    uint32_t v1 = 0, a1 = 0, a2 = 0, a3 = 0, a0 = 0;
    bool tracked = false;
    uint32_t v0 = self->flags & 2u;
    if (v0 != 0u)
    {
        tracked = true;
        v0 = self->section;
        a2 = self->data.addr;
        v1 = (v0 * 3u) * 4u;
        a0 = (v0 + 1u) < field<uint32_t>(gptr<void>(a2), 0x10) ? 1u : 0u;
        const uint32_t sections = field<uint32_t>(gptr<void>(a2), 0x08);
        v1 += sections;
        a1 = field<uint32_t>(gptr<void>(v1), 0x08);
        if (a0 == 0u)
            a3 = field<uint32_t>(gptr<void>(a2), 0x14);
        else
            a3 = field<uint32_t>(gptr<void>(v1), 0x14);
        v0 = static_cast<int32_t>(a1) < static_cast<int32_t>(a3) ? 1u : 0u;
        v1 = 0;
        if (v0 != 0u)
        {
            v1 = field<uint32_t>(gptr<void>(a2), 0x0c);
            v0 = a1 * 5u * 4u + v1;
            v1 = v0;
            a0 = v0 + 4u;
            for (;;)
            {
                v0 = field<uint32_t>(gptr<void>(a0), 0);
                a0 += 0x14u;
                if (static_cast<int64_t>(static_cast<int32_t>(v0)) == id)
                {
                    v1 = field<uint32_t>(gptr<void>(v1), 0x0c);
                    break;
                }
                a1 += 1u;
                v0 = static_cast<int32_t>(a1) < static_cast<int32_t>(a3) ? 1u : 0u;
                v1 += 0x14u;
                if (v0 == 0u)
                {
                    v1 = 0;
                    break;
                }
            }
        }
    }
    a0 = v1;
    // BEQZ v1 (its delay slot sets a0 = v1 on both paths); the registers as the listing leaves them.
    if (g)
    {
        g.w(V0, v0);
        g.w(V1, v1);
        g.w(A0, a0);
        if (tracked)
        {
            g.w(A1, a1);
            g.w(A2, a2);
            g.w(A3, a3);
        }
        g.reg(T0, static_cast<uint64_t>(id));
    }
    if (v1 == 0u)
    {
        g.leave(0xd8u);
        return def;
    }
    g.w(A1, 0u);
    uint64_t ep = g.begin(0xc0u, kAddr_Libc_strtod, 0xc8u);
    const uint64_t d = Libc_strtod(gptr<const char>(a0), gptr<uint32_t>(0));
    if (!g.resume(ep))
        return def;
    g.reg(A0, d);
    ep = g.begin(0xccu, kAddr_Libgcc_truncdfsf2, 0xd4u);
    const float result = Libgcc_truncdfsf2(d);
    if (!g.resume(ep))
        return def;
    g.leave(0xd8u);
    return result;
}

// orig zettai 0x00110670, mugen-1 0x001106d8, mugen-2 0x001106f0, eigou-1 0x001106d8, eigou-2 0x001106d8; cluster C00267
// The value text of the key called key (GetStrPtrFromKey, default null) parsed with strtod and narrowed to float;
// def when the key has no value.
float CIdxRead_GetFloatFromKey_C00267(gptr<CIdxRead> self, gptr<const char> key, float def)
{
    T37Entry g(kAddr_CIdxRead_GetFloatFromKey_C00267, 0x10);
    float savedF20 = 0.0f;
    if (g)
    {
        savedF20 = g.ctx()->f[20]; // swc1 f20; mov.s f20,f12 in the JAL delay slot
        g.ctx()->f[20] = def;
        g.w(A2, 0u);
    }
    uint64_t ep = g.begin(0x10u, kAddr_CIdxRead_GetStrPtrFromKey, 0x18u);
    const gptr<const char> value = CIdxRead_GetStrPtrFromKey(self, key, gptr<const char>(0));
    if (!g.resume(ep))
        return def;
    g.w(A0, value.addr);
    g.w(A1, 0u);
    float result = def;
    if (value.addr != 0u)
    {
        ep = g.begin(0x28u, kAddr_Libc_strtod, 0x30u);
        const uint64_t d = Libc_strtod(value, gptr<uint32_t>(0));
        if (!g.resume(ep))
            return def;
        g.reg(A0, d);
        ep = g.begin(0x34u, kAddr_Libgcc_truncdfsf2, 0x3cu);
        result = Libgcc_truncdfsf2(d);
        if (!g.resume(ep))
            return def;
    }
    if (g)
        g.ctx()->f[20] = savedF20;
    g.leave(0x44u);
    return result;
}

// orig zettai 0x001105a0, mugen-1 0x00110608, mugen-2 0x00110620, eigou-1 0x00110608, eigou-2 0x00110608; cluster C00266
// Parses the comma separated value text of the named key into up to count floats at out (strtod narrowed to float,
// stored before the separator test); returns how many were stored. count is a whole 64-bit register (BLEZ s4, SLT s2,s4).
int32_t CIdxRead_GetFloatsFromKey_C00266(gptr<CIdxRead> self, gptr<const char> key, gptr<float> out, int64_t count)
{
    T37Entry g(kAddr_CIdxRead_GetFloatsFromKey_C00266, 0x50);
    ::ga2::GuestFrame frame(0x50); // the original's local at sp+0 receives strtod's end pointer
    g.w(A2, 0u);
    uint64_t ep = g.begin(0x28u, kAddr_CIdxRead_GetStrPtrFromKey, 0x30u);
    const gptr<const char> value = CIdxRead_GetStrPtrFromKey(self, key, gptr<const char>(0));
    if (!g.resume(ep))
        return 0;
    g.w(A0, value.addr);
    if (value.addr == 0u)
    {
        g.w(V0, 0u);
        g.leave(0xc8u);
        return 0;
    }
    int32_t n = 0;
    if (count <= 0)
    {
        g.w(A1, 0u);
        g.w(V0, 0u);
        g.leave(0xc8u);
        return 0;
    }
    uint32_t text = value.addr;
    uint32_t dst = out.addr;
    for (;;)
    {
        g.w(A0, text);
        g.w(A1, frame.addr());
        ep = g.begin(0x50u, kAddr_Libc_strtod, 0x58u);
        const uint64_t d = Libc_strtod(gptr<const char>(text), frame.ptr<uint32_t>());
        if (!g.resume(ep))
            return 0;
        const uint32_t end = field<uint32_t>(gptr<void>(frame.addr()), 0);
        g.reg(A0, d);
        if (text == end)
        {
            g.w(A1, static_cast<uint32_t>(n));
            g.w(V0, static_cast<uint32_t>(n));
            g.leave(0xc8u);
            return n;
        }
        ep = g.begin(0x68u, kAddr_Libgcc_truncdfsf2, 0x70u);
        const float f = Libgcc_truncdfsf2(d);
        if (!g.resume(ep))
            return 0;
        field<float>(gptr<void>(dst), 0) = f;
        dst += 4u;
        const int8_t c = field<int8_t>(gptr<void>(end), 0);
        if (c != 0x2c)
        {
            g.w(A1, static_cast<uint32_t>(n + 1));
            g.w(V0, static_cast<uint32_t>(n + 1));
            g.leave(0xc8u);
            return n + 1;
        }
        text = end + 1u;
        n += 1;
        const int8_t next = field<int8_t>(gptr<void>(text), 0);
        const bool more = static_cast<int64_t>(n) < count;
        g.w(A1, static_cast<uint32_t>(n));
        g.w(V0, static_cast<uint32_t>(n));
        g.w(V1, more ? 1u : 0u);
        if (next == 0 || !more)
        {
            if (next != 0)
                g.w(A0, text);
            g.leave(0xc8u);
            return n;
        }
    }
}

// orig zettai 0x00102a50, mugen-1 0x00102ab0, mugen-2 0x00102ad8, eigou-1 0x00102ab0, eigou-2 0x00102ab0; cluster C00038
// Takes a node from the free list at +8 (expanding the pool through C00017 when it is empty), fills its four value
// words, links it at the head of the used list at +0xc and updates the count (+0x10) and its high-water mark (+0x14).
// Node: +0 a3, +4 a1, +8 a2, +0xc t0, +0x10 next. Always returns 1.
uint32_t Common_PoolPushNode_C00038(gptr<void> self, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0)
{
    T37Entry g(kAddr_Common_PoolPushNode_C00038, 0x30);
    if (field<uint32_t>(self, 0x8) == 0u)
    {
        const uint64_t ep = g.begin(0x38u, kAddr_C00017, 0x40u);
        C00017(self);
        if (!g.resume(ep))
            return 1;
    }
    const uint32_t v1 = self.addr + 8u;
    uint32_t node = 0;
    const uint32_t head = field<uint32_t>(gptr<void>(v1), 0);
    if (head != 0u)
    {
        node = head;
        field<uint32_t>(gptr<void>(v1), 0) = field<uint32_t>(gptr<void>(node), 0x10);
    }
    field<uint32_t>(gptr<void>(node), 0x0) = a3;
    const uint32_t used = self.addr + 0xcu;
    field<uint32_t>(gptr<void>(node), 0xc) = t0;
    field<uint32_t>(gptr<void>(node), 0x4) = a1;
    const uint32_t count = field<uint32_t>(self, 0x10) + 1u;
    const uint32_t max = field<uint32_t>(self, 0x14);
    const uint32_t usedHead = field<uint32_t>(gptr<void>(used), 0);
    const uint32_t grew = max < count ? 1u : 0u;
    field<uint32_t>(gptr<void>(node), 0x8) = a2;
    field<uint32_t>(gptr<void>(node), 0x10) = usedHead;
    field<uint32_t>(self, 0x10) = count;
    field<uint32_t>(gptr<void>(used), 0) = node;
    if (grew != 0u)
        field<uint32_t>(self, 0x14) = count;
    if (g)
    {
        g.w(V0, 1u);
        g.w(V1, grew);
        g.w(A0, used);
        g.w(A1, count);
        g.w(A2, node);
        g.leave(0xb4u);
    }
    return 1;
}
GA2_END_DISC_NS
