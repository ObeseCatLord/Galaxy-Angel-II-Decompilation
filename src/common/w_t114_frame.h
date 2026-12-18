// t114: the register saves of the functions that build a stack frame around a jalr. The callee of the jalr runs below the
// frame (the guest sp is lowered by a ga2::GuestFrame), and the original has stored the caller's callee-saved registers
// and ra into it, so the native stores the same words at the same offsets.
#pragma once
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w114
{
    // The 64-bit value of guest register `number` of the call being served.
    inline uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }
    // sd $reg, offset($sp) of the original's prologue (value: the register as the caller left it).
    inline void save(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, reg(number));
    }
    constexpr unsigned kS0 = 16u, kS1 = 17u, kS2 = 18u, kS3 = 19u, kS4 = 20u, kS5 = 21u, kRa = 31u;
}
GA2_END_DISC_NS
