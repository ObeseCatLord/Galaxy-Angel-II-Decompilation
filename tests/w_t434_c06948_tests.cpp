#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"
#include "w_t209_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object = 0x00A00000u;
constexpr uint32_t sourceSlot = 0x00A10000u;
constexpr uint32_t hitSlot = 0x00A11000u;
constexpr uint32_t fallbackRecord = 0x00A12000u;
constexpr uint32_t resultParams = 0x00A13000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t modelCount = 0x002BCEB8u;
#else
constexpr uint32_t modelCount = 0x002BE9B8u;
#endif

void seed(Env &env, uint32_t mode, bool slotResult, float timer)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t209test::seedBase();
    t209test::seedModel(0x20u);
    const uint32_t game = t209test::kOwner;
    put32(kData_GamePtr_2cca6c, game);
    put32(kData_Holder_t64, game);
    put32(kData_Ptr_Game_t200, game);
    put32(game + 0x448u, mode);
    put32(game + 0x54Cu, 0u);
    put32(game + 0x544u, 0u);
    put32(game + 0x5F0u, 1u);
    put32(game + 0x174u, sourceSlot);
    put32(game + 0x178u, hitSlot);
    put32(game + 0x19Cu, hitSlot); // C06808's entry for hit slot id 10.

    put32(sourceSlot + 0x168u, 0u); // C06806 owner index.
    put32(sourceSlot + 0x2FCu, slotResult ? sourceSlot : 0u);
    put32(sourceSlot + 0x364u, 1u);
    put32(sourceSlot + 0x1D0u, 100u);
    put32(sourceSlot + 0xAACu, resultParams - 0x24u);
    put32(hitSlot + 0x168u, 10u);
    put32(hitSlot + 0x364u, 1u);
    put32(hitSlot + 0x680u, floatBitsOf(10.0f));
    put32(hitSlot + 0x7ECu, floatBitsOf(1.0f));
    put32(hitSlot + 0x180u, floatBitsOf(0.5f));
    put32(hitSlot + 0x184u, floatBitsOf(0.0f));
    put32(hitSlot + 0x188u, floatBitsOf(0.0f));
    put32(hitSlot + 0x284u, floatBitsOf(1.0f));
    put32(hitSlot + 0x1D0u, 100u);

    put32(resultParams, 23u); // distinct from both fields of the record at object + 0x64
    put32(fallbackRecord + 0x24u, 11u);
    put32(resultParams + 0xCu, floatBitsOf(0.25f));
    put32(resultParams + 0x10u, floatBitsOf(0.5f));
    put32(fallbackRecord + 8u, 7u);
    put32(fallbackRecord + 0x14u, floatBitsOf(0.25f));
    put32(fallbackRecord + 0x18u, floatBitsOf(0.5f));

    put32(object + 0x30u, 0u);
    put32(object + 0x64u, fallbackRecord);
    put32(object + 0x74u, floatBitsOf(0.0f));
    put32(object + 0x78u, floatBitsOf(0.0f));
    put32(object + 0x7Cu, floatBitsOf(0.0f));
    put32(object + 0x80u, floatBitsOf(1.0f));
    put32(object + 0x84u, floatBitsOf(0.0f));
    put32(object + 0x88u, floatBitsOf(0.0f));
    put32(object + 0x8Cu, floatBitsOf(timer));
    put32(object + 0x90u, sourceSlot);
}

void missTimer(bool guest, bool expire)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    seed(env, 4u, false, expire ? 0.75f : 0.0f); // invalid C06806 mode forces the miss arm.
    const uint32_t beforeCount = get32(modelCount);
    invoke<&C06948>(env, guest, kAddr_C06948, 1.0f, gptr<void>(object));
    GA2T_CHECK(get32(object + 0x68u) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(object + 0x6Cu) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(object + 0x70u) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(object + 0x74u) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(object + 0x8Cu) == floatBitsOf(expire ? 1.0f : 0.25f));
    GA2T_CHECK(get32(modelCount) == beforeCount);
    GA2T_CHECK(env.preserved());
}

void hitCase(bool guest, bool slotResult)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    seed(env, 0u, slotResult, 0.75f);
    const uint32_t beforeCount = get32(modelCount);
    invoke<&C06948>(env, guest, kAddr_C06948, 1.0f, gptr<void>(object));

    const uint32_t sp = kStack - 0xE0u;
    GA2T_CHECK(get32(object + 0x68u) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(object + 0x74u) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(sp + 0x48u) == 10u); // C06806 wrote the hit slot id into probe +0x38.
    GA2T_CHECK(get32(sp + 0x70u) == 10u);
    const uint32_t damage = slotResult ? 11u : 7u;
    GA2T_CHECK(get32(sp + 0x74u) == damage);
    GA2T_CHECK(get32(sp + 0x78u) == 0u);
    GA2T_CHECK(get32(sp + 0x80u) == 0u);
    GA2T_CHECK(get32(hitSlot + 0x1D0u) == 100u - damage);
    GA2T_CHECK(get32(hitSlot + 0x614u) == damage);
    GA2T_CHECK(get32(hitSlot + 0x374u) == 1u);
    GA2T_CHECK(get32(hitSlot + 0x4B0u) == 0u);
    GA2T_CHECK(get32(object + 0x8Cu) == floatBitsOf(0.75f)); // hit does not advance the miss timer.
    GA2T_CHECK(get32(modelCount) == beforeCount + (slotResult ? 0u : 1u));
    GA2T_CHECK(env.preserved());
}
}
#endif

int runW434C06948()
{
    const int before = ::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for (bool guest : {false, true}) {
        missTimer(guest, false);
        missTimer(guest, true);
        hitCase(guest, true);
        hitCase(guest, false);
    }
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW434C06948);
}
GA2_END_DISC_NS
