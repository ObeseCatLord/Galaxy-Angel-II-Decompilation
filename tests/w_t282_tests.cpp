// Synthetic task constructor cases for t282.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t input = 0x900000, matrix = 0x902000, range = 0x904000, link = 0x906000;
constexpr uint32_t system = 0xa00000, models = 0xa04000, desc = 0xa05000, clump = 0xa06000, motion = 0xa07000,
                   objects = 0xa10000, atoms = 0xa20000, bank = 0xa30000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sysWord = 0x2cca6c, root = 0x2b6640, bankWord = 0x2ccfac, tableWord = 0x2b64c0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sysWord = 0x2ce58c, root = 0x2b8140, bankWord = 0x2ceacc, tableWord = 0x2b7fc0;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sysWord = 0x2e8fbc, root = 0x2d2b40, bankWord = 0x2e952c, tableWord = 0x2d29c0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sysWord = 0x2f7070, root = 0x2e0bc0, bankWord = 0x2f75dc, tableWord = 0x2e0a40;
#else
constexpr uint32_t sysWord = 0x2ea06c, root = 0x2d3bc0, bankWord = 0x2ea5dc, tableWord = 0x2d3a40;
#endif
#if GA2_FAMILY_IS(A)
constexpr uint32_t pools = 0x5c0, status = 0x708;
#elif GA2_FAMILY_IS(C)
constexpr uint32_t pools = 0x734, status = 0xd98;
#else
constexpr uint32_t pools = 0x670, status = 0xbac;
#endif
void seed282(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if !GA2_FAMILY_IS(A)
    // Queueing a task calls the third virtual method through its guest table.
    GA2T_CHECK(env.scope.runtime.registerFunction(kAddr_CTaskBase_vfn_3,
        &::ga2::abi::callin<&CTaskBase_vfn_3,0u>));
    put32(kData_Vtbl_SlgObjA_t196+0x18u,0u);
    put32(kData_Vtbl_SlgObjA_t196+0x1cu,kAddr_CTaskBase_vfn_3);
#endif
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    t181test::seedDefaultHeap();
    constexpr uint32_t hp = 0x700000, slots = 0x702000, tags = 0x702100, free = 0x702200;
    put32(hp + 4, slots);
    put32(hp + 8, slots + 0x40);
    put32(hp + 0x14, tags);
    put32(hp + 0x18, tags + 0x40);
    put32(hp + 0x20, free);
    put32(hp + 0x24, free);
    put32(hp + 0x28, free + 0x40);
    put32(hp + 0x2c, free + 0x80);
    for (uint32_t i = 0; i < 16; ++i)
        put32(free + 4 * i, i);
    put32(root, 0x705000);
    put32(0x705000 + 4, 0x705100);
    put32(0x705100 + 0x2c, 0x706000);
    put32(0x706000, 0x706000);
    put32(0x706004, 0x706000);
    put32(sysWord, system);
    put32(bankWord, bank);
    const auto table = C00059(0x144c);
    Common_InitRaHandleTables_C00077(table);
    put32(tableWord, table.addr);
#if !GA2_FAMILY_IS(A)
#if GA2_FAMILY_IS(C)
    constexpr uint32_t modelOff = 0x728;
#else
    constexpr uint32_t modelOff = 0x664;
#endif
    put32(system + modelOff, models);
    put32(models, desc);
    put32(models + 0x184, desc);
#else
    put32(GA2_DISC_IS(ZETTAI) ? 0x838e70 : 0x83ab00, desc);
    put32(system + 0x5b4, models);
    put32(models + 0x98, desc);
    put32(models + 0x9c, desc);
#endif
    put32(desc + 0xc, clump);
    put32(desc + 0x1c, motion);
    put32(motion + 0x10, 0x5f544d41);
    put32(motion + 0x14, 1);
    AxlFixedMemPool_Init(gptr<void>(system + pools), objects, 0x2000, 0x400);
    AxlFixedMemPool_Init(gptr<void>(system + pools + 0x18), atoms, 0x2000, 0x800);
    for (uint32_t i = 0; i < 16; ++i)
        put32(matrix + 4 * i, i % 5 == 0 ? 0x3f800000u : 0);
    // Keep the linked-model callback disabled until its peer is explicitly installed.
    put32(input + 0x168, 1);
    put32(input + 0x14, 0x40000000u);
    put32(input + 0x2c, 0x40400000u);
    put32(input + 0x30, floatBitsOf(4.f));
    put32(input + 0x34, floatBitsOf(5.f));
}
// Set the active record's peer and result so C02339 selects the second position.
void select282()
{
    constexpr uint32_t record = 0x908000;
#if GA2_FAMILY_IS(A)
    put32(system + 0x544, 1);
    constexpr uint32_t check = 0x364, peer = 0x2fc, result = 0xaac;
#elif GA2_FAMILY_IS(C)
    put32(system + 0x5fc, 1);
    constexpr uint32_t check = 0x3ec, peer = 0x360, result = 0xd74;
#else
    put32(system + 0x554, 1);
    constexpr uint32_t check = 0x3bc, peer = 0x340, result = 0xc74;
#endif
#if GA2_FAMILY_IS(A)
    put32(system + 0x178, record);
#else
    put32(system + 0x17c, record);
#endif
    put32(record + check, 1);
    put32(record + peer, link);
    put32(link + check, 1);
    put32(record + result, 1);
    put32(system + status, 1);
}
void cases282(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    seed282(env);
#if GA2_FAMILY_IS(A)
    uint32_t obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionVoiceA_C06957>(env, guest, kAddr_Game_CreatePositionVoiceA_C06957, gptr<void>(input),
                                                  uint32_t(0), gptr<void>(link), gptr<void>(matrix), 2.f));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
        GA2T_CHECK(get32(obj + 0x64) == input && get32(obj + 0x80) == 0 && get32(obj + 0x84) == link);
        // The transform leaves the unshifted XYZ product in the vector accumulator.
        float acc[4];
        std::memcpy(acc, &env.ctx.vu0_acc, sizeof(acc));
        GA2T_CHECK(acc[0] == 0.f && acc[1] == 0.f && acc[2] == 2.f && acc[3] == 0.f);
        GA2T_CHECK(get32(obj + 0x9c) == floatBitsOf(2.f));
        GA2T_CHECK(get32(get32(obj + 0x60) + 0x24) == obj);
    }
    seed282(env);
    select282();
    obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionVoiceA_C06957>(env, guest, kAddr_Game_CreatePositionVoiceA_C06957, gptr<void>(input),
                                                  link, gptr<void>(link), gptr<void>(matrix), 2.f));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
        GA2T_CHECK((get32(obj + 0x3c) & 1) != 0);
        GA2T_CHECK(get32(obj + 0x7c) == floatBitsOf(3.f));
        GA2T_CHECK(get32(input + 0x2c) == floatBitsOf(3.f));
    }
    seed282(env);
    put32(range + 0x168, 10);
    put32(range + 0x680, floatBitsOf(2.f));
    obj = static_cast<uint32_t>(invoke<&Game_CreateRandomVoice_C06962>(
        env, guest, kAddr_Game_CreateRandomVoice_C06962, gptr<void>(input), uint32_t(0), gptr<void>(range), uint32_t(0),
        1.f, 2.f, 3.f, 4.f, 5.f, 6.f));
    GA2T_CHECK(obj != 0);
    if (obj)
        for (uint32_t off : {0xc4u, 0xc8u, 0xccu})
            GA2T_CHECK(get32(obj + off) == floatBitsOf(2.f) || get32(obj + off) == floatBitsOf(-2.f));
    seed282(env);
    obj = static_cast<uint32_t>(invoke<&Game_CreateRandomVoice_C06962>(
        env, guest, kAddr_Game_CreateRandomVoice_C06962, gptr<void>(input), uint32_t(0), gptr<void>(range), uint32_t(1),
        1.f, 2.f, 3.f, 4.f, 5.f, 6.f));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
        GA2T_CHECK(get32(obj + 0x70) == floatBitsOf(1.f) && get32(obj + 0x98) == floatBitsOf(6.f));
        GA2T_CHECK(get32(obj + 0xc4) == 0 && get32(obj + 0xc8) == 0 && get32(obj + 0xcc) == 0);
    }
    seed282(env);
    obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionModelA_C06970>(env, guest, kAddr_Game_CreatePositionModelA_C06970, gptr<void>(input),
                                                  uint32_t(0), gptr<void>(link), gptr<void>(matrix), 2.f, 3.f));
    GA2T_CHECK(obj != 0);
    if (obj)
        GA2T_CHECK(get32(obj + 0x64) != 0 && get32(obj + 0xa0) == floatBitsOf(2.f) &&
                   get32(obj + 0xa8) == floatBitsOf(3.f));
    if (obj)
        GA2T_CHECK(get32(obj + 0x80) == floatBitsOf(2.f) && get32(obj + 0x8c) == 0);
    seed282(env);
    select282();
    obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionModelA_C06970>(env, guest, kAddr_Game_CreatePositionModelA_C06970, gptr<void>(input),
                                                  link, gptr<void>(link), gptr<void>(matrix), 2.f, 3.f));
    GA2T_CHECK(obj != 0);
    if (obj)
        GA2T_CHECK(get32(obj + 0x80) == floatBitsOf(3.f) && get32(obj + 0x8c) == floatBitsOf(4.f));
    seed282(env);
    obj = static_cast<uint32_t>(invoke<&Game_CreateRotatedModels_C07070>(
        env, guest, kAddr_Game_CreateRotatedModels_C07070, gptr<void>(matrix)));
    GA2T_CHECK(obj != 0);
    if (obj)
        GA2T_CHECK(get32(obj + 0x64) != 0 && get32(obj + 0x68) != 0 && get32(obj + 0xb0) == 0);
#else
    uint32_t obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionVoice_C02368>(env, guest, kAddr_Game_CreatePositionVoice_C02368, gptr<void>(input),
                                                 uint32_t(0), gptr<void>(link), gptr<void>(matrix), 2.f));
    GA2T_CHECK(obj != 0);
    if (obj)
        GA2T_CHECK(get32(obj + 0x64) == input && get32(obj + 0x80) == 0 && get32(obj + 0x84) == link &&
                   get32(obj + 0x9c) == floatBitsOf(2.f));
    seed282(env);
    select282();
    obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionVoice_C02368>(env, guest, kAddr_Game_CreatePositionVoice_C02368, gptr<void>(input),
                                                 link, gptr<void>(link), gptr<void>(matrix), 2.f));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
        GA2T_CHECK((get32(obj + 0x3c) & 1) != 0);
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(obj + 0x7c) == floatBitsOf(4.f));
#else
        GA2T_CHECK(get32(obj + 0x7c) == floatBitsOf(3.f));
#endif
        GA2T_CHECK(get32(input + 0x2c) == floatBitsOf(3.f));
    }
    seed282(env);
    obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionModel_C02394>(env, guest, kAddr_Game_CreatePositionModel_C02394, gptr<void>(input),
                                                 uint32_t(0), gptr<void>(link), gptr<void>(matrix), 2.f, 3.f));
    GA2T_CHECK(obj != 0);
    if (obj)
        GA2T_CHECK(get32(obj + 0x64) != 0 && get32(obj + 0xa0) == floatBitsOf(2.f) &&
                   get32(obj + 0xa8) == floatBitsOf(3.f));
    seed282(env);
    select282();
    obj = static_cast<uint32_t>(
        invoke<&Game_CreatePositionModel_C02394>(env, guest, kAddr_Game_CreatePositionModel_C02394, gptr<void>(input),
                                                 link, gptr<void>(link), gptr<void>(matrix), 2.f, 3.f));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(obj + 0x80) == floatBitsOf(5.f));
#else
        GA2T_CHECK(get32(obj + 0x80) == floatBitsOf(4.f));
#endif
        GA2T_CHECK(get32(input + 0x30) == floatBitsOf(4.f));
    }
    seed282(env);
    obj = static_cast<uint32_t>(
        invoke<&Game_CreateLinkedModel_C02415>(env, guest, kAddr_Game_CreateLinkedModel_C02415, gptr<void>(input)));
    GA2T_CHECK(obj != 0);
    if (obj)
        GA2T_CHECK(get32(obj + 0x64) != 0 && get32(obj + 0x68) == input && get32(obj + 0x6c) == 6);
    seed282(env);
    put32(system + pools + 0xc, 0); // Exhaust the model object pool.
    obj = static_cast<uint32_t>(
        invoke<&Game_CreateLinkedModel_C02415>(env, guest, kAddr_Game_CreateLinkedModel_C02415, gptr<void>(input)));
    GA2T_CHECK(obj != 0);
    if (obj)
        GA2T_CHECK(get32(obj + 0x64) == 0);
    seed282(env);
#if GA2_FAMILY_IS(C)
    constexpr uint32_t peerOff = 0x764;
#else
    constexpr uint32_t peerOff = 0x684;
#endif
    constexpr uint32_t peer = 0x909000, table = 0x90a000, resultWord = 0x90b000;
    put32(system +
#if GA2_FAMILY_IS(C)
          0x5fc,
#else
          0x554,
#endif
          1); // Match input + 0x168 to enter the callback branch.
    put32(input + peerOff, peer);
    put32(peer, table);
    put32(table + 0x64, stubAddress(0));
    put32(resultWord, 1);
    stubs().reset();
    stubs().results[0] = {resultWord, resultWord};
    obj = static_cast<uint32_t>(
        invoke<&Game_CreateLinkedModel_C02415>(env, guest, kAddr_Game_CreateLinkedModel_C02415, gptr<void>(input)));
    GA2T_CHECK(obj != 0 && get32(resultWord) == 0);
    GA2T_CHECK(stubs().seen.size() == 2);
    if (stubs().seen.size() == 2)
        GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == peer &&
                   static_cast<uint32_t>(stubs().seen[1].a0) == peer);
#endif
}
} // namespace
int runW282()
{
    const int before = counters().failures;
    const ::ga2::Env saved = ::ga2::g_env;
    for (bool guest : {false, true})
        cases282(guest);
    ::ga2::g_env = saved;
    return counters().failures - before;
}
GA2T_REGISTER(runW282);
} // namespace tests
GA2_END_DISC_NS
