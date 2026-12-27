#include "ga2gen.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t184.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t60.h"
#include "w_t115_support.h"
#include "w_d1_support.h"
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
struct Terminated776
{
};
void stop776(unsigned n, R5900Context *)
{
    if (n == 3u)
        throw Terminated776{};
}
template <bool Again> void exercise776(bool guest, unsigned mode)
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
    constexpr uint32_t entries[] = {0x260d98u, 0x27c900u, 0x262848u, 0x289680u, 0x27d970u};
    constexpr auto entry = entries[GA2_DISC] + (Again ? 0x150u : 0u);
    constexpr uint32_t ex = 0xa30000u, table = 0xa31000u, cie = 0xa32000u, fde = 0xa32100u, object = 0xa33000u,
                       index = 0xa33100u, top = 0xa40000u;
    d1::seedNewlibHeap(top, 0x4000u);
    auto &scheduler = env.scope.runtime.eeScheduler();
    const int lock = scheduler.createSemaphore(1, 1, 0u, 0u), sema = scheduler.createSemaphore(1, 1, 0u, 0u);
    put32(kData_HeapLockOwner, 0xffffffffu);
    put32(kData_HeapLockDepth, 0u);
    put32(kData_HeapLockSema, static_cast<uint32_t>(lock));
    put32(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
    put32(kData_Ptr_FrameObjects_t215, mode >= 2u ? object : 0u);
    const uint32_t objWords[] = {0x100000u, 0x500000u, 0x999000u, index, 1u, 0u};
    std::memcpy(mem(object), objWords, sizeof objWords);
    put32(index, fde);
    // One synthetic CIE and FDE cover the throwing routine and its caller.
    put32(cie, 20u);
    const uint8_t aug[] = {1u, 'e', 'h', 0u};
    std::memcpy(mem(cie + 8u), aug, sizeof aug);
    put32(cie + 12u, table);
    const uint8_t rules[] = {1u, 0x78u, 31u, 0x0cu, 29u, 16u, 0x9fu, 1u};
    std::memcpy(mem(cie + 16u), rules, sizeof rules);
    put32(fde, 12u);
    put32(fde + 4u, fde + 4u - cie);
    put32(fde + 8u, 0x100000u);
    put32(fde + 12u, 0x400000u);
    std::memcpy(mem(kData_Str_CieAugEmpty), "", 1u);
    std::memcpy(mem(kData_Str_CieAugEh), "eh", 3u);
    const uint32_t caller = kReturn + (mode == 3u ? 0x100u : 0u);
    put64(kStack + 8u, caller);
    put32(table, caller - 16u);
    put32(table + 4u, caller);
    put32(table + 8u, kReturn);
    put32(table + 12u, 0xffffffffu);
    put32(kData_Word_EhInfoFn_t111, stubAddress(0));
    put32(kData_Ptr_TerminateHandler_t184, stubAddress(3));
    stubs().results[0] = {ex};
    stubs().effect = &stop776;
    put32(ex + 8u, mode ? 0x80000010u : 0u);
    put32(ex + 12u, 0u);
    const uint32_t cursor = mode == 1u ? 0x1234u : 0u;
    bool stopped = false;
    try
    {
        if constexpr (Again)
            invoke<&Libc_Rethrow_C05540>(env, guest, entry, cursor);
        else
            invoke<&Libc_Throw_C05539>(env, guest, entry);
    }
    catch (const Terminated776 &)
    {
        stopped = true;
    }
    catch (const EeDispatcherTransfer &)
    {
    }
    stubs().effect = nullptr;
    GA2T_CHECK(stopped == (mode < 2u));
    GA2T_CHECK(stubs().seen.size() == (mode >= 2u ? 1u : 2u));
    GA2T_CHECK(get32(ex + 12u) == (Again ? cursor : 0u));
    const auto frame = kStack - (Again ? 0x5a0u : 0x590u);
    GA2T_CHECK(get32(frame + (Again ? 0x48cu : 0x488u)) == ex);
    GA2T_CHECK(get64(frame + (Again ? 0x4a0u : 0x490u)) == pattern(16u));
    if (mode >= 2u)
    {
        GA2T_CHECK(env.ctx.pc == kReturn && get32(ex) == kReturn);
        GA2T_CHECK(get(env.ctx, 29u) == kStack + (mode == 3u ? 16u : 0u));
        GA2T_CHECK(static_cast<uint32_t>(get(env.ctx, 31u)) == entry + (Again ? 0xb8u : 0xa8u));
        GA2T_CHECK(get(env.ctx, 30u) == pattern(30u));
    }
}
} // namespace
int runW776C05539()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (unsigned i = 0; i < 4; ++i)
            exercise776<false>(guest, i);
    return ::ga2test::counters().failures - before;
}
int runW777C05540()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (unsigned i = 0; i < 4; ++i)
            exercise776<true>(guest, i);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW776C05539);
GA2T_REGISTER(runW777C05540);
} // namespace tests
GA2_END_DISC_NS
