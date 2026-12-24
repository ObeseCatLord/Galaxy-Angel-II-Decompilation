// C02244: synthetic owner, model, effect and handle-table worlds for all discs
// that contain this routine. These cases exercise the original through the same
// guest entry as the native replacement; no game assets are needed.
#include "ga2gen.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t203.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t self = 0x900000u, owner = 0x910000u, model = 0x920000u;
constexpr uint32_t effect = 0x930000u, animation = 0x940000u, visual = 0x950000u;
constexpr uint32_t motions = 0x960000u, motion = 0x970000u, objects = 0x980000u;
constexpr uint32_t target = 0x990000u, object = 0x9a0000u, clump = 0x9b0000u, frameNode = 0x9c0000u;
constexpr uint32_t handleTable = 0x9d0000u, slots = 0x9e0000u, generations = 0x9e1000u;
constexpr uint32_t queueNode = 0x9f0000u, queueObject = 0xa00000u, queueVtable = 0xa10000u;
constexpr uint32_t noHandle = 0x76543210u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t modelSlots = 0xb64u, stateOffset = 0xb90u, liveOffset = 0x3ecu, matrixOffset = 0x870u, targetOffset = 0x360u;
#else
constexpr uint32_t modelSlots = 0xa64u, stateOffset = 0xa90u, liveOffset = 0x3bcu, matrixOffset = 0x780u, targetOffset = 0x340u;
#endif

void identity(uint32_t address)
{
    for (uint32_t i = 0; i != 4; ++i)
        put32(address + i * 0x14u, 0x3f800000u);
}

void world(Env &env, uint32_t state, bool running, bool live)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    const uint32_t sinCoefficients[] = {0x362e9c14u, 0xb94fb21fu, 0x3c08873eu, 0xbe2aaaa4u};
    for (uint32_t i = 0; i != 4; ++i)
        put32(kData_Vu0SinCoefs + 4u * i, sinCoefficients[i]);
    put32(kData_Word_ShotPair_t203, noHandle);
    put32(kData_PlugInTable_7fb788 - 4u, 0u);
    put32(self + 0x70u, owner);
    put32(self + 0xe0u, 2u); // select the third model, not slot zero
    put32(owner + modelSlots + 8u, model);
    put32(owner + targetOffset, target);
    put32(owner + stateOffset, state);
    put32(owner + liveOffset, live ? 1u : 0u);
    put32(owner + 0x160u, running ? 1u : 0u);
    identity(owner + matrixOffset);
    const float position[] = {3.f, 4.f, 5.f, 1.f};
    for (uint32_t i = 0; i != 4; ++i)
        put32(owner + 0x190u + 4u * i, floatBitsOf(position[i]));
    put32(self + 0x90u, floatBitsOf(0.5f));
    put32(self + 0x94u, 0u);
    put32(self + 0x98u, 0u);
    put32(self + 0x110u, 1u); // existing effect; no asset allocation
    put32(self + 0x64u, effect);
    put32(effect + 4u, animation);
    put32(effect + 8u, 0u);
    put32(animation, 0u);
    put32(self + 0x114u, visual);
    put32(visual + 0x248u, floatBitsOf(1.f));
    put32(visual + 0x24cu, 0xdeadbeefu);
    put32(visual + 0x250u, 0xdeadbeefu);
    put32(self + 0x68u, state == 0u || state == 3u ? noHandle : 0x12345678u);
    put32(self + 0x6cu, 0x13572468u);
    // A real motion entry and one-node clump make the forwarded dt observable.
    put32(model + 0x44u, motions);
    put32(motions, motion);
    put32(model + 0x24u, objects);
    put32(objects, object);
    put32(object + 4u, clump);
    put32(clump + 0xcu, frameNode);
    identity(model + 0x90u);
    identity(frameNode + 0x30u);
    put32(model + 0xdcu, 1u);
    put32(model + 0x104u, floatBitsOf(1.f));
    put32(motion + 0xcu, floatBitsOf(2.f));
    put32(motion + 0x14u, floatBitsOf(10.f));
    // If the owner is inactive C00090 resolves self's handle and queues its node.
    put32(kData_Word_C00090_HandleTable_t131, handleTable);
    put32(handleTable + 4u, slots);
    put32(handleTable + 8u, slots + 8u);
    put32(handleTable + 0x14u, generations);
    put32(slots, queueNode);
    put32(slots + 4u, queueObject);
    put32(generations, 0x40u);
    put32(generations + 4u, 0x41u);
    put32(self + 0x30u, 0x00400000u);
    put32(queueNode + 0x30u, 0x00410001u);
    put32(queueObject + 8u, queueVtable);
    put16(queueVtable + 0x18u, 0x20u);
    put32(queueVtable + 0x1cu, stubAddress(0));
}

void commonChecks(Env &env, bool guest, bool running, bool live)
{
    GA2T_CHECK(get32(self + 0x88u) == floatBitsOf(15.f));
    for (uint32_t i = 0; i != 4; ++i)
        GA2T_CHECK(get32(effect + 0x40u + 4u * i) == get32(model + 0xc0u + 4u * i));
    GA2T_CHECK(get32(model + 0x104u) == floatBitsOf(running ? 1.5f : 1.f));
    GA2T_CHECK(get32(queueObject + 0x3cu) == (live ? 0u : 2u));
    GA2T_CHECK(stubs().seen.size() == (live ? 0u : 1u));
    if (!live && stubs().seen.size() == 1u)
        GA2T_CHECK(stubs().seen[0].a0 == queueObject + 0x20u);
    GA2T_CHECK(!guest || env.preserved());
}

void activeOrbit(bool guest, bool running, bool live)
{
    Env env; GA2T_CHECK(env.ok); if (!env.ok) return;
    world(env, 0u, running, live);
    put32(self + 0x120u, floatBitsOf(2.f));
    put32(self + 0x124u, floatBitsOf(1.f));
    put32(self + 0x128u, floatBitsOf(4.f));
    invoke<&C02244>(env, guest, kAddr_C02244, gptr<void>(self), 0.25f);
    const float expected[] = {3.f, 4.f, 20.f, 1.f};
    for (uint32_t i = 0; i != 4; ++i) {
        GA2T_CHECK(get32(model + 0xc0u + 4u * i) == floatBitsOf(expected[i]));
        GA2T_CHECK(get32(self + 0xf0u + 4u * i) == get32(owner + 0x190u + 4u * i));
    }
    for (uint32_t i = 0; i != 16; ++i)
        GA2T_CHECK(get32(self + 0xa0u + 4u * i) == (i % 5u == 0u ? floatBitsOf(1.f) : 0u));
    GA2T_CHECK(get32(self + 0x118u) == 0x3f490fdau);
    GA2T_CHECK(get32(self + 0x94u) == floatBitsOf(0.5f));
    GA2T_CHECK(get32(self + 0x98u) == 0x417fae14u);
    GA2T_CHECK(get32(self + 0xe4u) == 0u);
    GA2T_CHECK(get32(visual + 0x248u) == floatBitsOf(0.875f));
    GA2T_CHECK(get32(visual + 0x24cu) == floatBitsOf(-1.f));
    GA2T_CHECK(get32(visual + 0x250u) == 0u);
    GA2T_CHECK(get32(owner + stateOffset) == 0u);
    commonChecks(env, guest, running, live);
}

// State 1 waits for the shot handle; a stale generation completes this
// owner's last pending shot and advances the owner to state 2.
void awaitingShot(bool guest, bool stale, bool last)
{
    Env env; GA2T_CHECK(env.ok); if (!env.ok) return;
    world(env, 1u, true, true);
    put32(self + 0x6cu, stale ? 0x00420000u : 0x00400000u);
    put32(owner + stateOffset + 4u, 2u);
    put32(owner + stateOffset + 8u, last ? 1u : 0u);
    invoke<&C02244>(env, guest, kAddr_C02244, gptr<void>(self), 0.25f);
    GA2T_CHECK(get32(self + 0x6cu) == (stale ? noHandle : 0x00400000u));
    GA2T_CHECK(get32(owner + stateOffset) == (stale && last ? 2u : 1u));
    GA2T_CHECK(get32(owner + stateOffset + 8u) == (last ? 1u : 0u) + (stale ? 1u : 0u));
    GA2T_CHECK(get32(self + 0x118u) == 0x3f490fdau);
    GA2T_CHECK(get32(visual + 0x248u) == floatBitsOf(1.f));
    GA2T_CHECK(get32(visual + 0x24cu) == floatBitsOf(1.f));
    GA2T_CHECK(get32(visual + 0x250u) == floatBitsOf(1.f));
    commonChecks(env, guest, true, true);
}

void activeFade(bool guest, bool clamp)
{
    Env env; GA2T_CHECK(env.ok); if (!env.ok) return;
    world(env, 3u, true, true);
    const float saved[] = {7.f, -2.f, 11.f, 1.f};
    for (uint32_t i = 0; i != 4; ++i)
        put32(self + 0x100u + 4u * i, floatBitsOf(saved[i]));
    put32(visual + 0x248u, floatBitsOf(clamp ? 0.0625f : 1.f));
    invoke<&C02244>(env, guest, kAddr_C02244, gptr<void>(self), 0.25f);
    for (uint32_t i = 0; i != 4; ++i)
        GA2T_CHECK(get32(model + 0xc0u + 4u * i) == floatBitsOf(saved[i]));
    GA2T_CHECK(get32(self + 0x94u) == floatBitsOf(0.5f));
    GA2T_CHECK(get32(self + 0x98u) == 0x417fae14u);
    GA2T_CHECK(get32(self + 0xe4u) == floatBitsOf(1.f));
    GA2T_CHECK(get32(self + 0x6cu) == noHandle);
    GA2T_CHECK(get32(visual + 0x248u) == floatBitsOf(clamp ? 0.f : 0.875f));
    GA2T_CHECK(get32(visual + 0x24cu) == floatBitsOf(-1.f));
    GA2T_CHECK(get32(visual + 0x250u) == 0u);
    GA2T_CHECK(get32(owner + stateOffset) == 3u);
    commonChecks(env, guest, true, true);
}

void outsideStateTable(bool guest, uint32_t state)
{
    Env env; GA2T_CHECK(env.ok); if (!env.ok) return;
    world(env, state, false, true);
    const float previous[] = {6.f, 7.f, 8.f, 1.f};
    for (uint32_t i = 0; i != 4; ++i)
        put32(model + 0xc0u + 4u * i, floatBitsOf(previous[i]));
    invoke<&C02244>(env, guest, kAddr_C02244, gptr<void>(self), 0.25f);
    for (uint32_t i = 0; i != 4; ++i)
        GA2T_CHECK(get32(model + 0xc0u + 4u * i) == floatBitsOf(previous[i]));
    GA2T_CHECK(get32(self + 0x94u) == 0u && get32(self + 0x98u) == 0u);
    GA2T_CHECK(get32(self + 0x6cu) == 0x13572468u);
    GA2T_CHECK(get32(self + 0x68u) == 0x12345678u);
    GA2T_CHECK(get32(owner + stateOffset) == state);
    GA2T_CHECK(get32(visual + 0x248u) == floatBitsOf(1.f));
    GA2T_CHECK(get32(visual + 0x24cu) == floatBitsOf(1.f));
    GA2T_CHECK(get32(visual + 0x250u) == floatBitsOf(1.f));
    commonChecks(env, guest, false, true);
}
}
#endif
int runW403Shot()
{
    const int before = ::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for (bool guest : {false, true}) {
        activeOrbit(guest, true, true);
        activeOrbit(guest, false, true);
        activeOrbit(guest, true, false);
        awaitingShot(guest, false, false);
        awaitingShot(guest, true, false);
        awaitingShot(guest, true, true);
        activeFade(guest, false);
        activeFade(guest, true);
        outsideStateTable(guest, 5u);
        outsideStateTable(guest, 0xffffffffu);
    }
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW403Shot);
}
GA2_END_DISC_NS
