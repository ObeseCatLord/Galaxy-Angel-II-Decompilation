#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry[]{0x13D260u, 0x13E4B0u, 0x13DE10u, 0x13E0C0u, 0x13F2E0u};
constexpr uint32_t self = 0x900000u, framework = 0x910000u, element = 0x920000u;
constexpr uint32_t windowVtable = 0x930000u, child = 0x940000u, childVtable = 0x950000u;
constexpr uint32_t keyTable = 0x960000u;
constexpr uint32_t frameworkGlobals[]{0x2D3BE4u, 0x2F01E4u, 0x2D56E4u, 0x2FE2E4u, 0x2F12A4u};
constexpr uint32_t sceneGlobals[]{0x2D3BE8u, 0x2F01E8u, 0x2D56E8u, 0x2FE2E8u, 0x2F12A8u};

void seedWindow()
{
    put32(self + 0x18u, windowVtable);
    put16(windowVtable + 0x20u, 0x10u);
    put32(windowVtable + 0x24u, stubAddress(0));
    put16(windowVtable + 0x18u, static_cast<uint16_t>(-4));
    put32(windowVtable + 0x1Cu, stubAddress(2));
    put32(framework + 0x24u, element);
    put32(element + 0x48u, keyTable);
    put32(element + 0x40u, 0u);
    for (uint32_t global : frameworkGlobals) put32(global, framework);
    put32(self + 0x08u, 0u);
    put32(self + 0x0Cu, 0u);
}
void seedChild(uint32_t index, uint32_t answer, uint32_t vtableOffset)
{
    put32(keyTable + index * 4u, answer);
    put32(element, child);
    put32(child, childVtable);
    put16(childVtable + vtableOffset, 0x14u);
    put32(childVtable + vtableOffset + 4u, stubAddress(1));
}
void invokeWindow(Env &env, bool guest)
{
    env.prepare();
    invoke<&C01032>(env, guest, entry[GA2_DISC], gptr<void>(self));
}

void key5Transition(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    stubs().results[0] = {1u}; // entry guard callback
    stubs().results[1] = {1u}; // key 5 child callback
    stubs().results[2] = {0u}; // second window callback

    seedWindow();
    seedChild(5u, 0x45u, 0x10u);
    invokeWindow(env, guest);

    GA2T_CHECK(get32(self + 0x0Cu) == 1u);
    GA2T_CHECK(get32(self + 0x08u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() >= 3u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u);
        GA2T_CHECK(stubs().seen[0].a0 == static_cast<uint64_t>(self + 0x10u));
        GA2T_CHECK(stubs().seen[1].stub == 1u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x45u);
        GA2T_CHECK(stubs().seen[2].stub == 2u);
        GA2T_CHECK(stubs().seen[2].a0 == static_cast<uint64_t>(self - 4u));
        GA2T_CHECK(stubs().seen[2].a1 == 0u);
    }
    GA2T_CHECK(!guest || env.preserved());
}

void key6NoName(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    stubs().results[0] = {1u};
    stubs().results[1] = {1u};
    stubs().results[2] = {0u};
    seedWindow();
    seedChild(6u, 0x56u, 0x10u);
    put32(self, 0u); // key 6 with no selected name takes the state-2 branch.
    invokeWindow(env, guest);
    GA2T_CHECK(get32(self + 0x0Cu) == 2u);
    GA2T_CHECK(get32(self + 0x08u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() >= 3u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[1].stub == 1u && stubs().seen[2].stub == 2u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x56u);
        GA2T_CHECK(stubs().seen[2].a0 == static_cast<uint64_t>(self - 4u) && stubs().seen[2].a1 == 0u);
    }
    GA2T_CHECK(!guest || env.preserved());
}

void key6NameMismatch(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    stubs().results[0] = {1u};
    stubs().results[1] = {1u};
    seedWindow();
    seedChild(6u, 0x66u, 0x10u);
    constexpr uint32_t scene = 0x970000u, sceneString = 0x980000u, currentName = 0x990000u, partObject = 0x9A0000u;
    constexpr uint32_t textOffsets[]{0x8B3Cu, 0x9D85u, 0x8B44u, 0xAE98u, 0x9D89u};
    put32(sceneGlobals[GA2_DISC], scene);
    put32(scene + 0x1Cu, sceneString);
    put32(sceneString + textOffsets[GA2_DISC], 0u);
    put32(currentName, 1u); // first compared byte differs, so C01570 returns one.
    put32(self, currentName);
    put32(self + 4u, partObject);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t partFlag = 0x1ECu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t partFlag = 0x24Cu;
#else
    constexpr uint32_t partFlag = 0x1E8u;
#endif
    put32(partObject + partFlag, 1u); // C01530 returns immediately after its guard.
    invokeWindow(env, guest);
    GA2T_CHECK(get32(self + 0x08u) == 1u);
    GA2T_CHECK(get32(self + 0x0Cu) == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() >= 2u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[1].stub == 1u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x66u);
    }
    GA2T_CHECK(!guest || env.preserved());
}

void childDirection(bool guest, uint32_t key, int32_t initial, int32_t expected)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    stubs().results[0] = {1u};
    stubs().results[1] = {1u};
    seedWindow();
    seedChild(key, 0x70u + key, 0x20u);
    put32(self + 0x3Cu, static_cast<uint32_t>(initial));
    invokeWindow(env, guest);
    GA2T_CHECK(get32(self + 0x3Cu) == static_cast<uint32_t>(expected));
    GA2T_CHECK(get32(self + 0x0Cu) == 0u && get32(self + 0x08u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() >= 2u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[1].stub == 1u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x70u + key);
    }
    GA2T_CHECK(!guest || env.preserved());
}

void key12Gate(bool guest, bool enabled)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    stubs().results[0] = {1u};
    stubs().results[1] = {1u};
    seedWindow();
    seedChild(12u, 0x4Cu, 0x10u);
    // Keep the CG part pointer opposite the gate to catch a read from +4.
    put32(self + 4u, enabled ? 0u : 0x9A0000u);
    put32(self + 0x10u, enabled ? 1u : 0u);
    put32(self + 0x14u, 0x1234u);
    invokeWindow(env, guest);
    GA2T_CHECK(get32(self + 0x14u) == (enabled ? 0xFFFFFFFFu : 0x1234u));
    GA2T_CHECK(stubs().seen.size() == (enabled ? 2u : 1u));
    if (enabled && stubs().seen.size() >= 2u)
        GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a1 == 0x4Cu);
    GA2T_CHECK(!guest || env.preserved());
}

}

int runW430C01032()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        key5Transition(guest);
        key12Gate(guest, false);
        key12Gate(guest, true);
        childDirection(guest, 4u, 0x7FFFFFFF, -2);
        key6NoName(guest);
        key6NameMismatch(guest);
        childDirection(guest, 3u, 2, 1);   // (2 + 2) % 3
        childDirection(guest, 4u, 2, 0);   // (2 + 1) % 3
        childDirection(guest, 3u, -4, -2); // signed remainder of -2 by 3
        childDirection(guest, 4u, -3, -2); // signed remainder of -2 by 3
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW430C01032);
}
GA2_END_DISC_NS
