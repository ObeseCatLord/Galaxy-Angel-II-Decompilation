#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/vu0.h"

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
constexpr uint32_t kGame = 0x00901000u;
constexpr uint32_t kSlotObject = 0x00902000u;
constexpr uint32_t kGameSlot68[]{0x002cca6cu, 0x002ce58cu};
constexpr uint32_t kModeFlag68[]{0x002ccfccu, 0x002ceaecu};
constexpr unsigned kDisc68 = GA2_DISC_IS(ZETTAI) ? 0u : 1u;

void prepareWorld(Env &env)
{
    clearArena();
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(kGameSlot68[kDisc68], kGame);
    put32(kGame + 0x544u, 3u);
    put32(kGame + 0x5f8u, 1u);
    put32(kGame + 0x448u, 1u);
    put32(kModeFlag68[kDisc68], 0u);
}

void resetInvalidUnit(bool guest, uint32_t mode)
{
    Env env;
    if (!env.ok)
        return;
    prepareWorld(env);
    // Both mismatched mode and mode 3 with a clear flag select +0x2fc; null unit and null +0x338 take reset.
    put32(kSelf + 0x168u, mode);
    put32(kSelf + 0x2fcu, 0u);
    put32(kSelf + 0x338u, 0u);
    put32(kSelf + 0x2f4u, 0x11111111u);
    put32(kSelf + 0x2f8u, 0x22222222u);
    put32(kSelf + 0x5ecu, 0x33333333u);
    put32(kSelf + 0x1fcu, 0x44444444u);
    put32(kSelf + 0x1f4u, 0u);

    (void)invoke<&CUnitCrest_vfn_9>(env, guest, kAddr_CUnitCrest_vfn_9,
        gptr<void>(kSelf), 0x76543210u, 0.375f);
    GA2T_CHECK(get32(kSelf + 0x2f4u) == 0u);
    GA2T_CHECK(get32(kSelf + 0x2f8u) == 0u);
    GA2T_CHECK(get32(kSelf + 0x5ecu) == 0u);
    GA2T_CHECK(get32(kSelf + 0x2fcu) == kSelf);
    GA2T_CHECK(get32(kSelf + 0x1fcu) == 0u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}
void linkedUnit(bool guest, uint32_t mode, bool matchingStates)
{
    Env env;
    if (!env.ok)
        return;
    prepareWorld(env);
    constexpr uint32_t unit = 0x00903000u;
    put32(kSelf + 0x168u, mode);
    put32(kSelf + 0x2fcu, unit);
    put32(kSelf + 0x2f4u, 7u);
    put32(kSelf + 0x2f8u, 2u);
    put32(kSelf + 0x1e4u, 5u);
    put32(kSelf + 0x1e8u, matchingStates ? 5u : 6u);
    put32(kSelf + 0x180u, floatBitsOf(3.0f));
    put32(unit + 0x184u, floatBitsOf(4.0f));
    put32(unit + 0x364u, 1u);
    put32(unit + 0x1d0u, 1u);
    put32(unit + 0x168u, 10u);
    put32(unit + 0x680u, floatBitsOf(1.0f));
    put32(unit + 0x7f0u, floatBitsOf(2.0f));
    // Distance 5 minus radius 2 stays above the animation threshold.
    put32(kSelf + 0x34cu, floatBitsOf(2.5f));
    (void)invoke<&CUnitCrest_vfn_9>(env, guest, kAddr_CUnitCrest_vfn_9,
        gptr<void>(kSelf), 0x76543210u, 0.375f);
    GA2T_CHECK(::ga2::vu0::q() == 5.0f);
    GA2T_CHECK(get32(kSelf + 0x970u) == 0u);
    GA2T_CHECK(get32(kSelf + 0x2fcu) == unit);
    GA2T_CHECK(get32(kSelf + 0x2f4u) == ((!matchingStates && mode == 3u) ? 0u : 2u));
    GA2T_CHECK(get32(kSelf + 0x2f8u) == (matchingStates ? 2u : 0u));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}

void adjustedCallback(bool guest, uint32_t mode, uint32_t flag)
{
    Env env;
    if (!env.ok)
        return;
    prepareWorld(env);
    put32(kGame + 0x544u, mode);
    put32(kModeFlag68[kDisc68], flag);
    put32(kSelf + 0x168u, mode);
    put32(kSelf + 0x338u, 0u);
    put32(kSelf + 0x08u, kSlotObject);
    put16(kSlotObject + 0x40u, static_cast<uint16_t>(-0x20));
    put32(kSlotObject + 0x44u, stubAddress(0));
    put32(kSelf + 0x2f4u, 0u);
    put32(kSelf + 0x5ecu, 0u);

    constexpr uint32_t kDt = 0x3ec00000u; // 0.375f
    (void)invoke<&CUnitCrest_vfn_9>(env, guest, kAddr_CUnitCrest_vfn_9,
        gptr<void>(kSelf), 0x76543210u, floatOf(kDt));
    GA2T_CHECK(get32(kSelf + 0x2f4u) == 2u);
    GA2T_CHECK(get32(kSelf + 0x5ecu) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u)
    {
        GA2T_CHECK(stubs().seen[0].a0 == static_cast<uint32_t>(kSelf - 0x20u));
        GA2T_CHECK(stubs().seen[0].a1 == 0x76543210u);
        GA2T_CHECK(stubs().seen[0].f12 == kDt);
    }
    GA2T_CHECK(env.preserved());
}

}

int runWT426C06857()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        resetInvalidUnit(guest, 7u);
        resetInvalidUnit(guest, 3u);
        linkedUnit(guest, 3u, true);
        linkedUnit(guest, 3u, false);
        linkedUnit(guest, 2u, false);
        adjustedCallback(guest, 3u, 1u);
        adjustedCallback(guest, 2u, 0u);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runWT426C06857);
}
#endif
GA2_END_DISC_NS
