// The C library's _fwalk of wave t112 (C05631; the name is the SDK symbol database match, the structure is newlib's _glue list:
// +0 next, +4 count, +8 array of 0x58 byte FILE records whose halfword at +0xc is the flags). The callback is a function pointer
// called with ga2::call<Signature>; the original's 0x30 byte frame holds s0-s4 and ra, the callback runs below it.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
    using ::ga2::store;

    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }
}

// orig zettai 0x00266360, mugen-1 0x00281f68, mugen-2 0x00267e10, eigou-1 0x0028ece8, eigou-2 0x00282fd8; cluster C05631
// SDK symbol _fwalk(reent, function): walks the glue list that starts at reent + 0x1d8 (a zero address ends it at once): in every
// glue node the records from +8, count at +4 (a count of 0 or less has none), and calls `function` with the record for every one
// whose flags halfword (+0xc, signed, tested against 0) is not 0. The results are ORed (all 64 bits) and returned. The next node is read
// after the last record of a node. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, ra +0x28.
uint64_t Libc_fwalk(gptr<void> reent, uint32_t function)
{
    ::ga2::GuestFrame frame(0x30u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 0x08u, reg(17u));
    store<uint64_t>(frame.addr() + 0x10u, reg(18u));
    store<uint64_t>(frame.addr() + 0x18u, reg(19u));
    store<uint64_t>(frame.addr() + 0x20u, reg(20u));
    store<uint64_t>(frame.addr() + 0x28u, reg(31u));
    uint64_t result = 0u;                 // s3
    uint32_t node = reent.addr + 0x1d8u;  // s2
    if (node != 0u)
    {
        for (;;)
        {
            int32_t remaining = static_cast<int32_t>(at<uint32_t>(node + 4u) - 1u); // s0 (addiu: wraps)
            uint32_t record = at<uint32_t>(node + 8u);                             // s1
            while (remaining >= 0)
            {
                if (at<int16_t>(record + 0xcu) != 0)
                    result |= ::ga2::call<uint64_t(gptr<void>)>(function, gptr<void>(record));
                remaining = static_cast<int32_t>(static_cast<uint32_t>(remaining) - 1u);
                record += 0x58u;
            }
            node = at<uint32_t>(node);
            if (node == 0u)
                break;
        }
    }
    return result;
}

GA2_END_DISC_NS
