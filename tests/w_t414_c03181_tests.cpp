// C03181: owner gate, shared-effect wait, animation transitions and owner release.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t task = 0x900000, owner = 0x910000, params = 0x920000;
constexpr uint32_t handles = 0x930000, slots = 0x940000, generations = 0x950000, node = 0x960000;
constexpr uint32_t first = 0x970000, firstState = 0x980000, second = 0x990000, secondState = 0x9a0000;
constexpr uint32_t entry = 0x1e7df8, handleTable = 0x2e0a40;
void seed414(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(task + 0x64, params); put32(task + 0x90, owner);
    put32(owner + 0x160, 1); put32(owner + 0x398, 1);
    put32(handleTable, handles); put32(handles + 4, slots); put32(handles + 8, slots + 8);
    put32(handles + 0x14, generations); put32(generations + 4, 1); put32(slots + 4, node);
    put32(task + 0xc0, 0x10001); put32(task + 0x30, 0);
    put32(task + 0x68, first); put32(first + 4, firstState);
    put32(task + 0x6c, second); put32(second + 4, secondState);
    put32(task + 0x88, floatBitsOf(1.f)); put32(task + 0xa0, 2);
}
void ownerGate414(bool guest) {
    Env env; if (!env.ok) return; seed414(env);
    put32(owner + 0x160, 0); put32(task + 0x110, 7);
    invoke<&C03181>(env, guest, entry, gptr<void>(task), 0.25f);
    GA2T_CHECK(get32(task + 0x110) == 7 && get32(task + 0x88) == floatBitsOf(1.f));
    GA2T_CHECK(get32(owner + 0x398) == 1 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void wait414(bool guest, uint32_t state) {
    Env env; if (!env.ok) return; seed414(env);
    put32(task + 0xa0, state); put32(task + 0xa4, floatBitsOf(2.f));
    put32(firstState + 4, floatBitsOf(8.f)); put32(secondState + 4, floatBitsOf(9.f));
    invoke<&C03181>(env, guest, entry, gptr<void>(task), 0.25f);
    GA2T_CHECK(get32(task + 0x88) == floatBitsOf(1.f));
    GA2T_CHECK(get32(task + 0xc0) == 0x10001 && get32(owner + 0x398) == 1);
    if (state == 0) {
        GA2T_CHECK(get32(task + 0xa0) == 0 && get32(task + 0xa4) == floatBitsOf(0.f));
        GA2T_CHECK(get32(firstState) == 1 && get32(firstState + 4) == floatBitsOf(0.f));
        GA2T_CHECK(get32(secondState + 4) == floatBitsOf(2.25f));
    } else if (state == 1) {
        GA2T_CHECK(get32(task + 0xa0) == 2);
        GA2T_CHECK(get32(secondState) == 1 && get32(secondState + 4) == floatBitsOf(0.f));
    } else {
        GA2T_CHECK(get32(task + 0xa0) == 2 && get32(task + 0xa4) == floatBitsOf(2.f));
    }
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
void expiredBeam414(bool guest) {
    Env env; if (!env.ok) return; seed414(env);
    put32(task + 0xc0, 0); put32(0x517c78, 0xffffffffu);
    put32(task + 0xc4, 0x11111111); put32(task + 0xc8, 0x22222222);
    put32(params + 0x24, floatBitsOf(8.f)); put32(task + 0x88, floatBitsOf(0.125f));
    invoke<&C03181>(env, guest, entry, gptr<void>(task), 0.25f);
    GA2T_CHECK(get32(task + 0x88) == floatBitsOf(-0.125f));
    GA2T_CHECK(get32(task + 0x8c) == floatBitsOf(0.f) && get32(task + 0x9c) == 1);
    GA2T_CHECK(get32(task + 0xc4) == 0x11111111 && get32(task + 0xc8) == 0x22222222);
    GA2T_CHECK(get32(owner + 0x398) == 0 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void release414(bool guest) {
    Env env; if (!env.ok) return; seed414(env);
    put32(task + 0x88, floatBitsOf(-0.25f));
    invoke<&C03181>(env, guest, entry, gptr<void>(task), 0.25f);
    GA2T_CHECK(get32(owner + 0x398) == 0 && get32(task + 0xa0) == 2);
    GA2T_CHECK(get32(task + 0x88) == floatBitsOf(-0.25f));
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
}
int runW414C03181() {
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        ownerGate414(guest); wait414(guest, 0); wait414(guest, 1); wait414(guest, 2); expiredBeam414(guest); release414(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW414C03181);
}
#endif
GA2_END_DISC_NS
