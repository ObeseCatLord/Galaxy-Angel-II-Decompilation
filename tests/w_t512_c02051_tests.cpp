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

constexpr uint32_t kEntry[]{0x00179bd8u, 0x001848d0u, 0x0017b678u, 0x001887f0u, 0x001853f0u};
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

void update(bool guest, unsigned kind)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    constexpr uint32_t object = 0x00900000u;
    constexpr uint32_t sub = 0x00920000u;
    constexpr uint32_t table = 0x00930000u;
    constexpr uint32_t result = 0x00940000u;
    constexpr uint32_t vector = 0x00950000u;
    constexpr uint32_t elements = 0x00951000u;
    constexpr uint32_t inRange = 0x00952000u;
    constexpr uint32_t outOfRange = 0x00953000u;
    unitFixture(env, object, sub, table);
    stubs().reset();
    stubs().results[0] = {result};
    put32(result, 0x12345678u);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCached = 0x338u;
    constexpr uint32_t kVector = 0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCached = 0x398u;
    constexpr uint32_t kVector = 0xba0u;
#else
    constexpr uint32_t kCached = 0x378u;
    constexpr uint32_t kVector = 0xaa0u;
#endif
    const uint32_t initial = kind == 0u ? 0u : 0x00960000u;
    put32(object + kCached, initial);
    if (kind == 0u || kind == 1u)
    {
        put32(object + kVector + 4u, vector);
        put32(object + kVector + 8u, vector); // empty vector
    }
    else
    {
        put32(object + kVector + 4u, elements);
        put32(object + kVector + 8u, elements + 8u);
        put32(elements, 0u); // skip null entry and inspect the next pointer
        put32(elements + 4u, kind == 2u ? outOfRange : inRange);
        put32(outOfRange + 0x48u, 7u); // adjusted value 3, outside C02032's range
        put32(inRange + 0x48u, 5u);    // adjusted value 1, inside C02032's range
    }
    put32(object + (GA2_DISC_IS(EIGOU_1) ? 0x354u : GA2_FAMILY_IS(B) ? 0x334u : 0x2f4u), 4u);
    put32(object + (GA2_DISC_IS(EIGOU_1) ? 0xb7cu : GA2_FAMILY_IS(B) ? 0xa7cu : 0x99cu), 0xdeadbeefu);
    env.prepare();

    invoke<&CUnitOCTrick_vfn_2>(env, guest, kEntry[GA2_DISC], gptr<void>(object), 0.25f);
    const uint32_t expectedCached = kind == 0u || kind == 3u ? initial : 0u;
    const uint32_t flagOffset = GA2_DISC_IS(EIGOU_1) ? 0xb7cu : GA2_FAMILY_IS(B) ? 0xa7cu : 0x99cu;
    GA2T_CHECK(get32(object + kCached) == expectedCached);
    GA2T_CHECK(get32(object + flagOffset) == 1u);
    GA2T_CHECK(get32(result) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == sub - 8u);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == 0x3f000014u);
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(get32(kStack - 8u) == 0x3f000014u);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW512C02051()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (unsigned kind = 0; kind < 4u; ++kind)
            update(guest, kind);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW512C02051);
}
GA2_END_DISC_NS
