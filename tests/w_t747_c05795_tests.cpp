#include "ga2gen.h"
#include "w_t169_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
int runW747C05795()
{
    const int before = ::ga2test::counters().failures;
    namespace io = ::t169test;
    constexpr uint32_t status = 0x1000f000u;
    for (bool guest : {false, true})
    for (uint32_t eie : {0u, 0x10000u})
    {
        io::World world;
        if (guest) world.runtime.registerFunction(kAddr_VSync2, &::ga2::abi::callin<&VSync2, 0u>);
        bool returned = false;
        world.run([&](R5900Context &ctx, PS2Runtime &rt) {
            ::ga2::g_env.ctx = &ctx;
            io::set(ctx, 29u, io::kSp);
            io::set(ctx, 31u, io::kReturnTo);
            ctx.cop0_status = (ctx.cop0_status & ~0x10000u) | eie;
            const auto start = rt.eeScheduler().currentVSyncTick();
            const auto result = guest ? io::enter<&VSync2>(kAddr_VSync2, ctx, rt, {}) : VSync2();
            const auto tick = rt.eeScheduler().currentVSyncTick();
            GA2T_CHECK(tick == start + 1u);
            GA2T_CHECK(result == tick);
            GA2T_CHECK((ctx.cop0_status & 0x10000u) == eie);
            GA2T_CHECK((world.reg(status) & 4u) == 0u);
            GA2T_CHECK(io::get(ctx, 29u) == io::kSp);
            uint32_t savedReturn = io::kReturnTo;
#ifdef runNative
            // The comparison harness enters a typed original via an ABI call-out.
            if (!guest && ::origcheck::find(reinterpret_cast<void *>(&VSync2)))
                savedReturn = ::ga2::abi::kCalloutReturnPc;
#endif
            GA2T_CHECK(::ga2::load<uint64_t>(io::kSp - 0x10u) == savedReturn);
            GA2T_CHECK(::ga2::load<uint32_t>(io::kSp - 0x20u) == 1u);
            GA2T_CHECK(::ga2::load<uint64_t>(io::kSp - 0x18u) == tick);
            returned = true;
        }, [](R5900Context &, PS2Runtime &) {}, 2);
        GA2T_CHECK(returned);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW747C05795);
}
GA2_END_DISC_NS
