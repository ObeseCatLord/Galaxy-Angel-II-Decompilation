#include "ga2gen.h"
#include "ga2/data_addr_wave_t64.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self = 0x00900000u;
constexpr uint32_t object = 0x00910000u;
constexpr uint32_t effect = 0x00920000u;
constexpr uint32_t game = 0x00930000u;
constexpr uint32_t owner = 0x00940000u;

void putFloat(uint32_t p, float f) { put32(p, floatBitsOf(f)); }
float getFloat(uint32_t p) { return floatOf(get32(p)); }

void inactiveOwner(bool guest)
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
    putFloat(self + 0x64u, 91.0f);
    putFloat(self + 0x88u, 73.0f);
    const uint32_t savedF20 = floatBitsOf(env.ctx.f[20]);
    invoke<&C06928>(env, guest, kAddr_C06928, 0.5f, gptr<void>(self));
    GA2T_CHECK(getFloat(self + 0x64u) == 91.0f);
    GA2T_CHECK(getFloat(self + 0x88u) == 73.0f);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == savedF20);
    GA2T_CHECK(!guest || env.preserved());
}

void noHit(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(self + 0x8cu, object);
    put32(self + 0x90u, effect);
    put32(object + 0x160u, 1u);
    put32(object + 0x168u, 0u);
    putFloat(self + 0x70u, 10.0f); putFloat(self + 0x74u, 20.0f); putFloat(self + 0x78u, 30.0f);
    putFloat(self + 0x7cu, 3.0f); putFloat(self + 0x80u, 4.0f); putFloat(self + 0x84u, 12.0f);
    putFloat(self + 0x88u, 2.0f);
    put32(kData_Holder_t64, game);
    put32(game + 0x54cu, 0u); // C06807 path.
    put32(game + 0x448u, 6u); // Unsupported mode returns no hit before scanning.
    put32(game + 0x174u, owner);
    put32(game + 0x5f0u, 0u);
    putFloat(owner + 0x278u, 1.0f);
    putFloat(effect + 0x14u, 100.0f);
    put32(effect + 0x1cu, 0u); put32(effect + 0x2cu, 0u);
    const uint32_t savedF20 = floatBitsOf(env.ctx.f[20]);

    invoke<&C06928>(env, guest, kAddr_C06928, 1.0f, gptr<void>(self));

    GA2T_CHECK(getFloat(self + 0x64u) == 10.0f);
    GA2T_CHECK(getFloat(self + 0x68u) == 20.0f);
    GA2T_CHECK(getFloat(self + 0x6cu) == 30.0f);
    GA2T_CHECK(getFloat(self + 0x6cu) == 30.0f);
    GA2T_CHECK(getFloat(self + 0x70u) == 13.0f);
    GA2T_CHECK(getFloat(self + 0x74u) == 24.0f);
    GA2T_CHECK(getFloat(self + 0x78u) == 42.0f);
    GA2T_CHECK(getFloat(self + 0x88u) == 15.0f);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == savedF20);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW429C06928()
{
    const int before = ::ga2test::counters().failures;
    inactiveOwner(false); inactiveOwner(true);
    noHit(false); noHit(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW429C06928);
#endif
}
GA2_END_DISC_NS
