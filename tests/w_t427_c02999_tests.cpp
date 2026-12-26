#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t427.h"
#include "ga2/data_addr_wave_t64.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self = 0x00900000u;
constexpr uint32_t params = 0x00910000u;
constexpr uint32_t matrix = 0x00920000u;
constexpr uint32_t owner = 0x00930000u;
constexpr uint32_t game = 0x00940000u;
constexpr uint32_t queueTable = 0x00960000u;
constexpr uint32_t queueSlots = 0x00961000u;
constexpr uint32_t queueGenerations = 0x00962000u;
constexpr uint32_t queueNode = 0x00970000u;
constexpr uint32_t queueObject = 0x00980000u;
constexpr uint32_t queueVtable = 0x00990000u;
static_assert(kData_Word_C00090_HandleTable_t131 == kData_Ptr_HandleTable_C02999, "C02999 and C00090 share the handle table global");

void setupC02999(Env &env, bool modeFlag)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(self + 0x64u, params);
    put32(self + 0x80u, owner);
    put32(self + 0x84u, floatBitsOf(1.25f));
    put32(self + 0x88u, matrix);
    put32(self + 0x8Cu, 0u);
    put32(self + 0x90u, floatBitsOf(0.f));

    // Identity orientation with translation (10, 20, 30).
    put32(matrix + 0x00u, floatBitsOf(1.f));
    put32(matrix + 0x14u, floatBitsOf(1.f));
    put32(matrix + 0x28u, floatBitsOf(1.f));
    put32(matrix + 0x30u, floatBitsOf(10.f));
    put32(matrix + 0x34u, floatBitsOf(20.f));
    put32(matrix + 0x38u, floatBitsOf(30.f));
    put32(matrix + 0x3Cu, floatBitsOf(1.f));
    put32(params + 0x14u, floatBitsOf(2.f));
    put32(params + 0x08u, 0u);

    // The probe callee sees an out-of-range mode and returns no slot. Its
    // table reads still have valid synthetic objects on every disc.
    put32(owner + 0x168u, 0u);
    put32(owner + 0x278u, floatBitsOf(1.f));
    put32(owner + 0x2D0u, floatBitsOf(1.f));
    put32(owner + 0x2E4u, floatBitsOf(1.f));
    put32(owner + 0x2F8u, floatBitsOf(1.f));
    put32(game + 0x00u, owner);
    put32(game + 0x174u, owner);
    put32(game + 0x178u, owner);
    put32(game + 0x448u, 6u);
    put32(game + 0x450u, 6u);
    put32(game + 0x4F0u, 6u);
    put32(game + 0x54Cu, modeFlag ? 1u : 0u);
    put32(game + 0x5F0u, 0u);
    put32(game + 0x6A0u, 0u);
    put32(game + 0x764u, 0u);

    put32(kData_Ptr_Game_t200, game);
    put32(kData_Ptr_GameSystem_t196, game);
    put32(kData_Holder_t64, game);
    put32(kData_Ptr_HandleTable_C02999, 0u);
}

void noHitC02999(bool guest, bool modeFlag)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setupC02999(env, modeFlag);

    (void)invoke<&C02999>(env, guest, kAddr_C02999, gptr<void>(self), 0.25f);

    // From the listing: row 3 becomes the old point, and the transformed
    // [0,0,1,0] direction scaled by params+0x14 advances z by 2.
    GA2T_CHECK(get32(self + 0x68u) == floatBitsOf(10.f));
    GA2T_CHECK(get32(self + 0x6Cu) == floatBitsOf(20.f));
    GA2T_CHECK(get32(self + 0x70u) == floatBitsOf(30.f));
    GA2T_CHECK(get32(self + 0x74u) == floatBitsOf(10.f));
    GA2T_CHECK(get32(self + 0x78u) == floatBitsOf(20.f));
    GA2T_CHECK(get32(self + 0x7Cu) == floatBitsOf(32.f));
    GA2T_CHECK(get32(self + 0x84u) == floatBitsOf(1.f));
    GA2T_CHECK(get32(self + 0x8Cu) == 0u);
    GA2T_CHECK(stubs().seen.empty());
    if (guest)
        GA2T_CHECK(env.preserved());
}

void resetTimerDuringQueue(unsigned, R5900Context *)
{
    put32(self + 0x84u, floatBitsOf(0.5f));
}

void expireC02999(bool guest, bool modeFlag)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setupC02999(env, modeFlag);
    put32(self + 0x30u, 0x00400000u);
    put32(self + 0x84u, floatBitsOf(0.f));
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
    stubs().effect = &resetTimerDuringQueue;

    (void)invoke<&C02999>(env, guest, kAddr_C02999, gptr<void>(self), 0.25f);

    // The queue call's virtual notification changes +0x84. The listing reloads
    // that word after the call, so the final value is 0.5 - 0.25, not 0 - 0.25.
    GA2T_CHECK(get32(self + 0x84u) == floatBitsOf(0.25f));
    GA2T_CHECK(get32(queueTable + 0x1430u) == queueObject + 0x28u);
    GA2T_CHECK(get32(queueTable + 0x1434u) == queueObject + 0x28u);
    GA2T_CHECK(get32(queueTable + 0x1438u) == 1u);
    GA2T_CHECK(get32(queueObject + 0x3Cu) == 2u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        GA2T_CHECK(stubs().seen[0].a0 == queueObject);
        GA2T_CHECK(stubs().seen[0].a1 == stubAddress(0));
        GA2T_CHECK(stubs().seen[0].a2 == 0u);
    }
    GA2T_CHECK(get32(kData_Word_C00090_HandleTable_t131) == queueTable);
    if (guest)
        GA2T_CHECK(env.preserved());
}
void existingEffectC02999(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setupC02999(env, GA2_FAMILY_IS(A));
#if GA2_FAMILY_IS(A)
    constexpr uint32_t mode = 0x448, alive = 0x364, handle = 0x62C, scale = 0x7EC;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t mode = 0x4F0, list = 0x904, alive = 0x3EC, handle = 0x76C, scale = 0x964;
#else
    constexpr uint32_t mode = 0x450, list = 0x804, alive = 0x3BC, handle = 0x68C, scale = 0x85C;
#endif
    constexpr uint32_t slot = 0x950000, model = 0x9A0000, rows = 0x9A1000, indices = 0x9A2000;
    constexpr uint32_t record = 0x9A3000, object = 0x9A4000, bounds = 0x9A5000;
    put32(game + mode, 0u);
    put32(game + 0x17Cu, slot);
#if GA2_FAMILY_IS(A)
    // In the alternate probe mode, an owner in range 0 accepts a range-50 target.
    put32(slot + 0x168u, 50u);
    constexpr uint32_t center = slot + 0x180u;
#else
    constexpr uint32_t center = slot + 0x190u;
    *mem(game + list) = 1;
    *mem(game + list + 1u) = 0xFF;
    put32(slot + 0x16Cu, 1u);
    put32(slot + 0x168u, 1u);
#endif
    put32(slot + alive, 1u);
    put32(slot + handle, model);
    put32(model + 0x24u, rows);
    put32(model + 0x44u, indices);
    put32(indices, indices + 0x10u);
    put32(indices + 0x10u, 0u);
    put32(rows, record);
    put32(record + 4u, object);
    put32(object + 0x20u, bounds);
    put32(bounds + 0x24u, floatBitsOf(2.f));
    put32(slot + scale, floatBitsOf(0.5f));
    // Ray from (10,20,30) to (10,20,40), sphere centered at z=35 with radius 1.
    put32(params + 0x14u, floatBitsOf(10.f));
    put32(center + 0u, floatBitsOf(10.f));
    put32(center + 4u, floatBitsOf(20.f));
    put32(center + 8u, floatBitsOf(35.f));
    put32(center + 12u, floatBitsOf(1.f));
    put32(self + 0x90u, 0x00400000u);
    put32(kData_Word_EmptyHandle_C02999, 0xFFFFFFFFu);
    put32(kData_Ptr_HandleTable_C02999, queueTable);
    put32(queueTable + 4u, queueSlots);
    put32(queueTable + 8u, queueSlots + 4u);
    put32(queueTable + 0x14u, queueGenerations);
    put32(queueSlots, queueObject);
    put32(queueGenerations, 0x40u);

    (void)invoke<&C02999>(env, guest, kAddr_C02999, gptr<void>(self), 0.25f);
    GA2T_CHECK(get32(self + 0x7Cu) == floatBitsOf(34.f));
    GA2T_CHECK(get32(self + 0x90u) == 0x00400000u);
    GA2T_CHECK(get32(queueObject + 0x70u) == floatBitsOf(10.f));
    GA2T_CHECK(get32(queueObject + 0x74u) == floatBitsOf(20.f));
    GA2T_CHECK(get32(queueObject + 0x78u) == floatBitsOf(34.f));
    GA2T_CHECK(get32(self + 0x84u) == floatBitsOf(1.f));
    GA2T_CHECK(stubs().seen.empty());
    if (guest)
        GA2T_CHECK(env.preserved());
}
} // namespace

int runW427C02999()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        noHitC02999(guest, false);
        expireC02999(guest, false);
#if GA2_FAMILY_IS(A)
        noHitC02999(guest, true);
        expireC02999(guest, true);
#endif
        existingEffectC02999(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW427C02999);
} // namespace tests
GA2_END_DISC_NS
