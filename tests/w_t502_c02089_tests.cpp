// C02089: direct table callback, object-relative callback, and the null-dispatch path.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t59.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntries[]{0x17c0d0u, 0x186df0u, 0x17db70u, 0x18ad18u, 0x187910u};
constexpr uint32_t kTables[]{0x2cd188u, 0x2e9710u, 0x2ceca8u, 0x2f77c0u, 0x2ea7c0u};
constexpr uint32_t kIndexOffsets[]{0x9b0u, 0xaa0u, 0x9b0u, 0xba0u, 0xaa0u};
constexpr uint32_t kGameSlots[]{0x2cca6cu, 0x2e8fbcu, 0x2ce58cu, 0x2f7070u, 0x2ea06cu};
constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kGame = 0x00910000u;
constexpr uint32_t kSub = 0x00920000u;
constexpr uint32_t kTable = 0x00930000u;
constexpr uint32_t kArray = 0x00940000u;
constexpr uint32_t kResult = 0x00950000u;
constexpr uint32_t kObjectOffset = 0x1a0u;

void put16(uint32_t p, int16_t v) { ::ga2::store<uint16_t>(p, static_cast<uint16_t>(v)); }

void setup(Env &env, bool outer)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    ::ga2::store<uint32_t>(kGameSlots[GA2_DISC], kGame);
    ::ga2::store<uint32_t>(kSelf + 0x160u, outer ? 1u : 0u);
    ::ga2::store<uint32_t>(kSelf + kIndexOffsets[GA2_DISC], 0u);
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::store<uint32_t>(kData_Flag_C02200, 0u);
#endif
    constexpr uint32_t stateOffset = GA2_DISC_IS(EIGOU_1) ? 0x354u : GA2_FAMILY_IS(B) ? 0x334u : 0x2f4u;
    constexpr uint32_t flagOffset = GA2_DISC_IS(EIGOU_1) ? 0xb7cu : GA2_FAMILY_IS(B) ? 0xa7cu : 0x99cu;
    constexpr uint32_t subOffset = GA2_DISC_IS(EIGOU_1) ? 0x764u : GA2_FAMILY_IS(B) ? 0x684u : 0x624u;
    ::ga2::store<uint32_t>(kSelf + stateOffset, 4u);
    ::ga2::store<uint32_t>(kSelf + flagOffset, 0xdeadbeefu);
    ::ga2::store<uint32_t>(kSelf + subOffset, kSub);
    ::ga2::store<uint32_t>(kSub, kTable);
    ::ga2::store<uint16_t>(kTable + 0x60u, static_cast<uint16_t>(-8));
    ::ga2::store<uint32_t>(kTable + 0x64u, stubAddress(0));
    ::ga2::store<uint32_t>(kResult, 0x12345678u);
}

void checkExit(Env &env, uint64_t s0, uint64_t ra, uint32_t innerCalls)
{
    const uint32_t frame = kStack - 0x20u;
    GA2T_CHECK(::ga2::load<uint64_t>(frame) == s0);
    GA2T_CHECK(::ga2::load<uint64_t>(frame + 8u) == ra);
    GA2T_CHECK(get32(frame + 0x10u) == 0x3f000014u);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get(env.ctx, 31u) == ra);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(stubs().served[0] == innerCalls);
}

void dispatchCase(bool guest, bool indirect, bool active)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env, active);
    stubs().reset();
    stubs().results[0] = {kResult};
    const int16_t slotAdjust = indirect ? 9 : -5;
    const int16_t selector = indirect ? 2 : -1;
    const uint32_t row = kTables[GA2_DISC];
    put16(row, slotAdjust);
    put16(row + 2u, selector);
    if (indirect)
    {
        put16(row + 4u, static_cast<int16_t>(kObjectOffset));
        ::ga2::store<uint32_t>(kSelf + kObjectOffset, kArray);
        const uint32_t entry = kArray + static_cast<uint32_t>(selector) * 8u - 8u;
        const int16_t entryAdjust = -13;
        const uint64_t packed = (static_cast<uint64_t>(stubAddress(1)) << 32u) |
                                static_cast<uint16_t>(entryAdjust);
        ::ga2::store<uint64_t>(entry, packed);
    }
    else
        ::ga2::store<uint32_t>(row + 4u, stubAddress(1));

    const uint64_t s0 = pattern(16u), ra = kReturn;
    (void)invoke<&CUnitOCSharp_vfn_2>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf), 0.25f);
    GA2T_CHECK(get32(kResult) == 0u);
    constexpr uint32_t stateOffset = GA2_DISC_IS(EIGOU_1) ? 0x354u : GA2_FAMILY_IS(B) ? 0x334u : 0x2f4u;
    constexpr uint32_t flagOffset = GA2_DISC_IS(EIGOU_1) ? 0xb7cu : GA2_FAMILY_IS(B) ? 0xa7cu : 0x99cu;
    GA2T_CHECK(get32(kSelf + flagOffset) == 1u);
    GA2T_CHECK(get32(kSelf + stateOffset) == 4u);
    GA2T_CHECK(stubs().served[0] == 1u);
    GA2T_CHECK(stubs().served[1] == (active ? 1u : 0u));
    if (active)
    {
        GA2T_CHECK(stubs().seen.size() == 2u);
        if (stubs().seen.size() >= 2u)
        {
            const Seen &dynamic = stubs().seen[0];
            GA2T_CHECK(dynamic.stub == 1u);
            GA2T_CHECK(dynamic.a0 == static_cast<uint32_t>(kSelf + (indirect ? -4 : -5)));
            const bool bridge = dynamic.ra == 0x10u;
            GA2T_CHECK(bridge || dynamic.ra == kEntries[GA2_DISC] + 0x90u);
            GA2T_CHECK(dynamic.sp + (bridge ? kCalloutGap : 0u) == kStack - 0x20u);
            if (bridge) GA2T_CHECK(dynamic.frame[0] == s0 && dynamic.frame[1] == ra);
            else GA2T_CHECK(get64(kStack - 0x20u) == s0 && get64(kStack - 0x18u) == ra);
        }
    }
    else
        GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].stub == 0u);
    checkExit(env, s0, ra, 1u);
}
}

int runW502C02089()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        dispatchCase(guest, false, false);
        dispatchCase(guest, false, true);
        dispatchCase(guest, true, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW502C02089);
#endif
}
GA2_END_DISC_NS
