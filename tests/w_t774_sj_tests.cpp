#include "ga2gen.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t184.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
struct Terminate774
{
};
void terminate774(unsigned index, R5900Context *)
{
    if (index == 3u)
        throw Terminate774{};
}
template <auto Fn, bool Pop> void exercise774(bool guest, unsigned mode)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t entries[] = {0x260368u, 0x27bed0u, 0x261e18u, 0x288c50u, 0x27cf40u};
    constexpr uint32_t eh = 0x940000u, outer = eh + 0x100u, landing = eh + 0x200u, inner = eh + 0x300u;
    constexpr uint32_t chain = eh + 0x400u, fp = 0x1e52000u, sp = 0x1e50000u;
    put32(kData_Word_EhInfoFn_t111, stubAddress(0));
    put32(kData_Ptr_TerminateHandler_t184, stubAddress(3));
    stubs().results[0] = {eh, eh};
    stubs().effect = &terminate774;
    put32(eh + 4u, Pop ? inner : landing);
    put32(eh + 8u, mode == 2u ? 0u : 0x555u);
    put32(inner, landing);
    put32(landing, mode == 3u ? 0u : outer);
    put32(landing + 8u, fp);
    const uint32_t target = mode == 4u ? entries[GA2_DISC] + 0xb0u
                              : mode == 5u ? entries[GA2_DISC] + 0x210u : kReturn;
    put32(landing + 12u, target);
    put32(landing + 16u, sp);
    const auto record = Pop ? inner : landing;
    if (mode == 1u)
    {
        put32(record + 4u, chain);
        put32(chain, chain + 16u);
        put32(chain + 4u, stubAddress(1));
        put32(chain + 8u, 0x1122u);
        put32(chain + 16u, 0u);
        put32(chain + 20u, stubAddress(2));
        put32(chain + 24u, 0x3344u);
    }
    bool terminated = false;
    try
    {
        invoke<Fn>(env, guest, entries[GA2_DISC] + (Pop ? 0x160u : 0u));
    }
    catch (const Terminate774 &)
    {
        terminated = true;
    }
    catch (const EeDispatcherTransfer &)
    {
    }
    stubs().effect = nullptr;
    GA2T_CHECK(terminated == (mode >= 2u));
    GA2T_CHECK(get32(record + 4u) == 0u);
    GA2T_CHECK(get32(eh + 4u) == (mode == 2u || mode == 3u ? landing : outer));
    const auto &calls = stubs().seen;
    GA2T_CHECK(calls.size() == (Pop ? 2u : 1u) + (mode == 1u ? 2u : 0u) + (mode >= 2u ? 1u : 0u));
    if (mode == 1u && calls.size() >= 3u)
    {
        GA2T_CHECK(calls[1].stub == 1u && calls[1].a0 == 0x1122u && calls[1].a1 == 2u);
        GA2T_CHECK(calls[2].stub == 2u && calls[2].a0 == 0x3344u && calls[2].a1 == 2u);
    }
    if (!terminated)
    {
        GA2T_CHECK(env.ctx.pc == kReturn);
        GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 30u) == fp);
        GA2T_CHECK(get(env.ctx, 2u) == landing + 8u && get(env.ctx, 3u) == kReturn);
    }
}
} // namespace
int runW774C05528()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (unsigned mode = 0; mode < 6u; ++mode)
            exercise774<&Libc_SjThrow_C05528, false>(guest, mode);
    return ::ga2test::counters().failures - before;
}
int runW775C05529()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (unsigned mode = 0; mode < 6u; ++mode)
            exercise774<&Libc_SjPopAndThrow_C05529, true>(guest, mode);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW774C05528);
GA2T_REGISTER(runW775C05529);
} // namespace tests
GA2_END_DISC_NS
