#include "ga2gen.h"

#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kC04435Word =
#if GA2_DISC_IS(ZETTAI)
        0x007f65d4u;
#elif GA2_DISC_IS(MUGEN_1)
        0x00514114u;
#elif GA2_DISC_IS(MUGEN_2)
        0x007f8254u;
#elif GA2_DISC_IS(EIGOU_1)
        0x00522994u;
#else
        0x00515594u;
#endif

    R5900Context *guestEntry(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }

    void setWord(R5900Context &ctx, unsigned index, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], static_cast<int32_t>(value));
    }
}

// orig zettai 0x00219f68, mugen-1 0x00233798, mugen-2 0x0021ba18, eigou-1 0x00240498, eigou-2 0x00234808; cluster C04435
// Returns whether the loaded D04892 word equals two; the final sltiu is in JR's delay slot.
int32_t C04435()
{
    auto *ctx = guestEntry(kAddr_C04435);
    if (ctx)
    {
        const uint32_t lui = (kC04435Word + 0x8000u) & 0xffff0000u;
        setWord(*ctx, 3u, lui);
        ctx->pc = kAddr_C04435 + 4u;
    }

    const int32_t loaded = ::ga2::load<int32_t>(kC04435Word);
    const uint64_t xori = static_cast<uint64_t>(static_cast<int64_t>(loaded)) ^ 2u;
    const int32_t result = xori < 1u ? 1 : 0;
    if (ctx)
    {
        setWord(*ctx, 2u, static_cast<uint32_t>(result));
        ctx->branch_pc = kAddr_C04435 + 0x0cu;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[31]));
    }
    return result;
}

GA2_END_DISC_NS
