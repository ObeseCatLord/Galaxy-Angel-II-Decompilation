#include "ga2gen.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1c2508, eigou-1 0x1c9b08, eigou-2 0x1c30a0; cluster C02945
// A nonzero 64-bit flag enables the two triples. Only the low word is stored.
void Game_StoreTriples_C02945(gptr<void> self, uint32_t value, uint64_t flag, float a, float b, float c, float d,
                              float e, float f)
{
    if (flag != 0)
    {
        ::ga2::store<uint32_t>(self.addr + 0x160, value);
        ::ga2::store<float>(self.addr + 0x180, a);
        ::ga2::store<float>(self.addr + 0x184, b);
        ::ga2::store<float>(self.addr + 0x188, c);
        ::ga2::store<float>(self.addr + 0x190, d);
        ::ga2::store<float>(self.addr + 0x194, e);
        ::ga2::store<float>(self.addr + 0x198, f);
    }
    ::ga2::store<uint32_t>(self.addr + 0x1a0, static_cast<uint32_t>(flag));
    ::ga2::store<uint32_t>(self.addr + 0x1a4, 0);
    if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Game_StoreTriples_C02945)
    {
        ctx->branch_pc = kAddr_Game_StoreTriples_C02945 + 0x28;
        ctx->in_delay_slot = false;
    }
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1fb4f8; cluster C03479
// The split entry receives a byte displacement in v1. The first output can alias the second input.
uint32_t Game_LoadPair_C03479(gptr<void> base, uint64_t, gptr<float> first, gptr<float> second)
{
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t slot = base.addr + static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[3]));
    const uint32_t record = ::ga2::load<uint32_t>(slot + 0x50);
    ::ga2::abi::setScalarReg(ctx.r[3], static_cast<int32_t>(slot));
    ::ga2::abi::setScalarReg(ctx.r[4], static_cast<int32_t>(record));
    ctx.f[0] = ::ga2::load<float>(record + 0x1c);
    ::ga2::store<float>(first.addr, ctx.f[0]);
    ctx.f[1] = ::ga2::load<float>(record + 0x20);
    ::ga2::store<float>(second.addr, ctx.f[1]);
    ctx.branch_pc = kAddr_Game_LoadPair_C03479 + 0x18;
    ctx.in_delay_slot = false;
    return 1;
}
#endif
GA2_END_DISC_NS
