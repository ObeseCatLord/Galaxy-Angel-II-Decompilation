#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry443[] = {0x0014f4a8u, 0x00152fc0u, 0x0014fd10u, 0x001549a0u, 0x00153bd8u};
constexpr uint32_t frameworkSlots443[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t managerSlots443[] = {0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};
constexpr uint32_t sceneSlots443[] = {0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t self443 = 0x00900000u, state443 = 0x00910000u, cgHead443 = 0x00911000u;
constexpr uint32_t framework443 = 0x00912000u, scene443 = 0x00913000u, sceneChild443 = 0x00914000u;
constexpr uint32_t managerRoot443 = 0x00915000u, managerObject443 = 0x00916000u, vtable443 = 0x00917000u;
constexpr uint32_t sceneDataOffset443[] = {0x5c54u, 0x7324u, 0x5c5cu, 0x769cu, 0x7328u};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t frameSize443 = 0x40u, savedRaOffset443 = 0x30u, savedRaIndex443 = 6u;
constexpr uint32_t branchOffset443 = 0x134u, selectorOffset443 = 0x13cu, sideOffset443 = 0x138u;
constexpr uint32_t timerOffset443 = 0x10cu, ratioOffset443 = 0x144u;
#else
constexpr uint32_t frameSize443 = 0x30u, savedRaOffset443 = 0x28u, savedRaIndex443 = 5u;
constexpr uint32_t timerOffset443 = GA2_FAMILY_IS(A) ? 0x90u : 0xd8u;
constexpr uint32_t ratioOffset443 = GA2_FAMILY_IS(A) ? 0xbcu : 0x10cu;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t branchOffset443 = 0xb0u, selectorOffset443 = 0xb0u, sideOffset443 = 0xb4u;
constexpr int32_t zeroIndex443 = 0x14;
#else
constexpr uint32_t branchOffset443 = 0x100u, selectorOffset443 = 0x100u, sideOffset443 = 0x104u;
constexpr int32_t zeroIndex443 = 0x18;
#endif
#endif
constexpr uint32_t callbackReturn443[] = {0x0014f518u, 0x00153030u, 0x0014fd80u, 0x00154aecu, 0x00153c48u};

void seedBase443()
{
    clearArena();
    put32(self443 + 8u, state443);
    put32(state443, 0u);
    put32(state443 + 4u, cgHead443);
    put32(cgHead443, cgHead443); // empty circular CG list for the real C01321 update
    put32(frameworkSlots443[GA2_DISC], framework443);
    put32(framework443 + 0x24u, framework443 + 0x100u);
}

void seedCallback443(int16_t adjust)
{
    put32(managerSlots443[GA2_DISC], managerRoot443);
    put32(managerRoot443, managerObject443);
    put32(managerObject443 + 0x34u, vtable443);
    put16(vtable443 + 0x10u, static_cast<uint16_t>(adjust));
    put32(vtable443 + 0x14u, stubAddress(0));
}

void doneGate443(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seedBase443();
    constexpr float dt = 0.125f;
    const float initial = 0.1f;
    const float duration = ::ga2::floatFromBits(0x3eaaaaaau);
    const float elapsed = initial + dt;
    const float ratio = ::ga2::fdivS(duration - elapsed, duration);
    put32(state443, 7u);
    put32(state443 + timerOffset443, floatBitsOf(initial));
    invoke<&CScene_Result_vfn_2>(env, guest, entry443[GA2_DISC], gptr<void>(self443), dt);
    GA2T_CHECK(get32(state443) == 7u);
    GA2T_CHECK(get32(state443 + timerOffset443) == floatBitsOf(elapsed));
    GA2T_CHECK(get32(state443 + ratioOffset443) == floatBitsOf(ratio));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(floatBitsOf(env.ctx.f[21]) == floatBitsOf(floatOf(0x3f000015u)));
    GA2T_CHECK(get64(kStack - frameSize443 + savedRaOffset443) == kReturn);
}

void negativeCallback443(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seedBase443();
    seedCallback443(-8);
#if GA2_DISC_IS(EIGOU_1)
    put32(state443 + branchOffset443, 0xffffffffu);
    put32(state443 + selectorOffset443, 0x76543210u);
    put32(state443 + sideOffset443, 0x12345678u);
#else
    put32(state443 + branchOffset443, 0xffffffffu);
    put32(state443 + sideOffset443, 0x12345678u);
#endif
    invoke<&CScene_Result_vfn_2>(env, guest, entry443[GA2_DISC], gptr<void>(self443), 0.375f);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        const auto &call = stubs().seen[0];
        GA2T_CHECK(call.stub == 0u);
        GA2T_CHECK(call.a0 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(managerObject443 - 8u))));
        GA2T_CHECK(call.a1 == 10u && call.a2 == 2u);
        const bool bridge = call.ra == 0x10u;
        GA2T_CHECK(call.sp == kStack - frameSize443 - (bridge ? kCalloutGap : 0u));
        GA2T_CHECK(call.frame[savedRaIndex443 - (bridge ? 0u : 2u)] == kReturn);
    }
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(state443 + 4u) == cgHead443 && get32(cgHead443) == cgHead443);
    GA2T_CHECK(get32(state443 + 8u) == 0u);
}

void sceneDispatch443(bool guest, uint32_t selector, int32_t expectedKey)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seedBase443();
    seedCallback443(4);
    put32(state443 + branchOffset443, 0u);
#if GA2_DISC_IS(EIGOU_1)
    put32(state443 + selectorOffset443, selector);
    put32(state443 + sideOffset443, 0x13579bdfu);
#else
    put32(state443 + selectorOffset443, selector);
    put32(state443 + sideOffset443, 0x13579bdfu);
#endif
    put32(sceneSlots443[GA2_DISC], scene443);
    put32(scene443 + 0x1cu, sceneChild443);
    invoke<&CScene_Result_vfn_2>(env, guest, entry443[GA2_DISC], gptr<void>(self443), 0.25f);
    const uint32_t words = sceneChild443 + sceneDataOffset443[GA2_DISC];
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t count = 5u;
    constexpr uint32_t zeroIndex = 0x14u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t count = 6u;
    constexpr uint32_t zeroIndex = 0x18u;
#else
    constexpr uint32_t count = 6u;
    constexpr uint32_t zeroIndex = 0x18u;
#endif
    for (uint32_t i = 0; i < count; ++i)
        GA2T_CHECK(get32(words + 4u * i) == 0x13579bdfu);
    GA2T_CHECK(get32(words + zeroIndex * 4u) == 0u);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(words + 0x31u * 4u) == selector);
    GA2T_CHECK(get32(sceneChild443 + 0xaea8u) == 0u);
#else
    const uint32_t valueOffset = GA2_DISC_IS(ZETTAI) ? 0x8b48u : GA2_DISC_IS(MUGEN_2) ? 0x8b50u :
                                 GA2_DISC_IS(MUGEN_1) ? 0x9d94u : 0x9d98u;
    GA2T_CHECK(get32(sceneChild443 + valueOffset) == selector);
#endif
    GA2T_CHECK(get32(sceneSlots443[GA2_DISC]) == scene443);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        GA2T_CHECK(stubs().seen[0].a0 == managerObject443 + 4u);
        GA2T_CHECK(stubs().seen[0].a1 == static_cast<uint64_t>(expectedKey));
        GA2T_CHECK(stubs().seen[0].a2 == 0u);
        const bool bridge = stubs().seen[0].ra == 0x10u;
        GA2T_CHECK(stubs().seen[0].sp == kStack - frameSize443 - (bridge ? kCalloutGap : 0u));
        GA2T_CHECK(stubs().seen[0].frame[savedRaIndex443 - (bridge ? 0u : 2u)] == kReturn);
    }
    GA2T_CHECK(env.preserved());
}
}

int runW443C01324()
{
    const int before = ::ga2test::counters().failures;
    doneGate443(false);
    doneGate443(true);
    negativeCallback443(false);
    negativeCallback443(true);
#if GA2_DISC_IS(EIGOU_1)
    sceneDispatch443(false, 1u, 4);
    sceneDispatch443(true, 1u, 4);
    sceneDispatch443(false, 3u, 0x0b);
    sceneDispatch443(true, 3u, 0x0b);
#else
    sceneDispatch443(false, 0x2468u, 4);
    sceneDispatch443(true, 0x2468u, 4);
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW443C01324);
}
GA2_END_DISC_NS
