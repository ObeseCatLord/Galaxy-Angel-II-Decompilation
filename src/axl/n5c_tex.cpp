// Axl texture entry allocation (N5, group C). Calls Axl_GetStateMember, AxlFixedMemPool_Alloc and Libc_strncpy (all native).
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // The chain of compares the original runs on a size: the exponent of the next power of two (1 for 0..2, 2 for 3..4, ...,
    // 10 for 513..1024), 0 above 1024.
    uint32_t sizeLog2(uint32_t v)
    {
        if (v < 3u)
            return 1u;
        if (v < 5u)
            return 2u;
        if (v < 9u)
            return 3u;
        if (v < 0x11u)
            return 4u;
        if (v < 0x21u)
            return 5u;
        if (v < 0x41u)
            return 6u;
        if (v < 0x81u)
            return 7u;
        if (v < 0x101u)
            return 8u;
        if (v < 0x201u)
            return 9u;
        return v < 0x401u ? 0xAu : 0u;
    }
}

// orig zettai 0x0022da70, mugen-1 0x002474c8, mugen-2 0x0022f520, eigou-1 0x002541c8, eigou-2 0x00248538; cluster 4691
// Allocates a 0x5c byte texture entry from the fixed pool kData_TexPool and fills it from the block the state member holds for
// the given kind (1 or 2; any other kind returns 0). name (may be 0) is copied to +0x34 (31 characters, terminated at +0x53).
// Writes the three 64 bit register images at +0, +8, +0x10 (sizes as powers of two from the width/height words of the state
// block), the byte/half fields +0x18, +0x24..+0x30, +0x54..+0x5b, and links the node at +0x1c at the tail of the list kData_TexList
// (head next at +0, head prev at +4). Returns the entry, or 0 when the pool is exhausted. Name from the Ghidra export's file for
// the cluster (axl_tex.c), the register layout is not named here.
gptr<void> Axl_AllocTextureEntry(gptr<const char> name, int32_t kind)
{
    uint32_t s4;
    gptr<void> s0(0u);
    uint32_t s2, s3, s6, s7, fp;
    if (kind == 1)
    {
        s4 = 5u;
        s0 = Axl_GetStateMember();
        s2 = field<uint32_t>(s0, 0x8);
        const uint32_t v0 = field<uint32_t>(s0, 0x24);
        const uint32_t v1 = s2 + 0x3fu;
        s3 = field<uint32_t>(s0, 0xc);
        fp = v0 << 5;
        s7 = v1 >> 6;
        s6 = field<uint32_t>(s0, 0x4);
    }
    else if (kind == 2)
    {
        s4 = 9u;
        s0 = Axl_GetStateMember();
        s2 = field<uint32_t>(s0, 0x18);
        const uint32_t v0 = field<uint32_t>(s0, 0x20);
        const uint32_t v1 = s2 + 0x3fu;
        s3 = field<uint32_t>(s0, 0x1c);
        fp = v0 << 5;
        s7 = v1 >> 6;
        s6 = field<uint32_t>(s0, 0x14);
    }
    else
    {
        return gptr<void>(0u);
    }
    const gptr<void> s1 = AxlFixedMemPool_Alloc(gptr<void>(kData_TexPool));
    if (s1.addr == 0u)
        return s1;
    if (name.addr != 0u)
    {
        Libc_strncpy(gptr<char>(s1.addr + 0x34u), name, 0x1fu);
        field<uint8_t>(s1, 0x53) = 0u;
    }
    else
    {
        field<uint8_t>(s1, 0x34) = 0u;
    }
    const uint32_t stateWord0 = field<uint32_t>(s0, 0);
    const uint32_t a0 = s4 | 0x10u;
    if ((stateWord0 & 0x10u) == 0u)
        s4 = a0;
    field<uint8_t>(s1, 0x59) = 1u;
    field<uint32_t>(s1, 0x18) = 1u;
    field<uint8_t>(s1, 0x5a) = static_cast<uint8_t>(s4);
    field<uint32_t>(s1, 0x24) = 0u;
    field<uint32_t>(s1, 0x28) = 0u;
    field<uint16_t>(s1, 0x2c) = 0u;
    field<uint16_t>(s1, 0x2e) = 0u;
    field<uint32_t>(s1, 0x30) = 0u;
    field<uint8_t>(s1, 0x5b) = 0u;
    field<uint16_t>(s1, 0x54) = static_cast<uint16_t>(s2);
    field<uint16_t>(s1, 0x56) = static_cast<uint16_t>(s3);
    field<uint8_t>(s1, 0x58) = static_cast<uint8_t>(s6);
    const uint32_t a2 = sizeLog2(s2);
    const uint32_t a3 = sizeLog2(s3);

    uint64_t qa0 = static_cast<uint64_t>(s7) << 14;
    const uint64_t qv0 = static_cast<uint64_t>(s6) << 20;
    uint64_t qa1 = static_cast<uint64_t>(a2) << 26;
    qa1 |= static_cast<uint64_t>(0x8000u) << 19;
    uint64_t qv1 = static_cast<uint64_t>(fp);
    qa0 |= qv0;
    qa0 |= static_cast<uint64_t>(a3) << 30;
    qv1 |= qa1;
    qv1 |= qa0;
    qv1 |= static_cast<uint64_t>(0x8000u) << 46;
    field<uint64_t>(s1, 0) = qv1;

    const uint32_t b = field<uint8_t>(s1, 0x59);
    uint64_t q1;
    if (b < 2u)
    {
        q1 = (static_cast<uint64_t>(b) << 5) | (static_cast<uint64_t>(b) << 6);
    }
    else
    {
        // UNVERIFIED: the byte at +0x59 was stored as 1 just above, so this path is never taken
        const uint64_t f = (b - 2u < 2u) ? 0u : 1u;
        q1 = (f << 5) | (static_cast<uint64_t>(b) << 6);
    }
    field<uint64_t>(s1, 8) = q1;

    const uint64_t qw = static_cast<uint64_t>(s2 - 1u) << 14;
    const uint64_t qh = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(s3 - 1u))) << 34;
    field<uint64_t>(s1, 0x10) = qw | qh | 0xAu;

    const uint32_t head = kData_TexList;
    const uint32_t node = s1.addr + 0x1cu;
    const uint32_t tail = field<uint32_t>(gptr<void>(head), 4);
    field<uint32_t>(s1, 0x1c) = head;
    field<uint32_t>(s1, 0x20) = tail;
    const uint32_t tail2 = field<uint32_t>(gptr<void>(head), 4);
    field<uint32_t>(gptr<void>(tail2), 0) = node;
    field<uint32_t>(gptr<void>(head), 4) = node;
    return s1;
}
GA2_END_DISC_NS
