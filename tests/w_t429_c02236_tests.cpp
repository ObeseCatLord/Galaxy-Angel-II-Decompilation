#include "ga2gen.h"
#include "ga2/data_addr_wave_t64.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self = 0x00900000u;
constexpr uint32_t object = 0x00910000u;
constexpr uint32_t effect = 0x00920000u;
constexpr uint32_t game = 0x00930000u;
constexpr uint32_t selected = 0x00940000u;
constexpr uint32_t stateOffsets[5] = {0u, 0x450u, 0u, 0x4f0u, 0x450u};
constexpr uint32_t aliveOffsets[5] = {0u, 0x6a0u, 0u, 0x764u, 0x6a0u};
constexpr uint32_t selectedScaleOffsets[5] = {0u, 0x2e4u, 0u, 0x2f8u, 0x2e4u};
void putFloat(uint32_t p, float f) { put32(p, floatBitsOf(f)); }
float getFloat(uint32_t p) { return floatOf(get32(p)); }

void inactiveObject(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(self + 0x8cu, object);
    put32(object + 0x160u, 0u);
    putFloat(self + 0x64u, 81.0f); putFloat(self + 0x88u, 73.0f);
    const uint32_t f20 = floatBitsOf(env.ctx.f[20]);
    invoke<&C02236>(env, guest, kAddr_C02236, 0.5f, gptr<void>(self));
    GA2T_CHECK(getFloat(self + 0x64u) == 81.0f && getFloat(self + 0x88u) == 73.0f);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == f20);
    GA2T_CHECK(!guest || env.preserved());
}

void noHitMotion(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(self + 0x8cu, object); put32(self + 0x90u, effect);
    put32(object + 0x160u, 1u); put32(object + 0x168u, 0u);
    putFloat(self + 0x70u, 10.0f); putFloat(self + 0x74u, 20.0f); putFloat(self + 0x78u, 30.0f);
    putFloat(self + 0x7cu, 3.0f); putFloat(self + 0x80u, 4.0f); putFloat(self + 0x84u, 12.0f);
    putFloat(self + 0x88u, 2.0f);
    put32(kData_Holder_t64, game);
    put32(game + 0x54cu, 0u);
    put32(game + 0x448u, 6u); // Unsupported C01652 mode produces a no-hit result.
    put32(game + 0x178u, selected); // C01653 reads selected slot zero before its state guard.
    put32(game + stateOffsets[GA2_DISC], 6u);
    put32(game + aliveOffsets[GA2_DISC], 0u);
    putFloat(selected + selectedScaleOffsets[GA2_DISC], 1.0f);
    putFloat(effect + 0x14u, 100.0f);
    put32(effect + 0x20u, 0u); put32(effect + 0x30u, 0u);
    const uint32_t f20 = floatBitsOf(env.ctx.f[20]);

    env.ctx.fcr31 |= 0x00800000u;
    invoke<&C02236>(env, guest, kAddr_C02236, 1.0f, gptr<void>(self));

    // The below-threshold branch returns directly after the comparison.
    GA2T_CHECK((env.ctx.fcr31 & 0x00800000u) == 0u);
    GA2T_CHECK(env.ctx.f[0] == 100.0f && env.ctx.f[1] == 15.0f);

    GA2T_CHECK(getFloat(self + 0x64u) == 10.0f);
    GA2T_CHECK(getFloat(self + 0x68u) == 20.0f);
    GA2T_CHECK(getFloat(self + 0x6cu) == 30.0f);
    GA2T_CHECK(getFloat(self + 0x70u) == 13.0f);
    GA2T_CHECK(getFloat(self + 0x74u) == 24.0f);
    GA2T_CHECK(getFloat(self + 0x78u) == 42.0f);
    GA2T_CHECK(getFloat(self + 0x88u) == 15.0f);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == f20);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW429C02236()
{
    const int before = ::ga2test::counters().failures;
    inactiveObject(false); inactiveObject(true);
    noHitMotion(false); noHitMotion(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW429C02236);
#endif
}
GA2_END_DISC_NS
