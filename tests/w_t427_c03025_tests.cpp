#include "ga2gen.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t64.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self = 0x009A0000u;
constexpr uint32_t state = 0x009B0000u;
constexpr uint32_t timing = 0x009C0000u;
constexpr uint32_t owner = 0x009D0000u;
constexpr uint32_t queueTable = 0x009E0000u;
constexpr uint32_t queueSlots = 0x009E1000u;
constexpr uint32_t queueGenerations = 0x009E2000u;
constexpr uint32_t queueNode = 0x009E3000u;
constexpr uint32_t queueObject = 0x009E4000u;
constexpr uint32_t queueVtable = 0x009E5000u;

void setupC03025(Env &env, bool rejectPlane)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData_Ptr_Game_t200, state);
    put32(kData_Ptr_GameSystem_t196, state);
    put32(kData_Holder_t64, state);
    put32(kData_Word_C00090_HandleTable_t131, 0u);

    put32(self + 0x30u, 0u);
    put32(self + 0x64u, 0u);
    put32(self + 0x68u, timing);
    put32(self + 0x78u, floatBitsOf(rejectPlane ? 100.f : 2.f));
    put32(self + 0x7Cu, floatBitsOf(3.f));
    put32(self + 0x80u, floatBitsOf(4.f));
    put32(self + 0x84u, floatBitsOf(rejectPlane ? 0.f : 4.f));
    put32(self + 0x88u, floatBitsOf(rejectPlane ? 0.f : -2.f));
    put32(self + 0x8Cu, floatBitsOf(rejectPlane ? 0.f : 1.f));
    put32(self + 0x90u, floatBitsOf(1.f));
    put32(self + 0x94u, owner);
    put32(timing + 0x14u, 0u);
    put32(timing + 0x2Cu, floatBitsOf(2.f));
    put32(owner + 0x168u, 0u);
    put32(owner + 0x278u, floatBitsOf(1.f));
    put32(owner + 0x2D0u, floatBitsOf(1.f));
    put32(owner + 0x2E4u, floatBitsOf(1.f));
    put32(state + 0x174u, owner);
    put32(state + 0x178u, owner);
    put32(state + 0x5F0u, 0u);
    put32(state + 0x6A0u, 0u);
    put32(state + 0x764u, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(state + 0x448u, rejectPlane ? 1u : 6u);
    if (rejectPlane)
        put32(state + 0x460u, floatBitsOf(1.f));
#else
#if GA2_DISC_IS(EIGOU_1)
    put32(state + 0x4F0u, rejectPlane ? 1u : 6u);
    if (rejectPlane)
        put32(state + 0x510u, floatBitsOf(1.f));
#else
    put32(state + 0x450u, rejectPlane ? 1u : 6u);
    if (rejectPlane)
        put32(state + 0x470u, floatBitsOf(1.f));
#endif
#endif
}

void seedQueueForPlaneReject()
{
    put32(self + 0x30u, 0x00400000u);
    put32(kData_Word_C00090_HandleTable_t131, queueTable);
    put32(queueTable + 4u, queueSlots);
    put32(queueTable + 8u, queueSlots + 8u);
    put32(queueTable + 0x14u, queueGenerations);
    put32(queueSlots, queueNode);
    put32(queueSlots + 4u, queueObject);
    put32(queueGenerations, 0x40u);
    put32(queueGenerations + 4u, 0x41u);
    put32(queueNode + 0x10u, 0u);
    put32(queueNode + 0x30u, 0x00410001u);
    put32(queueNode + 0x3Cu, 0u);
    put32(queueObject + 8u, queueVtable);
    put32(queueObject + 0x3Cu, 0u);
    vtableSlot(queueObject, queueVtable, 0x18u, 0, stubAddress(0));
}

void planeRejectC03025(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setupC03025(env, true);
    seedQueueForPlaneReject();
    (void)invoke<&C03025>(env, guest, kAddr_C03025, gptr<void>(self), 0.25f);
    GA2T_CHECK(get32(self + 0x78u) == floatBitsOf(100.f));
    GA2T_CHECK(get32(self + 0x90u) == floatBitsOf(1.f));
    GA2T_CHECK(get32(queueTable + 0x1430u) == queueObject + 0x28u);
    GA2T_CHECK(get32(queueTable + 0x1434u) == queueObject + 0x28u);
    GA2T_CHECK(get32(queueTable + 0x1438u) == 1u);
    GA2T_CHECK(get32(queueObject + 0x3Cu) == 2u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (guest)
        GA2T_CHECK(env.preserved());
}

void moveAndMissC03025(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setupC03025(env, false);
    (void)invoke<&C03025>(env, guest, kAddr_C03025, gptr<void>(self), 0.25f);
    GA2T_CHECK(get32(self + 0x6Cu) == floatBitsOf(2.f));
    GA2T_CHECK(get32(self + 0x70u) == floatBitsOf(3.f));
    GA2T_CHECK(get32(self + 0x74u) == floatBitsOf(4.f));
    GA2T_CHECK(get32(self + 0x78u) == floatBitsOf(3.f));
    GA2T_CHECK(get32(self + 0x7Cu) == floatBitsOf(2.5f));
    GA2T_CHECK(get32(self + 0x80u) == floatBitsOf(4.25f));
    // Unlike the model position, the family A probe endpoint repeats X.
    constexpr uint32_t end = kStack - 0x110u + 0x40u;
    GA2T_CHECK(get32(end) == floatBitsOf(3.f));
    GA2T_CHECK(get32(end + 4u) == floatBitsOf(3.f));
    GA2T_CHECK(get32(end + 8u) == floatBitsOf(3.f));
    GA2T_CHECK(get32(end + 12u) == floatBitsOf(1.f));
    GA2T_CHECK(get32(self + 0x90u) == floatBitsOf(1.25f));
    GA2T_CHECK(stubs().seen.empty());
    if (guest)
        GA2T_CHECK(env.preserved());
}
} // namespace

int runW427C03025()
{
    const int before = ::ga2test::counters().failures;
    // Always enter through the guest dispatcher: origcheck must execute C03025's
    // recompiled body on every disc, including the B and C family variants.
    planeRejectC03025(false);
    planeRejectC03025(true);
#if GA2_FAMILY_IS(A)
    moveAndMissC03025(false);
    moveAndMissC03025(true);
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW427C03025);
} // namespace tests
GA2_END_DISC_NS
