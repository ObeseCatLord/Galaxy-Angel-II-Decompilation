// C03131: owner gate and positive delay, including a step crossing zero.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t task = 0x900000, owner = 0x910000;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry = 0x1d82a8;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry = 0x1dfb78;
#else
constexpr uint32_t entry = 0x1d8e40;
#endif
void delay414(bool guest, uint32_t active, float timer, float dt, float expected) {
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(task + 0x78, owner);
    put32(owner + 0x160, active);
    put32(task + 0xf8, floatBitsOf(timer));
    // If execution incorrectly continues, this field must not be cleared.
    put32(task + 0x124, 0x12345678);
    invoke<&C03131>(env, guest, entry, gptr<void>(task), dt);
    GA2T_CHECK(get32(task + 0xf8) == floatBitsOf(expected));
    GA2T_CHECK(get32(task + 0x124) == 0x12345678);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void launchWait414(bool guest, float timer, float dt, float expected) {
    constexpr uint32_t first = 0x920000, second = 0x930000;
    constexpr uint32_t firstState = 0x940000, secondState = 0x950000;
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(task + 0x78, owner); put32(owner + 0x160, 1);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner + 0x398, 1);
#else
    put32(owner + 0x378, 1);
#endif
    put32(task + 0x68, first); put32(first + 4, firstState);
    put32(task + 0x6c, second); put32(second + 4, secondState);
    put32(task + 0x100, 1); put32(task + 0xfc, floatBitsOf(timer));
    put32(task + 0x110, floatBitsOf(3.f));
    invoke<&C03131>(env, guest, entry, gptr<void>(task), dt);
    GA2T_CHECK(get32(task + 0xfc) == floatBitsOf(expected));
    GA2T_CHECK(get32(task + 0x100) == 1);
    GA2T_CHECK(get32(task + 0x110) == floatBitsOf(3.f));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void activeModel414(bool guest) {
    constexpr uint32_t mainModel = 0x920000, mainState = 0x930000;
    constexpr uint32_t first = 0x940000, firstState = 0x950000;
    constexpr uint32_t second = 0x960000, secondState = 0x970000;
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(task + 0x78, owner); put32(owner + 0x160, 1);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner + 0x398, 1);
#else
    put32(owner + 0x378, 1);
#endif
    put32(task + 0x70, mainModel); put32(mainModel + 4, mainState); put32(mainState, 1);
    put32(task + 0x68, first); put32(first + 4, firstState);
    put32(task + 0x6c, second); put32(second + 4, secondState);
    constexpr uint32_t info = 0x980000, matrix = 0x990000;
    put32(task + 0x84, info); put32(info + 8, matrix);
    for (unsigned i = 0; i < 16; ++i) put32(matrix + 4 * i, 0x40000000u + i);
    put32(task + 0xf4, 1); put32(task + 0x108, floatBitsOf(0.125f));
    put32(task + 0x110, floatBitsOf(3.f));
    invoke<&C03131>(env, guest, entry, gptr<void>(task), 0.25f);
    for (unsigned i = 0; i < 16; ++i) GA2T_CHECK(get32(mainModel + 0x10 + 4 * i) == 0x40000000u + i);
    GA2T_CHECK(get32(task + 0x108) == floatBitsOf(0.125f));
    GA2T_CHECK(get32(task + 0xf4) == 1);
    GA2T_CHECK(get32(task + 0x110) == floatBitsOf(3.f));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void launchRelease414(bool guest) {
    constexpr uint32_t model = 0x920000, modelState = 0x930000;
    constexpr uint32_t first = 0x940000, firstState = 0x950000;
    constexpr uint32_t second = 0x960000, secondState = 0x970000;
    constexpr uint32_t info = 0x980000, matrix = 0x990000;
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(task + 0x78, owner); put32(owner + 0x160, 1);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner + 0x398, 1);
#else
    put32(owner + 0x378, 1);
#endif
    put32(task + 0x70, model); put32(model + 4, modelState);
    put32(task + 0x68, first); put32(first + 4, firstState);
    put32(task + 0x6c, second); put32(second + 4, secondState);
    put32(task + 0x84, info); put32(info + 8, matrix);
    for (unsigned i = 0; i < 16; ++i) put32(matrix + 4 * i, 0x3f000000u + i);
    put32(task + 0x100, 1); put32(task + 0xfc, floatBitsOf(0.f));
    put32(task + 0xf4, 1); put32(task + 0x108, floatBitsOf(1.f));
    put32(modelState + 4, floatBitsOf(7.f));
    invoke<&C03131>(env, guest, entry, gptr<void>(task), 0.25f);
    for (unsigned i = 0; i < 16; ++i) GA2T_CHECK(get32(model + 0x10 + 4 * i) == 0x3f000000u + i);
    GA2T_CHECK(get32(modelState) == 1 && get32(modelState + 4) == floatBitsOf(0.f));
    GA2T_CHECK(get32(task + 0x100) == 0 && get32(task + 0xfc) == floatBitsOf(-0.25f));
    GA2T_CHECK(get32(task + 0x108) == floatBitsOf(1.f));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
uint64_t callbackS0 = 0, callbackS1 = 0, callbackS6 = 0;
void captureAnimation414(unsigned, R5900Context *ctx) {
    callbackS0 = get(*ctx, 16); callbackS1 = get(*ctx, 17); callbackS6 = get(*ctx, 22);
}
void ownerModel414(bool guest, bool notify) {
    constexpr uint32_t model = 0x920000, modelState = 0x930000, otherModel = 0x940000;
    constexpr uint32_t first = 0x950000, firstState = 0x960000;
    constexpr uint32_t second = 0x970000, secondState = 0x980000, info = 0x990000;
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(task + 0x78, owner); put32(owner + 0x160, 1);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner + 0x398, 1); constexpr uint32_t ownerMatrix = 0x870;
#else
    put32(owner + 0x378, 1); constexpr uint32_t ownerMatrix = 0x780;
#endif
    for (unsigned i = 0; i < 16; ++i) put32(owner + ownerMatrix + 4 * i, 0x40000000u + i);
    for (unsigned i = 0; i < 3; ++i) put32(owner + 0x190 + 4 * i, 0x40400000u + i);
    put32(task + 0x64, model); put32(model + 4, modelState);
    put32(task + 0x70, otherModel); put32(otherModel + 0x10, 0xabcdef01);
    put32(task + 0x68, first); put32(first + 4, firstState);
    put32(task + 0x6c, second); put32(second + 4, secondState);
    put32(task + 0x84, info); put32(task + 0x11c, 1); put32(task + 0x104, 1);
    if (notify) {
        constexpr uint32_t animator = 0x9a0000, table = 0x9b0000;
#if GA2_DISC_IS(EIGOU_1)
        put32(owner + 0x764, animator); put32(owner + 0x760, 0xffffffffu);
#else
        put32(owner + 0x684, animator); put32(owner + 0x680, 0xffffffffu);
#endif
        put32(info + 4, 0x23f0);
        vtableSlot(animator, table, 0x28, -8, stubAddress(0));
        stubs().effect = &captureAnimation414;
    }
    put32(task + 0x100, 1); put32(task + 0xfc, floatBitsOf(1.f));
    invoke<&C03131>(env, guest, entry, gptr<void>(task), 0.25f);
    for (unsigned i = 0; i < 12; ++i) GA2T_CHECK(get32(model + 0x10 + 4 * i) == 0x40000000u + i);
    for (unsigned i = 0; i < 3; ++i) GA2T_CHECK(get32(model + 0x40 + 4 * i) == 0x40400000u + i);
    GA2T_CHECK(get32(model + 0x4c) == 0x4000000fu);
    GA2T_CHECK(get32(otherModel + 0x10) == 0xabcdef01);
    GA2T_CHECK(get32(task + 0x104) == 0 && get32(task + 0xfc) == floatBitsOf(0.75f));
    GA2T_CHECK(stubs().seen.size() == (notify ? 1u : 0u));
    if (notify && stubs().seen.size() == 1) {
        GA2T_CHECK(stubs().seen[0].a0 == 0x99fff8 && stubs().seen[0].a1 == 4);
        GA2T_CHECK(stubs().seen[0].a2 == 0x9a0000);
        GA2T_CHECK(stubs().seen[0].f21 == floatBitsOf(0.25f));
        GA2T_CHECK(callbackS0 == 1 && callbackS1 == task + 0x60 && callbackS6 == task);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW414C03131() {
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        delay414(guest, 0, 0.5f, 0.25f, 0.5f);
        delay414(guest, 1, 0.5f, 0.25f, 0.25f);
        delay414(guest, 1, 0.125f, 0.25f, -0.125f);
        launchWait414(guest, 0.5f, 0.25f, 0.25f);
        launchWait414(guest, 0.125f, 0.25f, -0.125f);
        activeModel414(guest);
        launchRelease414(guest);
        ownerModel414(guest, false);
        ownerModel414(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW414C03131);
}
#endif
GA2_END_DISC_NS
