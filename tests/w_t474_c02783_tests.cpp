#include "ga2gen.h"
#include "w_t115_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kEntry2783[]{0x1bbaf8u, 0x1bdc38u, 0x1bd598u, 0x1c3760u, 0x1be7d0u};
constexpr uint32_t kFrameworkSlot2783[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kSelf = 0x00910000u;
constexpr uint32_t kStreamCell = 0x00920000u;
constexpr uint32_t kStream = 0x00930000u;
constexpr uint32_t kStreamTable = 0x00931000u;
constexpr uint32_t kKeyTable = 0x00932000u;
constexpr uint32_t kChildren = 0x00940000u;
constexpr uint32_t kChildA = 0x00941000u;
constexpr uint32_t kChildB = 0x00942000u;
constexpr uint32_t kVtable = 0x00943000u;

uint32_t gChildren = 0u;
unsigned gDispatchCalls = 0u;
std::array<uint64_t, 5> gOuterFrame{};
uint32_t gSavedF20 = 0u;

void installSecondChildAndCaptureFrame(unsigned stub, R5900Context *ctx)
{
    if (stub != 0u || gDispatchCalls++ != 0u)
        return;
    const uint32_t callSp = static_cast<uint32_t>(get(*ctx, 29u));
    const uint32_t outerFrame = callSp + 0x50u; // callback callout + C00347's frame, above C02783's frame.
    for (unsigned i = 0; i < 5u; ++i)
        gOuterFrame[i] = ::ga2::load<uint64_t>(outerFrame + 8u * i);
    gSavedF20 = ::ga2::load<uint32_t>(outerFrame + 0x28u);
    put32(gChildren + 4u, kChildB);
}

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf), 0, 0x20u);
    std::memset(mem(kStreamCell), 0, 0x20u);
    std::memset(mem(kStream), 0, 0x20u);
    std::memset(mem(kStreamTable), 0, 0x20u);
    std::memset(mem(kChildren), 0, 0x60u);

    const uint32_t framework = 0x00900000u;
    put32(kFrameworkSlot2783[GA2_DISC], framework);
    put32(framework + 0x24u, kChildren);
    put32(kStreamCell, kStream);
    put32(kStream + 4u, 0x00950000u); // stream origin used by Common_SeekStream.
    put32(kStream + 8u, kStreamTable);
    put32(kStream + 0x10u, 0x76543210u);
    put32(kStreamTable + 4u, floatBitsOf(2.75f));
    put32(kStreamTable + 8u, 0x34u);

    put32(kChildren + 0x40u, 0u);
    put32(kChildren + 0x4cu, 1u);
    put32(kChildren + 0x48u, kKeyTable);
    put32(kKeyTable + 0x26u * 4u, 0x2468u);
    put32(kChildA, kVtable);
    put32(kChildB, kVtable);
    put16(kVtable + 0x10u, 4u);
    put32(kVtable + 0x14u, stubAddress(0u));

    gChildren = kChildren;
    gDispatchCalls = 0u;
    gOuterFrame.fill(0u);
    gSavedF20 = floatBitsOf(env.ctx.f[20]);
    stubs().effect = &installSecondChildAndCaptureFrame;
}

void checkCallFrame(Env &env)
{
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(env.preserved());
}

void startsTimer(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put32(kSelf + 8u, floatBitsOf(77.0f));
    put32(kSelf + 0xcu, 0u);
    const int32_t result = static_cast<int32_t>(invoke<&Game_SeekStreamIfListKeyAndAdvance_C02783>(
        env, guest, kEntry2783[GA2_DISC], gptr<uint32_t>(kStreamCell), gptr<void>(kSelf), 0.5f));
    GA2T_CHECK(result == 1);
    GA2T_CHECK(get32(kSelf + 8u) == floatBitsOf(2.75f));
    GA2T_CHECK(get32(kSelf + 0xcu) == 1u);
    GA2T_CHECK(get32(kStream + 0x10u) == 0u);
    GA2T_CHECK(stubs().seen.empty());
    checkCallFrame(env);
}

void timerStillPositive(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put32(kSelf + 8u, floatBitsOf(1.75f));
    put32(kSelf + 0xcu, 1u);
    put32(kStream + 0x10u, 0xfaceu);
    const int32_t result = static_cast<int32_t>(invoke<&Game_SeekStreamIfListKeyAndAdvance_C02783>(
        env, guest, kEntry2783[GA2_DISC], gptr<uint32_t>(kStreamCell), gptr<void>(kSelf), 0.5f));
    GA2T_CHECK(result == 1);
    GA2T_CHECK(get32(kSelf + 8u) == floatBitsOf(1.25f));
    GA2T_CHECK(get32(kSelf + 0xcu) == 1u);
    GA2T_CHECK(get32(kStream + 0x10u) == 0u);
    checkCallFrame(env);
}

void timerExpires(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put32(kSelf + 8u, floatBitsOf(0.5f));
    put32(kSelf + 0xcu, 1u);
    put32(kStream + 0x10u, 0xfaceu);
    const int32_t result = static_cast<int32_t>(invoke<&Game_SeekStreamIfListKeyAndAdvance_C02783>(
        env, guest, kEntry2783[GA2_DISC], gptr<uint32_t>(kStreamCell), gptr<void>(kSelf), 0.5f));
    GA2T_CHECK(result == 0);
    GA2T_CHECK(get32(kSelf + 8u) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(kSelf + 0xcu) == 0u);
    GA2T_CHECK(get32(kStream + 0x10u) == 0xfaceu);
    checkCallFrame(env);
}

void handledByChild(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put32(kSelf + 8u, floatBitsOf(3.0f));
    put32(kSelf + 0xcu, 1u);
    put32(kStream + 0x10u, 0xfaceu);
    put32(kChildren, kChildA);
    put32(kKeyTable + 0x26u * 4u, 0x2468u);
    stubs().results[0] = {1u, 1u};

    const int32_t result = static_cast<int32_t>(invoke<&Game_SeekStreamIfListKeyAndAdvance_C02783>(
        env, guest, kEntry2783[GA2_DISC], gptr<uint32_t>(kStreamCell), gptr<void>(kSelf), 0.25f));
    GA2T_CHECK(result == 0);
    GA2T_CHECK(get32(kSelf + 8u) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(kSelf + 0xcu) == 0u);
    GA2T_CHECK(get32(kStream + 8u) == 0x00950034u);
    GA2T_CHECK(get32(kStream + 0x10u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u); // second child is installed by the first child's callback.
    if (stubs().seen.size() == 2u)
    {
        GA2T_CHECK(stubs().seen[0].a0 == kChildA + 4u);
        GA2T_CHECK(stubs().seen[1].a0 == kChildB + 4u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(stubs().seen[0].a1 == 0x800u && stubs().seen[1].a1 == 0x800u);
#else
        GA2T_CHECK(stubs().seen[0].a1 == 0x2468u && stubs().seen[1].a1 == 0x2468u);
#endif
    }
    for (unsigned i = 0; i < 4u; ++i)
        GA2T_CHECK(gOuterFrame[i] == pattern(16u + i));
    GA2T_CHECK(gOuterFrame[4] == kReturn);
    GA2T_CHECK(gSavedF20 == floatBitsOf(0.5f) + 20u);
    checkCallFrame(env);
}
}

int runW474C02783()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        startsTimer(guest);
        timerStillPositive(guest);
        timerExpires(guest);
        handledByChild(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW474C02783);
}
GA2_END_DISC_NS
