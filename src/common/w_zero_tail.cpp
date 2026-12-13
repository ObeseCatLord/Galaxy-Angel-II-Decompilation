#include "ga2gen.h"

GA2_BEGIN_DISC_NS
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGlobal = 0x002d20a0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGlobal = 0x002ee6a0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGlobal = 0x002d3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGlobal = 0x002fc7a0u;
#else
    constexpr uint32_t kGlobal = 0x002ef760u;
#endif

    uint64_t scalar(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }
}

// orig zettai 0x0026df98, mugen-1 0x00289ba0, mugen-2 0x0026fa48, eigou-1 0x00296920, eigou-2 0x0028ac10; cluster C05703
// Save RA, load the global into a0, and tail-return the address supplied by C05701.
::ga2::gptr<void> Common_LoadArgumentAndReturnAddress_C05703()
{
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t frame = static_cast<uint32_t>(scalar(ctx, 29)) - 16u;
    ::ga2::abi::setScalarReg(ctx.r[29], static_cast<int32_t>(frame));
    ::ga2::abi::setScalarReg(ctx.r[2], (kGlobal + 0x8000u) & 0xffff0000u);
    ::ga2::store<uint64_t>(frame, scalar(ctx, 31));
    ::ga2::abi::setScalarReg(ctx.r[4], ::ga2::load<int32_t>(kGlobal));
    const uint64_t target = ::ga2::load<uint64_t>(frame);
    ::ga2::abi::setScalarReg(ctx.r[31], target);
    ::ga2::abi::setScalarReg(ctx.r[29], static_cast<int32_t>(frame + 16u));

    // The reference's J directly enters C05701 inside the current dispatch; no extra scheduler pass occurs.
    const auto result = Game_AddressConstant_C05701();
    ctx.branch_pc = kAddr_Game_AddressConstant_C05701 + 4u;
    ctx.pc = static_cast<uint32_t>(target);
    return result;
}

GA2_END_DISC_NS
