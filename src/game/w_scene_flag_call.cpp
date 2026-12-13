#include "ga2gen.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001bcd78, mugen-1 0x001c0128, mugen-2 0x001be818, eigou-1 0x001c7380, eigou-2 0x001c0cc0; cluster C02834
// Preserve the caller's saved return address and the dispatch boundary before C00498.
void Game_SetFlagWordCIfWord4_C02834(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_SetFlagWordCIfWord4_C02834;
    if (!ctx || ctx->pc != entry)
    {
        Common_SetFlagWordCIfWord4(self);
        return;
    }
    const uint32_t frame = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])) - 16u;
    ::ga2::abi::setScalarReg(ctx->r[29], static_cast<int32_t>(frame));
    ::ga2::store<uint64_t>(frame, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31])));
    ::ga2::abi::setScalarReg(ctx->r[31], entry + 16u);
    ctx->pc = kAddr_Common_SetFlagWordCIfWord4;
    ::ga2::abi::spin(8u);

    ctx = ::ga2::g_env.ctx;
    const gptr<void> live(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4])));
    const uint32_t record = ::ga2::field<uint32_t>(live, 0);
    Common_SetFlagWordCIfWord4(live);
    ::ga2::abi::setScalarReg(ctx->r[4], static_cast<int32_t>(record));
    ::ga2::abi::setScalarReg(ctx->r[2], 1u);
    const uint32_t sp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
    ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(sp));
    ::ga2::abi::setScalarReg(ctx->r[29], static_cast<int32_t>(sp + 16u));
    ctx->branch_pc = entry + 20u;
    ctx->in_delay_slot = false;
}
GA2_END_DISC_NS
