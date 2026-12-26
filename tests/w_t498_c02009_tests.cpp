#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf = 0x00b00000u, kVtable = 0x00b02000u, kScene = 0x00b03000u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x00181a80u, kSceneSlot = 0x002e8fbcu;
constexpr uint32_t kActive = 0x330u, kState = 0x334u, kTarget = 0x340u, kPosition = 0x190u;
constexpr uint32_t kThreshold = 0x560u, kVirtualSlots[] = {0x60u, 0x48u, 0x50u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x00185990u, kSceneSlot = 0x002f7070u;
constexpr uint32_t kActive = 0x350u, kState = 0x354u, kTarget = 0x360u, kPosition = 0x190u;
constexpr uint32_t kThreshold = 0x608u, kVirtualSlots[] = {0x70u, 0x50u, 0x58u};
#else
constexpr uint32_t kEntry = 0x001825a0u, kSceneSlot = 0x002ea06cu;
constexpr uint32_t kActive = 0x330u, kState = 0x334u, kTarget = 0x340u, kPosition = 0x190u;
constexpr uint32_t kThreshold = 0x560u, kVirtualSlots[] = {0x60u, 0x48u, 0x50u};
#endif
constexpr float kDt = 1.25f;

void boot(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf), 0, 0x1000u);
    std::memset(mem(kVtable), 0, 0x100u);
    std::memset(mem(kScene), 0, 0x800u);
    put32(kSelf + 8u, kVtable);
    put32(kSceneSlot, kScene);
    stubs().reset();
}
void stackReturn(const Env &env, uint32_t entrySp)
{
    GA2T_CHECK(t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(get64(entrySp - 0x10u) == kReturn);
}
void inactive(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    boot(env);
    put32(kSelf + kActive, 0u);
    put32(kSelf + kState, 3u);
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    invoke<&CUnitOldCrest_vfn_4_C02009>(env, guest, kEntry, gptr<void>(kSelf), kDt);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(get32(kSelf + kState) == 3u);
    stackReturn(env, entrySp);
    GA2T_CHECK(env.preserved());
}
void virtualState(bool guest, uint32_t branch)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    boot(env);
    put32(kSelf + kActive, 1u);
    put32(kSelf + kState, 3u + branch);
    const uint32_t entry = kVtable + kVirtualSlots[branch];
    put16(entry, static_cast<uint16_t>(-0x20));
    put32(entry + 4u, stubAddress(0));
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    invoke<&CUnitOldCrest_vfn_4_C02009>(env, guest, kEntry, gptr<void>(kSelf), kDt);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u)
    {
        GA2T_CHECK(stubs().seen[0].a0 == kSelf - 0x20u);
        GA2T_CHECK(stubs().seen[0].f12 == floatBitsOf(kDt));
        const auto &call = stubs().seen[0];
        const bool bridge = call.ra == 0x10u;
        GA2T_CHECK(bridge || call.ra == kEntry + 0x8cu);
        GA2T_CHECK(call.sp + (bridge ? kCalloutGap : 0u) == entrySp - 0x10u);
        GA2T_CHECK((bridge ? call.frame[0] : get64(entrySp - 0x10u)) == kReturn);
    }
    stackReturn(env, entrySp);
    GA2T_CHECK(env.preserved());
}
void stateSix(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    boot(env);
    put32(kSelf + kActive, 1u);
    put32(kSelf + kState, 6u);
    put32(kSelf + kPosition, floatBitsOf(1.0f));
    put32(kScene + kThreshold, floatBitsOf(0.0f));
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    invoke<&CUnitOldCrest_vfn_4_C02009>(env, guest, kEntry, gptr<void>(kSelf), kDt);
    GA2T_CHECK(get32(kSelf + kState) == 6u);
    GA2T_CHECK(get32(kSelf + kTarget) == 0u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(get32(entrySp - 0x10u) == 0x3f000014u);
    GA2T_CHECK(get64(entrySp - 0x18u) == kReturn);
    GA2T_CHECK(env.preserved());
}
void stateSeven(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    boot(env);
    put32(kSelf + kActive, 1u);
    put32(kSelf + kState, 7u);
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    invoke<&CUnitOldCrest_vfn_4_C02009>(env, guest, kEntry, gptr<void>(kSelf), kDt);
    GA2T_CHECK(get32(kSelf + kState) == 0u);
    GA2T_CHECK(get32(kSelf + kState + 8u) == 0u);
    GA2T_CHECK(get32(kSelf + kActive) == 1u);
    GA2T_CHECK(get32(kSelf + kTarget) == kSelf);
    stackReturn(env, entrySp);
    GA2T_CHECK(env.preserved());
}
void defaultState(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    boot(env);
    put32(kSelf + kActive, 1u);
    put32(kSelf + kState, 8u);
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    invoke<&CUnitOldCrest_vfn_4_C02009>(env, guest, kEntry, gptr<void>(kSelf), kDt);
    GA2T_CHECK(get32(kSelf + kState) == 8u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(get32(entrySp - 0x10u) == 0x3f000014u);
    GA2T_CHECK(get64(entrySp - 0x18u) == kReturn);
    GA2T_CHECK(env.preserved());
}
}

int runW498C02009()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
    {
        inactive(guest);
        for (uint32_t branch = 0; branch < 3u; ++branch) virtualState(guest, branch);
        stateSix(guest);
        stateSeven(guest);
        defaultState(guest);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW498C02009);
}
GA2_END_DISC_NS
#endif
