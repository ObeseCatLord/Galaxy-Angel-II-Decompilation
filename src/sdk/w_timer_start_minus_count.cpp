#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0027a490, mugen-1 0x00296090, mugen-2 0x0027bf50, eigou-1 0x002a2e10, eigou-2 0x00297110; cluster C06014
// Validates the timer handle and returns start minus count for running timers, zero for stopped timers, or -1 on rejection.
int64_t Timer_GetStartMinusCount_C06014(int64_t handle)
{
    const uint32_t slot = (static_cast<uint32_t>(handle) >> 10) << 6;
    uint64_t result = ~uint64_t{0};
    uint32_t returnOffset = 0x1cu;
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const bool guestEntry = ctx != nullptr && ctx->pc == kAddr_Timer_GetStartMinusCount_C06014;
    uint64_t v1 = guestEntry ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[3])) : 0u;
    if (handle >= 0)
    {
        const int32_t generation = ::ga2::load<int32_t>(slot + 8u);
        v1 = static_cast<uint64_t>(static_cast<int64_t>(generation));
        if (static_cast<int32_t>(static_cast<uint32_t>(handle) & 0x3ffu) == generation)
        {
            if ((::ga2::load<uint32_t>(slot + 0xcu) & 1u) != 0u)
            {
                v1 = ::ga2::load<uint64_t>(slot + 0x18u);
                result = ::ga2::load<uint64_t>(slot + 0x10u) - v1;
                returnOffset = 0x38u;
            }
            else
            {
                result = 0u;
                returnOffset = 0x40u;
            }
        }
    }

    if (guestEntry)
    {
        ::ga2::abi::setScalarReg(ctx->r[2], result);
        ::ga2::abi::setScalarReg(ctx->r[3], v1);
        ::ga2::abi::setScalarReg(ctx->r[5], slot);
        ctx->branch_pc = kAddr_Timer_GetStartMinusCount_C06014 + returnOffset;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false;
    }
    return static_cast<int64_t>(result);
}

GA2_END_DISC_NS
