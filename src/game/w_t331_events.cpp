// t331: unit constructor and two event mode handlers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t friend8[5] = {0x2d56c0u, 0x2f1e58u, 0x2d7208u, 0x300078u, 0x2f2f18u};
    constexpr uint32_t friend24[5] = {0x2d5718u, 0x2f1ed0u, 0x2d7260u, 0x3000e8u, 0x2f2f90u};
    constexpr uint32_t friend2c[5] = {0x2d5700u, 0x2f1eb8u, 0x2d7248u, 0x300100u, 0x2f2f78u};
    constexpr uint32_t handles331[5] = {0x2b64c0u, 0x2d29c0u, 0x2b7fc0u, 0x2e0a40u, 0x2d3a40u};
    constexpr uint32_t event331[5] = {0x2d4814u, 0x2f0e68u, 0x2d6314u, 0x2feff8u, 0x2f1f28u};
    constexpr uint32_t eventSize331[5] = {0xf8u, 0x100u, 0xf8u, 0x138u, 0x100u};
}

// orig zettai 0x17ce28, mugen-1 0x187790, mugen-2 0x17e8c8, eigou-1 0x18bbe0, eigou-2 0x1882b0; cluster C02116
// CUnitFriend constructor: construct the base and store the three vtable addresses.
void CUnitFriend_CUnitFriend(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
#if GA2_FAMILY_IS(A)
    CUnit_Construct_C06839(self);
#else
    CUnit_CUnit(self);
#endif
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr + 0x24u, friend2c[GA2_DISC]);
    store<uint32_t>(self.addr + 8u, friend8[GA2_DISC]);
    store<uint32_t>(self.addr + 0x2cu, friend24[GA2_DISC]);
    store<uint32_t>(self.addr + 0xb58u, 0u);
    store<uint32_t>(self.addr + 0xb50u, 0u);
    store<uint32_t>(self.addr + 0xb54u, 0u);
#else
    store<uint32_t>(self.addr + 0x2cu, friend2c[GA2_DISC]);
    store<uint32_t>(self.addr + 8u, friend8[GA2_DISC]);
    store<uint32_t>(self.addr + 0x24u, friend24[GA2_DISC]);
#endif
}

// orig zettai 0x1eeec0, mugen-1 0x207f90, mugen-2 0x1f0978, eigou-1 0x2144f0, eigou-2 0x208cf0; cluster C03829
// Copy the argument words into the event mode when the selector and dispatch permit it.
int32_t Game_EventModeSetParameters_C03829(gptr<void> self, uint64_t unused, uint64_t flag, int64_t count, gptr<void> args)
{
    (void)unused;
    ::ga2::GuestFrame f(0x30u);
    w114::save(f, 0x20u, w114::kS2);
    w114::save(f, 0x10u, w114::kS0);
    w114::save(f, 0x18u, w114::kS1);
    w114::save(f, 0x28u, w114::kRa);
    store<uint32_t>(f.addr(), static_cast<uint32_t>(flag));
    const int32_t n = static_cast<int32_t>(static_cast<uint32_t>(count) - 4u);
    if (static_cast<uint32_t>(n) >= 5u)
        return 4;
    if (flag != 2u && Game_DispatchEventKey_C03721(self) != 0u)
        return 2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0xecu, limit = 200u;
#else
    constexpr uint32_t base = 0xc8u, limit = 100u;
#endif
    store<uint32_t>(self.addr + base, load<uint32_t>(args.addr));
    const float x = static_cast<float>(load<int32_t>(args.addr + 4u));
    const uint32_t word = load<uint32_t>(args.addr + 12u);
    const float y = static_cast<float>(load<int32_t>(args.addr + 8u));
    store<uint32_t>(self.addr + base + 12u, word);
    store<float>(self.addr + base + 4u, x);
    store<float>(self.addr + base + 8u, y);
    if (count < 6)
    {
        store<uint32_t>(self.addr + base + 20u, 0xffffffffu);
        store<uint32_t>(self.addr + base + 16u, 0xffffffffu);
    }
    else
    {
        store<uint32_t>(self.addr + base + 16u, load<uint32_t>(args.addr + 16u));
        store<uint32_t>(self.addr + base + 20u, load<uint32_t>(args.addr + 20u));
    }
    if (count < 7)
        store<uint32_t>(self.addr + base + 24u, 100u);
    else
    {
        const int32_t v = load<int32_t>(args.addr + 24u);
        store<uint32_t>(self.addr + base + 24u, static_cast<uint32_t>(v));
        if (v < 0)
            store<uint32_t>(self.addr + base + 24u, 0u);
        else if (v > static_cast<int32_t>(limit))
            store<uint32_t>(self.addr + base + 24u, limit);
    }
    const uint32_t last = count < 8 ? 1u : (load<uint32_t>(args.addr + 28u) != 0u ? 1u : 0u);
    store<uint32_t>(self.addr + base + 28u, last);
    return 0;
}

// orig zettai 0x1ef108, mugen-1 0x2081d8, mugen-2 0x1f0bc0, eigou-1 0x214738, eigou-2 0x208f38; cluster C03831
// For selector 1, set the rate on the resolved event object and dispatch with mode zero.
uint64_t Game_EventModeSetRateCommand_C03831(gptr<void> self, uint64_t unused1, uint64_t unused2, uint64_t selector, gptr<int32_t> args)
{
    (void)unused1;
    (void)unused2;
    {
        ::ga2::GuestFrame f(0x30u);
        w114::save(f, 0x18u, w114::kS3);
        w114::save(f, 0u, w114::kS0);
        w114::save(f, 8u, w114::kS1);
        w114::save(f, 0x10u, w114::kS2);
        w114::save(f, 0x20u, w114::kRa);
        auto *ctx = ::ga2::g_env.ctx;
        uint32_t saved;
        std::memcpy(&saved, &ctx->f[20], 4);
        store<uint32_t>(f.addr() + 0x28u, saved);
        if (selector != 1u)
            return 4u;
        const int32_t value = load<int32_t>(args.addr);
        uint32_t table = load<uint32_t>(handles331[GA2_DISC]);
        // Keep the computed rate in the native frame across lazy initialization calls.
        const float rate = ::ga2::fdivS(static_cast<float>(value), 1000.0f);
        ctx->f[20] = rate;
        if (table == 0u)
        {
            table = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(handles331[GA2_DISC], table);
        }
        uint32_t event = load<uint32_t>(event331[GA2_DISC]);
        if (event == 0u)
        {
            event = C00059(eventSize331[GA2_DISC]).addr;
            AdvMode_CEventMode_CEventMode(gptr<void>(event));
            store<uint32_t>(event331[GA2_DISC], event);
        }
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 5u);
        const uint32_t object = HandleTable_GetValue(gptr<void>(table), handle);
        ctx->f[20] = rate;
        ctx->f[12] = rate;
        Game_SetRateOrClear1C08OfFour(gptr<void>(object), rate);
        std::memcpy(&ctx->f[20], &saved, 4);
    }
    return Game_DispatchAndClearEventKey_C03722(self, 0u);
}
GA2_END_DISC_NS
