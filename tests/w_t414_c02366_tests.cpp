// C02366: launch delay and the non-launch state countdown on all three discs.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t131.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t task = 0x900000, owner = 0x910000, matrix = 0x920000, parameters = 0x930000;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry = 0x19ea10;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry = 0x1a3ed0;
#else
constexpr uint32_t entry = 0x19f598;
#endif
void seed414(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(task + 0x64, parameters); put32(task + 0x80, 0);
    put32(task + 0x84, owner); put32(task + 0x8c, matrix);
    put32(owner + 0x8c, 1);
}
void waiting414(bool guest, float timer, float dt, float expected) {
    Env env; if (!env.ok) return; seed414(env);
    put32(task + 0x94, 0); put32(task + 0x88, floatBitsOf(timer));
    put32(task + 0xa0, 0x12345678);
    for (unsigned i = 0; i < 3; ++i) put32(matrix + 0x30 + 4 * i, 0x3f000000u + i);
    invoke<&C02366>(env, guest, entry, gptr<void>(task), dt);
    for (unsigned i = 0; i < 3; ++i) GA2T_CHECK(get32(task + 0x68 + 4 * i) == 0x3f000000u + i);
    GA2T_CHECK(get32(task + 0x88) == floatBitsOf(expected));
    GA2T_CHECK(get32(task + 0x90) == 0 && get32(task + 0x94) == 0 && get32(task + 0xa0) == 0);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
void deadOwner414(bool guest) {
    constexpr uint32_t handles = 0x940000;
    Env env; if (!env.ok) return; seed414(env);
    put32(kData_Word_C00090_HandleTable_t131, handles);
    put32(task + 0x30, 0); put32(owner + 0x8c, 0xffffffffu);
    put32(task + 0x94, 0); put32(task + 0x88, floatBitsOf(0.5f));
    for (unsigned i = 0; i < 3; ++i) put32(matrix + 0x30 + 4 * i, 0x3f800000u + i);
    invoke<&C02366>(env, guest, entry, gptr<void>(task), 0.25f);
    for (unsigned i = 0; i < 3; ++i) GA2T_CHECK(get32(task + 0x68 + 4 * i) == 0x3f800000u + i);
    GA2T_CHECK(get32(task + 0x88) == floatBitsOf(0.5f) && get32(task + 0x94) == 0);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
void otherState414(bool guest, uint32_t state, float timer, float dt, float expected) {
    Env env; if (!env.ok) return; seed414(env);
    put32(task + 0x94, state); put32(task + 0x88, floatBitsOf(timer));
    put32(task + 0xa0, 0x12345678); put32(task + 0x68, 0x87654321);
    invoke<&C02366>(env, guest, entry, gptr<void>(task), dt);
    GA2T_CHECK(get32(task + 0x88) == floatBitsOf(expected));
    GA2T_CHECK(get32(task + 0x90) == state && get32(task + 0x94) == state);
    GA2T_CHECK(get32(task + 0xa0) == 0 && get32(task + 0x68) == 0x87654321);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
}
int runW414C02366() {
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        deadOwner414(guest);
        waiting414(guest, 0.5f, 0.25f, 0.25f);
        waiting414(guest, 0.125f, 0.25f, -0.125f);
        otherState414(guest, 2, 0.125f, 0.25f, -0.125f);
        otherState414(guest, 7, -0.5f, 0.25f, -0.75f);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW414C02366);
}
#endif
GA2_END_DISC_NS
