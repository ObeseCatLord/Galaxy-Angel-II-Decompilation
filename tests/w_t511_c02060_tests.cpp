#include "ga2gen.h"
#include "ga2/data_addr_wave_t59.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kEntry[]{0x00179e88u, 0x00184b80u, 0x0017b928u, 0x00188aa0u, 0x001856a0u};
constexpr uint32_t kGame[]{0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};

void unitFixture(Env &env, uint32_t object, uint32_t sub, uint32_t table)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    const uint32_t game = 0x00910000u;
    const uint32_t subOffset = GA2_DISC_IS(EIGOU_1) ? 0x764u : GA2_FAMILY_IS(B) ? 0x684u : 0x624u;
    put32(kGame[GA2_DISC], game);
    put32(object + 0x160u, 0u);
    put32(object + subOffset, sub);
    vtableSlot(sub, table, 0x60u, -8, stubAddress(0));
#if GA2_DISC_IS(EIGOU_1)
    put32(kData_Flag_C02200, 0u);
#endif
    env.prepare();
}

void update(bool guest, int32_t state)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    constexpr uint32_t object = 0x00900000u;
    constexpr uint32_t sub = 0x00920000u;
    constexpr uint32_t table = 0x00930000u;
    constexpr uint32_t result = 0x00940000u;
    unitFixture(env, object, sub, table);
    stubs().reset();
    stubs().results[0] = {result};
    put32(object + (GA2_DISC_IS(EIGOU_1) ? 0x354u : GA2_FAMILY_IS(B) ? 0x334u : 0x2f4u),
          static_cast<uint32_t>(state));
    put32(object + (GA2_DISC_IS(EIGOU_1) ? 0xb7cu : GA2_FAMILY_IS(B) ? 0xa7cu : 0x99cu), 0xdeadbeefu);
    put32(result, 0x12345678u);

    invoke<&CUnitOCKungFu_vfn_2>(env, guest, kEntry[GA2_DISC], gptr<void>(object), 0.25f);
    const uint32_t flagOffset = GA2_DISC_IS(EIGOU_1) ? 0xb7cu : GA2_FAMILY_IS(B) ? 0xa7cu : 0x99cu;
    GA2T_CHECK(get32(object + flagOffset) == (state == 4 || state == 5 ? 1u : 0u));
    GA2T_CHECK(get32(result) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == sub - 8u);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == 0x3f000014u);
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW511C02060()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (int32_t state : {3, 4, 5, 6})
            update(guest, state);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW511C02060);
}
GA2_END_DISC_NS
