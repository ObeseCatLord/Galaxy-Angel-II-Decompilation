#include "ga2gen.h"
#include "w_t115_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x001c83b8u;
#else
constexpr uint32_t kEntry = 0x001c9e58u;
#endif
constexpr uint32_t kSelf = 0x00800000u;
constexpr uint32_t kOwner = 0x00810000u;
constexpr uint32_t kData = kSelf + 0x60u;

void timerGate7171(bool guest, bool active)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData + 8u, kOwner);
    put32(kOwner + 0x160u, active ? 1u : 0u);
    put32(kData + 0x10u, floatBitsOf(1.25f));
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    invoke<&C07171>(env, guest, kEntry, gptr<void>(kSelf), 0.5f);
    GA2T_CHECK(get32(kData + 0x10u) == floatBitsOf(active ? 1.75f : 1.25f));
    GA2T_CHECK(env.preserved());
}

void model7171(bool guest, bool transformed, bool finished, bool skipTable)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    constexpr uint32_t holder = 0x820000, model = 0x830000, info = 0x840000;
    constexpr uint32_t node = 0x850000, source = 0x860000, output = 0x870000;
    constexpr uint32_t handles = 0x880000, inactive = 0x890000;
#if GA2_DISC_IS(ZETTAI)
    put32(0x2cca6c, holder);
    put32(0x2b64c0, handles);
#else
    put32(0x2ce58c, holder);
    put32(0x2b7fc0, handles);
#endif
    put32(kData + 4, model);
    put32(kData + 8, kOwner);
    put32(kData + 0x10, floatBitsOf(2.25f));
    put32(kData + 0x14, 1);
    put32(kData + 0x18, 7);
    put32(kOwner + 0x338, 19);
    put32(kOwner + 0x24c, finished ? 0 : 1);
    put32(holder + 0x448, transformed ? 1 : 0);
    put32(holder + 0x54c, skipTable ? 1 : 0);
    put32(holder + 0x174 + 4, inactive);
    put32(holder + 0x174 + 0x38 * 4, inactive);
    put32(inactive + 0x1d0, 17);
    put32(model + 4, info);
    put32(model + 8, node);
    put16(info + 8, 1);
    put32(node + 4, output);
    put32(node + 0xc, source);
    put32(source + 4, 0x12345678);
    put32(source + 0x4c, floatBitsOf(1.f));
    for (unsigned i = 0; i < 3; ++i)
    {
        put32(kOwner + 0x180 + 4 * i, floatBitsOf(2.5f + i));
        put32(kOwner + 0x710 + 0x14 * i, floatBitsOf(3.f + i));
    }
    put32(kOwner + 0x74c, floatBitsOf(1.f));
    invoke<&C07171>(env, guest, kEntry, gptr<void>(kSelf), 0.375f);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(kData + 0x18) == (transformed ? 1u : 0u));
    GA2T_CHECK(get32(kData + 0xc) == 1);
    GA2T_CHECK(get32(inactive + 0x1d0) == 17);
    GA2T_CHECK(get32(output + 0xb0) == 0x12345678);
    GA2T_CHECK(get32(kOwner + 0x338) == (finished ? 0u : 19u));
    for (unsigned i = 0; i < 3; ++i)
    {
        GA2T_CHECK(get32(model + 0x10 + i * 0x14) == (transformed ? floatBitsOf(3.f + i) : 0x3a83126eu));
        GA2T_CHECK(get32(model + 0x40 + 4 * i) ==
                   (transformed ? floatBitsOf(2.5f + i) : i == 1 ? 0u : floatBitsOf((2.5f + i) * floatOf(0x3a83126eu))));
    }
}
}

int runW425C07171()
{
    const int before = ::ga2test::counters().failures;
    const auto saved = ::ga2::g_env;
    for (bool guest : {false, true})
    {
        for (bool active : {false, true})
            timerGate7171(guest, active);
        for (bool transformed : {false, true})
            for (bool finished : {false, true})
                model7171(guest, transformed, finished, !finished);
    }
    ::ga2::g_env = saved;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW425C07171);
}
#endif
GA2_END_DISC_NS
