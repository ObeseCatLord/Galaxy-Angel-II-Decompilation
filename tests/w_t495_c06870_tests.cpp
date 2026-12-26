#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kBaseA = 0x00910000u;
constexpr uint32_t kBaseB = 0x00911000u;
constexpr uint32_t kEntry[2] = {0x00176938u, 0x001783d8u};
constexpr unsigned d = GA2_DISC_IS(ZETTAI) ? 0u : 1u;
constexpr uint32_t kSceneSlot[2] = {0x002cca6cu, 0x002ce58cu};
constexpr uint32_t kScene = 0x00920000u;

uint32_t gChangeBase = 0u;
uint32_t gChangeState = 0u;
void mutateState495(unsigned, R5900Context *)
{
    if (gChangeBase != 0u) {
        put32(kSelf + 8u, kBaseB);
        put32(kSelf + 0x2f4u, gChangeState);
    }
}

void setup(Env &env, uint32_t active, uint32_t state)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    gChangeBase = 0u;
    gChangeState = 0u;
    put32(kSelf + 0x2f0u, active);
    put32(kSelf + 0x2f4u, state);
    put32(kSelf + 8u, kBaseA);
}

void checkFrame(Env &env, bool transition = false)
{
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    if (transition) {
        // C01960 tail-enters at the caller stack and stores f20 in the old ra slot.
        GA2T_CHECK(get32(kStack - 0x10u) == 0x3f000014u);
        GA2T_CHECK(get64(kStack - 0x18u) == kReturn);
    } else {
        GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    }
    GA2T_CHECK(env.preserved());
}

void inactiveAndInvalid(bool guest)
{
    for (const uint32_t active : {0u, 2u}) {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return;
        setup(env, active, 5u);
        (void)invoke<&CUnitOldCrest_vfn_4>(env, guest, kEntry[d], gptr<void>(kSelf), 0.75f);
        checkFrame(env);
        GA2T_CHECK(::t115test::get(env.ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(active))));
        GA2T_CHECK(stubs().seen.empty());
    }
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 1u, 12u);
    (void)invoke<&CUnitOldCrest_vfn_4>(env, guest, kEntry[d], gptr<void>(kSelf), 0.75f);
    checkFrame(env);
    GA2T_CHECK(::t115test::get(env.ctx, 2u) == 0u);
    GA2T_CHECK(stubs().seen.empty());
}

void pointerAndDefaultStates(bool guest)
{
    for (const uint32_t state : {8u, 11u}) {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return;
        setup(env, 1u, state);
        put32(kSelf + 8u, 0x00912340u);
        (void)invoke<&CUnitOldCrest_vfn_4>(env, guest, kEntry[d], gptr<void>(kSelf), 0.25f);
        checkFrame(env);
        const uint32_t expected = state << 2u;
        const uint64_t expected64 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(expected)));
        GA2T_CHECK(::t115test::get(env.ctx, 2u) == expected64);
        GA2T_CHECK(stubs().seen.empty());
    }
}

void adjustedCallback(bool guest, uint32_t state, uint32_t slot)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 1u, state);
    put16(kBaseA + slot, static_cast<uint16_t>(-12));
    put32(kBaseA + slot + 4u, stubAddress(0));
    stubs().results[0] = {0x123456789abcdef0ull};
    gChangeBase = 1u;
    gChangeState = 9u;
    stubs().effect = &mutateState495;
    (void)invoke<&CUnitOldCrest_vfn_4>(env, guest, kEntry[d], gptr<void>(kSelf), 1.25f);
    checkFrame(env);
    GA2T_CHECK(get32(kSelf + 8u) == kBaseB);
    GA2T_CHECK(get32(kSelf + 0x2f4u) == 9u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u) {
        const auto &call = stubs().seen[0];
        const bool bridge = call.ra == 0x10u;
        GA2T_CHECK(call.a0 == kSelf - 12u);
        GA2T_CHECK(call.f12 == floatBitsOf(1.25f));
        GA2T_CHECK(call.sp + (bridge ? kCalloutGap : 0u) == kStack - 0x10u);
        if (bridge)
            GA2T_CHECK(call.frame[0] == kReturn);
        else
            GA2T_CHECK(get64(static_cast<uint32_t>(call.sp)) == kReturn);
    }
    GA2T_CHECK(::t115test::get(env.ctx, 2u) == 0x123456789abcdef0ull);
}

void realResetDelegates(bool guest)
{
    {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return;
        setup(env, 1u, 4u);
        put32(kSelf + 0x2f8u, 7u);
        put32(kSelf + 0x5ecu, 8u);
        put32(kSelf + 0x1fcu, 9u);
        (void)invoke<&CUnitOldCrest_vfn_4>(env, guest, kEntry[d], gptr<void>(kSelf), 0.5f);
        checkFrame(env);
        GA2T_CHECK(get32(kSelf + 0x2f4u) == 0u && get32(kSelf + 0x2f8u) == 0u);
        GA2T_CHECK(get32(kSelf + 0x5ecu) == 0u && get32(kSelf + 0x1fcu) == 0u);
        GA2T_CHECK(get32(kSelf + 0x300u) == kSelf && get32(kSelf + 0x2fcu) == kSelf);
    }
    {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return;
        setup(env, 1u, 6u);
        put32(kSceneSlot[d], kScene);
        put32(kSelf + 0x2f8u, 2u);
        put32(kSelf + 0x2fcu, kSelf);
        put32(kSelf + 0x1f4u, 0u);
        put32(kSelf + 0x1dc, 0u);
        put32(kScene + (d == 0u ? 0x550u : 0x560u), floatBitsOf(100.0f));
        (void)invoke<&CUnitOldCrest_vfn_4>(env, guest, kEntry[d], gptr<void>(kSelf), 0.5f);
        checkFrame(env, true);
        GA2T_CHECK(get32(kSelf + 0x2f4u) == 0u && get32(kSelf + 0x2f8u) == 0u);
        GA2T_CHECK(get32(kSelf + 0x5ecu) == 0u && get32(kSelf + 0x2fcu) == kSelf);
    }
    {
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return;
        setup(env, 1u, 7u);
        put32(kSelf + 0x2f8u, 5u);
        put32(kSelf + 0x2fcu, 0u);
        (void)invoke<&CUnitOldCrest_vfn_4>(env, guest, kEntry[d], gptr<void>(kSelf), 0.5f);
        checkFrame(env);
        GA2T_CHECK(get64(kStack - 0x28u) == (d == 0u ? 0x176a08u : 0x1784a8u));
        GA2T_CHECK(get32(kSelf + 0x2f4u) == 0u && get32(kSelf + 0x2f8u) == 0u);
        GA2T_CHECK(get32(kSelf + 0x2fcu) == kSelf);
    }
}
}

int runW495C06870()
{
    const int before = ::ga2test::counters().failures;
    for (const bool guest : {false, true}) {
        inactiveAndInvalid(guest);
        pointerAndDefaultStates(guest);
        adjustedCallback(guest, 2u, 0x40u);
        adjustedCallback(guest, 3u, 0x48u);
        adjustedCallback(guest, 5u, 0x50u);
        realResetDelegates(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW495C06870);
}
#endif
GA2_END_DISC_NS
