#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf643 = 0x00960000u;
constexpr uint32_t kModel643 = 0x00961000u;
constexpr uint32_t kStack643 = 0x01fc0000u;
constexpr uint32_t kEntry643[5] = {0x001e6d90u, 0x001ff470u, 0x001e8838u, 0x00209d88u, 0x00200070u};
constexpr uint32_t kDiagLeft643[5] = {0x002b6610u, 0x002d2b10u, 0x002b8110u, 0x002e0b90u, 0x002d3b90u};
constexpr uint32_t kDiagRight643[5] = {0x002b6614u, 0x002d2b14u, 0x002b8114u, 0x002e0b94u, 0x002d3b94u};
constexpr uint32_t kScene643[5] = {0x002cdb80u, 0x002ea1b0u, 0x002cf6a0u, 0x002f82b0u, 0x002eb260u};
constexpr unsigned d643 = GA2_DISC;

void setup643(Env &e, bool modelPresent)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    std::memset(mem(kSelf643), 0, 0x180u);
    std::memset(mem(kModel643), 0, 0x80u);
    put32(kSelf643 + 8u, modelPresent ? kModel643 : 0u);
    put32(kSelf643 + 0x30u, ::ga2::bitsOfFloat(2.0f));
    put32(kSelf643 + 0xecu, ::ga2::bitsOfFloat(7.0f));
    put32(kModel643 + 0x30u, 0u);
    put32(kDiagLeft643[d643], 1u);
    put32(kDiagRight643[d643], 2u);
    put32(kScene643[d643] + 0x54u, 0x12345678u);
}

void earlyExit643(bool guest, bool modelPresent)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    setup643(e, modelPresent);
    e.ctx.f[20] = -3.25f;
    const uint32_t savedF20 = ::ga2::bitsOfFloat(e.ctx.f[20]);
    const uint32_t timer = get32(kSelf643 + 0x30u);
    const uint32_t elapsed = get32(kSelf643 + 0xecu);
    invoke<&C03708>(e, guest, kEntry643[d643], 0.25f, gptr<void>(kSelf643));
    GA2T_CHECK(get32(kSelf643 + 0x30u) == timer);
    GA2T_CHECK(get32(kSelf643 + 0xecu) == elapsed);
    GA2T_CHECK(get(e.ctx, 29u) == kStack643 && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(get64(kStack643 - 0x20u) == pattern(16u));
    GA2T_CHECK(get64(kStack643 - 0x20u + 8u) == pattern(17u));
    GA2T_CHECK(get64(kStack643 - 0x20u + 0x10u) == kReturn);
    GA2T_CHECK(get32(kStack643 - 0x20u + 0x18u) == savedF20);
    GA2T_CHECK(::ga2::bitsOfFloat(e.ctx.f[20]) == savedF20);
    for(unsigned reg:{16u,17u,18u,19u,20u,21u,22u,23u,28u,30u})
        GA2T_CHECK(get(e.ctx,reg)==pattern(reg));
    GA2T_CHECK(floatBitsOf(e.ctx.f[21])==0x3f000015u && floatBitsOf(e.ctx.f[22])==0x3f000016u);
}
}

int runW643C03708()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        earlyExit643(guest, false);
        earlyExit643(guest, true);
        Env e;
        if (!e.ok) continue;
        setup643(e, true);
        // A stopped script enters the VM and immediately returns its current state.
        put32(kModel643 + 0x30u, 2u);
        invoke<&C03708>(e, guest, kEntry643[d643], 0.25f, gptr<void>(kSelf643));
        const uint32_t vmFrame = kStack643 - 0x20u - 0x90u;
        GA2T_CHECK(get64(vmFrame + 0x40u) == 2u);
        GA2T_CHECK(get64(vmFrame + 0x48u) == kSelf643);
        GA2T_CHECK(get32(kSelf643 + 0x30u) == ::ga2::bitsOfFloat(1.75f));
        GA2T_CHECK(get(e.ctx,16u)==pattern(16u) && get(e.ctx,17u)==pattern(17u));
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW643C03708);
}
GA2_END_DISC_NS
