#include "ga2gen.h"
#include "ga2/data_addr_wave_t12.h"
#include "ga2/data_addr_n4_b.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry[5] = {0x1650b0u, 0x16f340u, 0x166b50u, 0x172ff8u, 0x16fe60u};
constexpr uint32_t kStateOffset[5] = {0x16cu, 0x170u, 0x16cu, 0x170u, 0x170u};
constexpr uint32_t kPrevious[5] = {0x168u, 0x16cu, 0x168u, 0x16cu, 0x16cu};
constexpr uint32_t kTimer[5] = {0x170u, 0x174u, 0x170u, 0x174u, 0x174u};
constexpr uint32_t kGuardSlot[5] = {0x2b68f4u, 0x2d2df4u, 0x2b83f4u, 0x2e0e74u, 0x2d3e74u};
constexpr uint32_t kSelf = 0x00900000u, kScene = 0x00910000u, kManager = 0x00920000u, kList = 0x00930000u;
constexpr uint32_t kCamera = 0x00940000u, kTarget = 0x00950000u, kLink = 0x00960000u, kVt = 0x00970000u;
constexpr uint32_t kResult = 0x00980000u, kFramework = 0x00990000u, kEvent = 0x009a0000u;
constexpr uint32_t kProgram = 0x009b0000u, kState = 0x009c0000u, kBank = 0x009d0000u, kSink = 0x009e0000u;
constexpr uint32_t kHolder = 0x009f0000u, kChildVt = 0x00a00000u, kGuardObject = 0x00a30000u;
constexpr uint32_t kLink2 = kLink + 0x100u, kLink3 = kLink + 0x200u, kSlotObject = 0x00a10000u, kSlotVt = 0x00a20000u;
unsigned matrixCalls;
uint32_t innerLinkOffset;
void observeInnerCall(unsigned stub, R5900Context *)
{
    if (stub == 1u)
    {
        if (matrixCalls == 0u)
            put32(kTarget + innerLinkOffset, kLink2);
        else if (matrixCalls == 1u)
            put32(kTarget + innerLinkOffset, kLink3);
        ++matrixCalls;
    }
}
void seedC01646Fixture()
{
#if GA2_FAMILY_IS(A)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t sceneSlot = 0x2cca6cu, eventSlot = 0x2cca70u, managerSlot = 0x2b6640u, fwSlot = 0x2d3be4u;
#else
    constexpr uint32_t sceneSlot = 0x2ce58cu, eventSlot = 0x2ce590u, managerSlot = 0x2b8140u, fwSlot = 0x2d56e4u;
#endif
    constexpr uint32_t current = 0x448u, sceneState = 0x454u, control = 0x614u, slots = 0x514u;
    constexpr uint32_t table = 0x174u, key = 0x544u, flag = 0x364u, linkOffset = 0x624u;
    constexpr uint32_t blocked = 0x600u, active = 0x5f8u, timer = 0x604u;

#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sceneSlot = 0x2e8fbcu, eventSlot = 0x2e8fc0u, managerSlot = 0x2d2b40u, fwSlot = 0x2f01e4u;
    constexpr uint32_t current = 0x450u, sceneState = 0x45cu, control = 0xaa4u, slots = 0x524u;
    constexpr uint32_t table = 0x178u, key = 0x554u, flag = 0x3bcu, linkOffset = 0x684u;
    constexpr uint32_t blocked = 0xa8cu, active = 0xa84u, timer = 0xa90u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t sceneSlot = 0x2f7070u, eventSlot = 0x2f7074u, managerSlot = 0x2e0bc0u, fwSlot = 0x2fe2e4u;
    constexpr uint32_t current = 0x4f0u, sceneState = 0x4fcu, control = 0xbb0u, slots = 0x5c4u;
    constexpr uint32_t table = 0x178u, key = 0x5fcu, flag = 0x3ecu, linkOffset = 0x764u;
    constexpr uint32_t blocked = 0xb98u, active = 0xb90u, timer = 0xb9cu;

#else
    constexpr uint32_t sceneSlot = 0x2ea06cu, eventSlot = 0x2ea070u, managerSlot = 0x2d3bc0u, fwSlot = 0x2f12a4u;
    constexpr uint32_t current = 0x450u, sceneState = 0x45cu, control = 0xaa4u, slots = 0x524u;
    constexpr uint32_t table = 0x178u, key = 0x554u, flag = 0x3bcu, linkOffset = 0x684u;
    constexpr uint32_t blocked = 0xa8cu, active = 0xa84u, timer = 0xa90u;

#endif
    put32(sceneSlot, kScene);
    put32(eventSlot, kEvent);
    put32(managerSlot, kManager);
    put32(kManager + 0xcu, kList);
    put32(kList + 4u, kCamera);
    put32(kCamera + 0xc8u, kChildVt);
    put16(kChildVt + 0x10u, 0u);
    put32(kChildVt + 0x14u, stubAddress(0u));
    put32(fwSlot, kFramework);
    put32(kFramework + 0x98u, kHolder);
    put32(kData_KeyedEntryTablePtr, kBank);
    put32(kBank + 4u, kSink);
    stubs().reset();
    put32(kSelf + current, 1u);
    put32(kSelf + current + 4u, 1u);
    put32(kSelf + sceneState, 3u);
    put32(kSelf + control, 3u);
    put32(kSelf + slots + 4u, kSlotObject);
    put32(kSlotObject, kSlotVt);
    put16(kSlotVt + 0x18u, static_cast<uint16_t>(-8));
    put32(kSlotVt + 0x1cu, stubAddress(2u));
    put16(kSlotVt + 0x20u, 12u);
    put32(kSlotVt + 0x24u, stubAddress(3u));
    put16(kSlotVt + 0x28u, static_cast<uint16_t>(-8));
    put32(kSlotVt + 0x2cu, stubAddress(2u));
    // A handler returning 1 yields without ending the stream. Only the outer guard may advance to state 6.
    constexpr uint32_t programOffset = GA2_FAMILY_IS(A) ? 0x65cu : (GA2_DISC_IS(EIGOU_1) ? 0xc68u : 0xafcu);
    put32(kSelf + programOffset, kProgram);
    put32(kProgram, kState);
    put32(kState, kState + 0x100u);
    put32(kState + 0x100u, stubAddress(0u));
    put32(kState + 8u, kState + 0x200u);
    put32(kState + 0x200u, 0x200u);
    put32(kState + 0xcu, 1u);
    stubs().results[0].assign(8u, 1u);
    put32(kScene + current, 1u);
    put32(kScene + key, 3u);
    put32(kScene + table + 12u, kTarget);
#if GA2_FAMILY_IS(A)
    put32(kScene + 0x514u, kHolder);
    put32(kSelf + 0x66cu, 0x40400000u);
#endif
    put32(kTarget + flag, 1u);
    put32(kTarget + linkOffset, kLink);
    put32(kLink, kVt);
    put16(kVt + 0x78u, 4u);
    put32(kVt + 0x7cu, stubAddress(1u));
    put32(kLink2, kVt + 0x100u);
    put16(kVt + 0x178u, static_cast<uint16_t>(-8));
    put32(kVt + 0x17cu, stubAddress(1u));
    put32(kLink3, kVt + 0x200u);
    put16(kVt + 0x278u, 12u);
    put32(kVt + 0x27cu, stubAddress(1u));
    put32(kCamera + 0xc0u, 0x40000000u);
    put32(kCamera + 0xc4u, 0x40400000u);
    for (unsigned i = 0; i < 16u; ++i)
        put32(kCamera + 0x60u + 4u * i, 0x3f000000u + i * 0x10000u);
    put32(kResult + 0x30u, 0x40000000u);
    put32(kResult + 0x34u, 0x40400000u);
    put32(kResult + 0x38u, 0x40800000u);
    put32(kSelf + blocked, 0u);
    put32(kSelf + active, 1u);
    put32(kSelf + timer, 0x40000000u);
    matrixCalls = 0u;
    innerLinkOffset = linkOffset;
    stubs().effect = &observeInnerCall;
    stubs().peekAddress = kSelf + sceneState;
    stubs().results[1] = {kResult, kResult, kResult};
}
void runCase(bool guest, uint32_t state, bool guardSet)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kSelf + kStateOffset[GA2_DISC], state);
    put32(kSelf + kPrevious[GA2_DISC], 0xdeadbeefu);
    put32(kSelf + kTimer[GA2_DISC], 0x3fa00000u); // 1.25f
    if (state == 3u)
    {
        put32(kData_Word_2cca70, kEvent);
        put32(kEvent + 0x14u, 4u);
        put32(kEvent + 0x18u, 1u);
        put32(kEvent + 0x30u, floatBitsOf(0.5f));
    }
    if (state == 5u || state == 2u)
    {
        seedC01646Fixture();
        // Fixture initialization does not own the outer dispatch fields.
        put32(kSelf + kStateOffset[GA2_DISC], state);
        put32(kSelf + kPrevious[GA2_DISC], 0xdeadbeefu);
        put32(kGuardSlot[GA2_DISC], kGuardObject);
        put32(kGuardObject + 4u, guardSet ? 1u : 0u);
    }
    const uint32_t sp = get(env.ctx, 29u);
    invoke<&CSLGManager_vfn_2>(env, guest, kEntry[GA2_DISC], gptr<void>(kSelf), 0.25f);
    GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
    GA2T_CHECK(get32(kSelf + kTimer[GA2_DISC]) == 0x3fc00000u); // 1.25 + .25 = 1.5
    if (state == 2u)
        GA2T_CHECK(get32(kState + 8u) == kState + 0x202u);
    if (state == 3u)
    {
        GA2T_CHECK(get32(kSelf + kPrevious[GA2_DISC]) == 3u);
        GA2T_CHECK(get32(kSelf + kStateOffset[GA2_DISC]) == 6u);
        GA2T_CHECK(get32(kEvent + 0x30u) == floatBitsOf(0.75f));
    }
    else if (state != 5u)
    {
        GA2T_CHECK(get32(kSelf + kPrevious[GA2_DISC]) == state);
        GA2T_CHECK(get32(kSelf + kStateOffset[GA2_DISC]) == state);
    }
    else
    {
        GA2T_CHECK(get32(kState + 8u) == kState + 0x202u);
        GA2T_CHECK(get32(kSelf + kStateOffset[GA2_DISC]) == (guardSet ? 5u : 6u));
    }
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == 0x3f000014u);
}
} // namespace
int runW786C01686()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        runCase(guest, 2u, false);
        runCase(guest, 3u, false);
        runCase(guest, 1u, false);
        runCase(guest, 4u, false);
        runCase(guest, 6u, false);
        runCase(guest, 7u, false);
        runCase(guest, 5u, true);
        runCase(guest, 5u, false);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW786C01686);
} // namespace tests
GA2_END_DISC_NS
