#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kActive =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x300u;
#elif GA2_DISC_IS(EIGOU_1)
    0x364u;
#else
    0x344u;
#endif
constexpr uint32_t kTarget =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x2fcu;
#elif GA2_DISC_IS(EIGOU_1)
    0x360u;
#else
    0x340u;
#endif
constexpr uint32_t kValid =
#if GA2_DISC_IS(EIGOU_1)
    0x184u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x364u;
#else
    0x3bcu;
#endif
constexpr uint32_t kHp =
#if GA2_DISC_IS(EIGOU_1)
    0x208u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x1d0u;
#else
    0x204u;
#endif
constexpr uint32_t kPhase =
#if GA2_DISC_IS(EIGOU_1)
    0xb50u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x970u;
#else
    0xa50u;
#endif
constexpr uint32_t kAnimator =
#if GA2_DISC_IS(EIGOU_1)
    0x764u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x624u;
#else
    0x684u;
#endif
constexpr uint32_t kResetFlag =
#if GA2_DISC_IS(EIGOU_1)
    0x238u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x1f4u;
#else
    0x22cu;
#endif
constexpr uint32_t kResetA =
#if GA2_DISC_IS(EIGOU_1)
    0x354u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x2f4u;
#else
    0x334u;
#endif
constexpr uint32_t kResetB =
#if GA2_DISC_IS(EIGOU_1)
    0x35cu;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x2f8u;
#else
    0x33cu;
#endif
constexpr uint32_t kResetC =
#if GA2_DISC_IS(EIGOU_1)
    0x720u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x5ecu;
#else
    0x648u;
#endif
constexpr uint32_t kResetTail =
#if GA2_DISC_IS(EIGOU_1)
    0x240u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x1fcu;
#else
    0x234u;
#endif
constexpr uint32_t kResetTail2 =
#if GA2_DISC_IS(EIGOU_1)
    0x36cu;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x304u;
#else
    0x348u;
#endif
constexpr uint32_t kScale =
#if GA2_DISC_IS(EIGOU_1)
    0x968u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x7f0u;
#else
    0x860u;
#endif
constexpr uint32_t kRadius =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x680u;
#elif GA2_DISC_IS(EIGOU_1)
    0x7c0u;
#else
    0x6e0u;
#endif
constexpr uint32_t kPosition =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    0x180u;
#else
    0x190u;
#endif
constexpr uint32_t kEntry =
#if GA2_DISC_IS(ZETTAI)
    0x1734d0u;
#elif GA2_DISC_IS(MUGEN_1)
    0x17e0c8u;
#elif GA2_DISC_IS(MUGEN_2)
    0x174f70u;
#elif GA2_DISC_IS(EIGOU_1)
    0x181f28u;
#else
    0x17ebe8u;
#endif
constexpr uint32_t kAnimObject = 0x00902000u, kAnimTable = 0x00903000u;
constexpr uint32_t kDispatchTable = 0x00904000u;
constexpr uint32_t kGameSlot =
#if GA2_DISC_IS(ZETTAI)
    0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_2)
    0x002ce58cu;
#else
    0u;
#endif

void baseWorld(Env &env)
{
    clearArena();
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    stubs().reset();
    constexpr uint32_t active = 0x00901000u, target = 0x00902000u;
    put32(kSelf + kActive, active);
    put32(kSelf + kTarget, target);
    put32(active + kValid, 1u);
#if GA2_DISC_IS(EIGOU_1)
    put32(active + 0x3ecu, 1u);
#endif
    put32(active + kHp, 1u);
    put32(kSelf + kPhase, 1u);
    put32(kSelf + kAnimator, kAnimObject);
    put32(kAnimObject, kAnimTable);
    put16(kAnimTable + 0x28u, static_cast<uint16_t>(-4));
    put32(kAnimTable + 0x2cu, stubAddress(2));
    put16(kAnimTable + 0x38u, static_cast<uint16_t>(-16));
    put32(kAnimTable + 0x3cu, stubAddress(0));
    put32(kSelf + 8u, kDispatchTable);
    put16(kDispatchTable +
#if GA2_DISC_IS(EIGOU_1)
          0x48u,
#else
          0x40u,
#endif
          12u);
    put32(kDispatchTable +
#if GA2_DISC_IS(EIGOU_1)
          0x4cu,
#else
          0x44u,
#endif
          stubAddress(1));
    put32(target + 0x168u, 10u);
#if GA2_DISC_IS(EIGOU_1)
    put32(target + 0x16cu, 0x14u);
#else
    put32(target + 0x16cu, 10u);
#endif
    put32(target + kRadius, floatBitsOf(0.5f));
    put32(target + kScale, floatBitsOf(1.0f));
    put32(kSelf + kPosition, floatBitsOf(3.0f));
    put32(kSelf + kPosition + 4u, floatBitsOf(0.0f));
    put32(kSelf + kPosition + 8u, floatBitsOf(0.0f));
    put32(target + kPosition, floatBitsOf(0.0f));
    put32(target + kPosition + 4u, floatBitsOf(0.0f));
    put32(target + kPosition + 8u, floatBitsOf(0.0f));
    if (kGameSlot != 0u) {
        put32(kGameSlot, 0x00905000u);
        put32(0x00905000u + 0x544u, 0xdeadbeefu); // keep the family-A continuation on the local vtable path
        put32(kSelf + 0x168u, 0u);
    }
    stubs().results[0].push_back(1u);
}

void oneEntry(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    baseWorld(env);
    const float dt = 0.375f;
    (void)invoke<&CUnitCrest_vfn_10>(env, guest, kEntry, gptr<void>(kSelf), dt);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u) {
        const Seen &ready = stubs().seen[0];
        const Seen &dispatch = stubs().seen[1];
        GA2T_CHECK(ready.stub == 0u && ready.a0 == kAnimObject - 16u);
        GA2T_CHECK(ready.a1 == kAnimObject);
        GA2T_CHECK(dispatch.stub == 1u && dispatch.a0 == kSelf + 12u);
        GA2T_CHECK(dispatch.f12 == floatBitsOf(dt));
        GA2T_CHECK(dispatch.f20 == floatBitsOf(dt));
        // The original saves incoming s0 before copying self into the register.
        const bool bridge = dispatch.ra == 0x10u;
        GA2T_CHECK(dispatch.sp == kStack - 0x30u - (bridge ? kCalloutGap : 0u));
        GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u));
        GA2T_CHECK(dispatch.frame[bridge ? 3u : 1u] == kReturn);
        GA2T_CHECK((dispatch.frame[bridge ? 4u : 2u] & 0xffffffffu) == 0x3f000014u);
    }
}

void phaseTransition(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    baseWorld(env);
    stubs().results[0].clear();
    stubs().results[0].push_back(0u);
    (void)invoke<&CUnitCrest_vfn_10>(env, guest, kEntry, gptr<void>(kSelf), 0.5f);
    GA2T_CHECK(get32(kSelf + kPhase) == 2u);
    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() == 3u) {
        const Seen &ready = stubs().seen[0];
        const Seen &change = stubs().seen[1];
        const Seen &dispatch = stubs().seen[2];
        GA2T_CHECK(ready.stub == 0u && ready.a0 == kAnimObject - 16u && ready.a1 == kAnimObject);
        GA2T_CHECK(change.stub == 2u && change.a0 == kAnimObject - 4u);
        GA2T_CHECK(change.a1 == 2u && change.a2 == kAnimObject);
        GA2T_CHECK(dispatch.stub == 1u && dispatch.f12 == floatBitsOf(0.5f));
    }
    GA2T_CHECK(env.preserved());
}

void phaseZeroOutsideRange(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    baseWorld(env);
    put32(kSelf + kPhase, 0u);
    put32(kSelf +
#if GA2_DISC_IS(EIGOU_1)
          0x3d0u,
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
          0x34cu,
#else
          0x3a0u,
#endif
          floatBitsOf(0.0f));
    (void)invoke<&CUnitCrest_vfn_10>(env, guest, kEntry, gptr<void>(kSelf), 0.625f);
    GA2T_CHECK(floatBitsOf(env.ctx.vu0_q) == floatBitsOf(3.f));
    GA2T_CHECK(get32(kSelf + kPhase) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].stub == 1u);
        GA2T_CHECK(stubs().seen[0].f12 == floatBitsOf(0.625f));
        GA2T_CHECK(stubs().seen[0].f20 == floatBitsOf(0.625f));
    }
    GA2T_CHECK(env.preserved());
}

void invalidResets(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    for (unsigned why = 0; why <
#if GA2_DISC_IS(EIGOU_1)
         4u
#else
         3u
#endif
         ; ++why) {
        baseWorld(env);
        constexpr uint32_t active = 0x00901000u;
        if (why == 0u) put32(kSelf + kActive, 0u);
        if (why == 1u) put32(active + kValid, 0u);
        if (why == 2u) put32(active + kHp, 0u);
#if GA2_DISC_IS(EIGOU_1)
        if (why == 3u) put32(active + 0x3ecu, 0u);
#endif
        put32(kSelf + kResetFlag, 0u);
        put32(kSelf + kResetA, 0x11111111u);
        put32(kSelf + kResetB, 0x22222222u);
        put32(kSelf + kResetC, 0x33333333u);
        put32(kSelf + kResetTail, 0x44444444u);
        put32(kSelf + kResetTail2, 0x55555555u);
        (void)invoke<&CUnitCrest_vfn_10>(env, guest, kEntry, gptr<void>(kSelf), 0.25f);
        GA2T_CHECK(get32(kSelf + kResetA) == 0u && get32(kSelf + kResetB) == 0u);
        GA2T_CHECK(get32(kSelf + kResetC) == 0u && get32(kSelf + kResetTail) == 0u);
        GA2T_CHECK(get32(kSelf + kResetTail2) == 0u);
        GA2T_CHECK(get32(kSelf + kActive) == kSelf);
        GA2T_CHECK(get32(kSelf + kTarget) == kSelf);
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(env.preserved());
    }
}
}

int runW440C01959()
{
    const auto previousEnvironment = ::ga2::g_env;
    const int before = ::ga2test::counters().failures;
    oneEntry(false);
    oneEntry(true);
    phaseTransition(false);
    phaseTransition(true);
    phaseZeroOutsideRange(false);
    phaseZeroOutsideRange(true);
    invalidResets(false);
    invalidResets(true);
    ::ga2::g_env = previousEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW440C01959);
}
GA2_END_DISC_NS
