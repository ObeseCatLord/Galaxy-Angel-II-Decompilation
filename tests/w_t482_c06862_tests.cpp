#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_n6_b.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kGame = 0x00910000u;
constexpr uint32_t kUnitOutput = 0x00920000u;
constexpr uint32_t kSelectorObject = 0x00922000u;
constexpr uint32_t kSelectorTable = 0x00923000u;
constexpr uint32_t kRampRoot = 0x00924000u;
constexpr uint32_t kRampChild = 0x00925000u;
constexpr uint32_t kRampSelf = 0x00926000u;
constexpr uint32_t kRampRecord = 0x00927000u;
constexpr uint32_t kRampSub = 0x00928000u;
constexpr uint32_t kRampTable = 0x00929000u;
constexpr uint32_t kRampOut = 0x0092a000u;
constexpr uint32_t kEntry[2] = {0x001742f0u, 0x00175d90u};
constexpr unsigned entryIndex = GA2_DISC_IS(ZETTAI) ? 0u : 1u;
constexpr unsigned d = GA2_DISC;
uint32_t gActiveAfterSetter = 1u;
bool gMutateActiveAfterSetter = false;

void callbackEffect(unsigned stub, R5900Context *)
{
    if (stub == 0u && gMutateActiveAfterSetter)
        put32(kSelf + 0xaacu, gActiveAfterSetter);
}

void setup(Env &env, int32_t crestState, uint32_t active, uint32_t secondary, uint32_t mode, uint32_t unitState)
{
    clearArena();
    env.prepare();
    stubs().reset();
    gActiveAfterSetter = 1u;
    gMutateActiveAfterSetter = false;

    put32(kData_GamePtr_2cca6c, kGame);
    put32(kData_Ptr_C02633, kGame);
    put32(kGame + 0x448u, mode);
    put32(kGame + 0x544u, 0u);
    put32(kGame + 0x174u, kRampRecord);

    put32(kData_ObjPtr_2b6640, kRampRoot);
    put32(kRampRoot + 0xcu, kRampChild);
    put32(kRampChild + 4u, kRampSelf);
    put32(kRampSelf + 0x158u, 0x3e800000u);
    put32(kRampSelf + 0x15cu, 0x3f800000u);
    put32(kRampSelf + 0x160u, 0x40800000u);
    put32(kRampRecord + 0x624u, kRampSub);
    vtableSlot(kRampSub, kRampTable, 0x68u, 0, stubAddress(2));
    stubs().results[2] = {kRampOut};

    put32(kSelf + 0x5ecu, static_cast<uint32_t>(crestState));
    put32(kSelf + 0xaacu, active);
    put32(kSelf + 0xad0u, secondary);
    put32(kSelf + 0x2f4u, unitState);
    put32(kSelf + 0x160u, 0u);
    put32(kSelf + 0x1d0u, 0u);
    put32(kSelf + 0x178u, 0u);
    // The base unit clears a word via the same selector's +0x60 entry.
    vtableSlot(kSelectorObject, kSelectorTable, 0x60u, 0, stubAddress(1));
    stubs().results[1] = {kUnitOutput};
    put32(kUnitOutput, 0x12345678u);
    put32(kSelf + 0x624u, kSelectorObject);
    vtableSlot(kSelectorObject, kSelectorTable, 0x68u, 0, stubAddress(0));
    stubs().results[0] = {kRampOut};
}

void checkFrame(Env &env)
{
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x18u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(get32(kStack - 8u) == 0x3f000014u);
    GA2T_CHECK(env.preserved());
}

void noSetterPath(bool guest, int32_t state, uint32_t active, uint32_t secondary)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, state, active, secondary, 5u, 3u);
    (void)invoke<&CUnitCrestPC_vfn_2>(env, guest, kEntry[entryIndex], gptr<void>(kSelf), 0.375f);

    checkFrame(env);
    GA2T_CHECK(get32(kUnitOutput) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u) {
        GA2T_CHECK(stubs().seen[0].stub == 1u);
        GA2T_CHECK(stubs().seen[0].a0 == kSelectorObject);
        GA2T_CHECK(stubs().seen[0].sp == kStack - 0x70u);
    }
    GA2T_CHECK(get32(kSelf + 0xaacu) == 0u);
    GA2T_CHECK(get32(kSelf + 0xad0u) == (state < 7 && active != 0u ? 0u : secondary));
}

void indirectSetPath(bool guest, uint32_t unitState, uint32_t expectedActive, bool mutateActive = false)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 7, 1u, 9u, 2u, unitState);
    gMutateActiveAfterSetter = mutateActive;
    gActiveAfterSetter = 0u;
    stubs().effect = &callbackEffect;
    (void)invoke<&CUnitCrestPC_vfn_2>(env, guest, kEntry[entryIndex], gptr<void>(kSelf), 0.625f);

    checkFrame(env);
    GA2T_CHECK(get32(kUnitOutput) == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[0].a0 == kSelectorObject);
        GA2T_CHECK(stubs().seen[0].sp == kStack - 0x20u - (stubs().seen[0].ra == 0x10u ? kCalloutGap : 0u));
        GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a0 == kSelectorObject);
        GA2T_CHECK(stubs().seen[1].sp == kStack - 0x70u);
    }
    GA2T_CHECK(get32(kRampOut) == 0x3f800000u);
    GA2T_CHECK(get32(kSelf + 0xaacu) == expectedActive);
    GA2T_CHECK(get32(kSelf + 0xad0u) == 9u);
}

void timedRampPath(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, 6, 0u, 9u, 1u, 3u);
    (void)invoke<&CUnitCrestPC_vfn_2>(env, guest, kEntry[entryIndex], gptr<void>(kSelf), 0.25f);

    checkFrame(env);
    GA2T_CHECK(get32(kUnitOutput) == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u) {
        GA2T_CHECK(stubs().seen[0].stub == 2u && stubs().seen[0].a0 == kRampSub);
        GA2T_CHECK(stubs().seen[0].sp == kStack - 0x70u);
        GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a0 == kSelectorObject);
        GA2T_CHECK(stubs().seen[1].sp == kStack - 0x70u);
    }
    GA2T_CHECK(get32(kRampSelf + 0x164u) == 0x3f800000u);
    GA2T_CHECK(get32(kRampSelf + 0x168u) == 0x40f00000u);
    GA2T_CHECK(get32(kRampOut) == 0x3f400000u);
    GA2T_CHECK(get32(kSelf + 0xaacu) == 0u);
    GA2T_CHECK(get32(kSelf + 0xad0u) == 9u);
}
}

int runW482C06862()
{
    const int before = ::ga2test::counters().failures;
    noSetterPath(false, 7, 0u, 0u);
    noSetterPath(true, 7, 0u, 0u);
    noSetterPath(false, 6, 1u, 9u);
    noSetterPath(true, 6, 1u, 9u);
    indirectSetPath(false, 2u, 1u);
    indirectSetPath(true, 2u, 1u);
    indirectSetPath(false, 3u, 0u);
    indirectSetPath(true, 3u, 0u);
    indirectSetPath(false, 2u, 0u, true);
    indirectSetPath(true, 2u, 0u, true);
    timedRampPath(false);
    timedRampPath(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW482C06862);
}
#endif
GA2_END_DISC_NS
