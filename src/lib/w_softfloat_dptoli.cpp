#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0027d590, mugen-1 0x0027d3e0, mugen-2 0x0027f050, eigou-1 0x0028a160, eigou-2 0x0027e450; cluster C05549
// dptoli (SDK symbol): unpack a software double and truncate to a signed 32-bit integer, saturating on overflow.
int32_t Libgcc_dptoli(uint64_t bits)
{
    const auto get = [](const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    };
    const auto put = [](R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    };
    const auto signedWord = [](uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    };
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = static_cast<uint32_t>(get(*ctx, 29)) - 0x40u;
    put(*ctx, 29, signedWord(frame));
    ::ga2::store<uint64_t>(frame + 0x20u, bits);
    put(*ctx, 4, signedWord(frame + 0x20u));
    ::ga2::store<uint64_t>(frame + 0x30u, get(*ctx, 31));
    put(*ctx, 31, kAddr_Libgcc_dptoli + 0x18u);
    put(*ctx, 5, signedWord(frame));
    ctx->pc = kAddr_Libgcc_unpack_d;
    ctx->branch_pc = kAddr_Libgcc_dptoli + 0x10u;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);

    ctx = ::ga2::g_env.ctx;
    Libgcc_unpack_d(::ga2::gptr<const uint64_t>(static_cast<uint32_t>(get(*ctx, 4))),
                    ::ga2::gptr<void>(static_cast<uint32_t>(get(*ctx, 5))));
    const uint32_t liveFrame = static_cast<uint32_t>(get(*ctx, 29));
    const uint32_t kind = ::ga2::load<uint32_t>(liveFrame);
    const uint64_t kindReg = signedWord(kind);
    uint64_t a0 = kindReg, a1 = kindReg < 2u ? 1u : 0u, v1 = kindReg ^ 2u;
    uint32_t result = 0u;
    if (kindReg >= 3u)
    {
        const uint32_t sign = ::ga2::load<uint32_t>(liveFrame + 4u);
        constexpr uint32_t infinity = 4u;
        const int32_t exp = kind != infinity ? ::ga2::load<int32_t>(liveFrame + 8u) : 0;
        a1 = signedWord(static_cast<uint32_t>(exp));
        if (kind == infinity || exp >= 31)
        {
            a0 = signedWord(0x80000000u);
            v1 = signedWord(sign);
            result = sign != 0u ? 0x80000000u : 0x7fffffffu;
        }
        else if (exp < 0)
        {
            v1 = 1u;
        }
        else
        {
            a0 = signedWord(sign);
            const uint64_t fraction = ::ga2::load<uint64_t>(liveFrame + 0x10u);
            const uint32_t magnitude = static_cast<uint32_t>(fraction >> (60 - exp));
            v1 = signedWord(0u - magnitude);
            result = sign != 0u ? 0u - magnitude : magnitude;
        }
    }

    put(*ctx, 2, signedWord(result));
    put(*ctx, 3, v1);
    put(*ctx, 4, a0);
    put(*ctx, 5, a1);
    const uint64_t savedRa = ::ga2::load<uint64_t>(liveFrame + 0x30u);
    put(*ctx, 31, savedRa);
    put(*ctx, 29, signedWord(liveFrame + 0x40u));
    ctx->pc = static_cast<uint32_t>(savedRa);
    ctx->branch_pc = kAddr_Libgcc_dptoli + 0x94u;
    ctx->in_delay_slot = false;
    return static_cast<int32_t>(result);
}

GA2_END_DISC_NS
