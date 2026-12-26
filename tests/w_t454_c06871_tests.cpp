#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00920000u;
constexpr uint32_t kTarget = 0x00921000u;
constexpr uint32_t kFallback = 0x00922000u;
constexpr uint32_t kEntry =
#if GA2_DISC_IS(ZETTAI)
    0x00176a18u;
#else
    0x001784b8u;
#endif

void prepare(Env &env)
{
    clearArena();
    env.prepare();
    stubs().reset();
    put32(kSelf + 0x2fcu, kTarget);
    put32(kTarget + 0x364u, 1u);
    put32(kTarget + 0x1d0u, 1u);
    put32(kSelf + 0x1dcu, 1u);
    put32(kTarget + 0x168u, 10u);
    put32(kTarget + 0x680u, floatBitsOf(0.5f));
    put32(kTarget + 0x7f0u, floatBitsOf(1.f));
    put32(kSelf + 0x180u, floatBitsOf(2.f));
    put32(kSelf + 0x184u, floatBitsOf(0.f));
    put32(kSelf + 0x188u, floatBitsOf(0.f));
    put32(kTarget + 0x180u, floatBitsOf(0.f));
    put32(kTarget + 0x184u, floatBitsOf(0.f));
    put32(kTarget + 0x188u, floatBitsOf(0.f));
}

void stateTransition(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env);
    put32(kSelf + 0x1ecu, 1u);
    put32(kSelf + 0x1f0u, 1u);
    put32(kSelf + 0x1e8u, 7u);
    put32(kSelf + 0x1e4u, 7u);
    put32(kSelf + 0x99cu, 0u);
    (void)invoke<&CUnitOldCrest_vfn_8_C06871>(env, guest, kEntry, gptr<void>(kSelf), 0.375f);
    GA2T_CHECK(get32(kSelf + 0x2f4u) == 3u);
    GA2T_CHECK(get32(kSelf + 0x2fcu) == kTarget);
    GA2T_CHECK(env.ctx.vu0_q == 2.f);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(stubs().seen.empty());
}

void callPathWithEmptyEmitterList(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env);
    put32(kSelf + 0x1ecu, 0u); // delay-slot distance is still calculated before the paired updates
    put32(kSelf + 0x5ecu, 0x99u); // unknown aim state returns without additional effects in C06855
    put32(kSelf + 0x358u, 0u);
    put32(kSelf + 0x35cu, 0u);
    (void)invoke<&CUnitOldCrest_vfn_8_C06871>(env, guest, kEntry, gptr<void>(kSelf), 0.625f);
    GA2T_CHECK(get32(kSelf + 0x5ecu) == 0x99u);
    GA2T_CHECK(get32(kSelf + 0x2fcu) == kTarget);
    GA2T_CHECK(env.ctx.vu0_q == 2.f);
    GA2T_CHECK(env.preserved());
}

void invalidReset(bool guest)
{
    Env env;
    if (!env.ok) return;
    for (unsigned why = 0; why < 4u; ++why) {
        prepare(env);
        if (why == 0u) put32(kSelf + 0x2fcu, 0u);
        if (why == 1u) put32(kTarget + 0x364u, 0u);
        if (why == 2u) put32(kTarget + 0x1d0u, 0u);
        if (why == 3u) put32(kSelf + 0x1dcu, 0u);
        put32(kSelf + 0x99cu, 0u);
        put32(kSelf + 0x1f4u, 0u);
        put32(kSelf + 0x2f4u, 0x11111111u);
        put32(kSelf + 0x2f8u, 0x22222222u);
        put32(kSelf + 0x5ecu, 0x33333333u);
        put32(kSelf + 0x1fcu, 0x44444444u);
        (void)invoke<&CUnitOldCrest_vfn_8_C06871>(env, guest, kEntry, gptr<void>(kSelf), 0.25f);
        GA2T_CHECK(get32(kSelf + 0x2f4u) == 0u && get32(kSelf + 0x2f8u) == 0u);
        GA2T_CHECK(get32(kSelf + 0x5ecu) == 0u && get32(kSelf + 0x1fcu) == 0u);
        GA2T_CHECK(get32(kSelf + 0x2fcu) == kSelf);
        GA2T_CHECK(env.preserved());
    }
}

void fallbackRetarget(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env);
    put32(kSelf + 0x2fcu, 0u);
    put32(kSelf + 0x99cu, 1u);
    put32(kSelf + 0x300u, kFallback);
    put32(kSelf + 0x1fcu, 0xaaaaaaaa);
    put32(kSelf + 0x5ecu, 0xbbbbbbbb);
    put32(kSelf + 0x2f8u, 0xcccccccc);
    (void)invoke<&CUnitOldCrest_vfn_8_C06871>(env, guest, kEntry, gptr<void>(kSelf), 0.5f);
    GA2T_CHECK(get32(kSelf + 0x2f4u) == 4u);
    GA2T_CHECK(get32(kSelf + 0x2fcu) == kFallback);
    GA2T_CHECK(get32(kSelf + 0x1fcu) == 0u && get32(kSelf + 0x5ecu) == 0u);
    GA2T_CHECK(get32(kSelf + 0x2f8u) == 0xcccccccc);
    GA2T_CHECK(env.preserved());
}
}

int runW454C06871()
{
    const int before = ::ga2test::counters().failures;
    stateTransition(false);
    stateTransition(true);
    callPathWithEmptyEmitterList(false);
    callPathWithEmptyEmitterList(true);
    invalidReset(false);
    invalidReset(true);
    fallbackRetarget(false);
    fallbackRetarget(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW454C06871);
}
#endif
GA2_END_DISC_NS
