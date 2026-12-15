// C01138's two float windows, written from the per-disc instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime_macros.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kUpper = 0x74u;
    constexpr uint32_t kWidth = 0x70u;
    constexpr uint32_t kPosition = 0x60u;
    constexpr uint32_t kFirstWindow = 0x78u;
    constexpr uint32_t kSecondWindow = 0x6cu;
    constexpr uint32_t kOutputA = 0x64u;
    constexpr uint32_t kOutputB = 0x68u;
#else
    constexpr uint32_t kUpper = 0x84u;
    constexpr uint32_t kWidth = 0x80u;
    constexpr uint32_t kPosition = 0x70u;
    constexpr uint32_t kFirstWindow = 0x88u;
    constexpr uint32_t kSecondWindow = 0x7cu;
    constexpr uint32_t kOutputA = 0x74u;
    constexpr uint32_t kOutputB = 0x78u;
#endif
    constexpr uint32_t kFcr31Condition = 0x00800000u;
}

// orig zettai 0x00143d50, mugen-1 0x00146478, mugen-2 0x00144668, eigou-1 0x00147290, eigou-2 0x00146fa0; cluster C01138
// Writes the two normalized-window values at the documented offsets, preserving the listing's ordered comparisons and DIV.S operations.
void C01138(gptr<void> self)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const bool guestEntry = ctx && ctx->pc == kAddr_C01138;
    uint32_t fcr31 = guestEntry ? ctx->fcr31 : 0u;
    const auto divideS = [&](float numerator, float denominator) -> float
    {
        if (guestEntry)
            return ps2_fpu_div_s(fcr31, numerator, denominator);
        return ::ga2::fdivS(numerator, denominator);
    };
    const float upper = field<float>(self, kUpper);
    const float width = field<float>(self, kWidth);
    const float position = field<float>(self, kPosition);
    const float lower = upper - width;
    const bool aboveLower = lower < position;

    float outputA = 0.0f;
    bool writesAt = false;
    if (aboveLower && position < upper)
    {
        outputA = divideS(position - lower, width);
    }
    else
    {
        const float firstWindow = field<float>(self, kFirstWindow);
        const float firstWindowEnd = firstWindow + width;
        if (firstWindow < position && position < firstWindowEnd)
        {
            outputA = divideS(firstWindowEnd - position, width);
        }
        else if (aboveLower && !(firstWindowEnd <= position))
        {
            outputA = 1.0f;
            writesAt = true;
        }
    }
    field<float>(self, kOutputA) = outputA;

    const float half = field<float>(self, kSecondWindow);
    const float negativeHalf = -half;
    float outputB = 0.0f;
    float f0 = negativeHalf;
    float f1 = position;
    // The generated paths compare position <= -half first, then half <= position;
    // an out-of-range return keeps the condition from the comparison that selected it.
    bool condition = position <= negativeHalf || half <= position;
    uint32_t returnOffset = 0xCCu;
    if (!(position <= negativeHalf) && !(half <= position))
    {
        condition = position < 0.0f;
        if (condition)
        {
            f0 = divideS(position, half);
            f1 = 1.0f;
            f0 = f0 + f1;
            outputB = f0;
            writesAt = true;
            returnOffset = 0x100u;
        }
        else
        {
            f1 = divideS(position, half);
            f0 = 1.0f;
            f0 = f0 - f1;
            outputB = f0;
            writesAt = true;
            returnOffset = 0x120u;
        }
    }
    field<float>(self, kOutputB) = outputB;

    if (guestEntry)
    {
        // These are the live FPU temporaries at the selected JR, including the compare's FCR31 CC bit.
        ctx->f[0] = f0;
        ctx->f[1] = f1;
        ctx->f[2] = half;
        ctx->f[3] = width;
        ctx->f[4] = upper;
        ctx->fcr31 = (fcr31 & ~kFcr31Condition) | (condition ? kFcr31Condition : 0u);
        if (writesAt)
            ::ga2::abi::setScalarReg(ctx->r[1], 0x3f800000u);
        // Each generated JR runs its store delay slot, records the JR PC, clears delay state, and returns through RA.
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->branch_pc = kAddr_C01138 + returnOffset;
        ctx->in_delay_slot = false;
    }
}
GA2_END_DISC_NS
