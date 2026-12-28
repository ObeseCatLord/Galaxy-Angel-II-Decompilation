// Synthetic scene and effect cases for t276.
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2gen.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::t115test;
using ::ga2::gptr;
namespace
{
constexpr uint32_t self = 0x00900000, owner = 0x00902000, source = 0x00904000, index = 0x00906000;
constexpr uint32_t mgr = 0x00a60000, table = 0x00a68000, desc = 0x00a70000, clump = 0x00a71000, motion = 0x00a72000,
                   matrix = 0x00a74000, objects = 0x00810000, atoms = 0x00820000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t gameWord = 0x2cca6c, bankWord = 0x2ccfac, voiceStatus = 0x2cca6c, budget = 0x2cd120;
constexpr uint32_t sceneCode = 0x153730, pair = 0x1fc, flags = 0xa8, slot = 0xb8, pools = 0x5c0, models = 0x5b4;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t gameWord = 0x2e8fbc, bankWord = 0x2e952c, voiceStatus = 0x2e8fbc, budget = 0x2e96a8;
constexpr uint32_t sceneCode = 0x157650, pair = 0x200, flags = 0x198, slot = 0x1a8, pools = 0x670, models = 0x664;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t gameWord = 0x2ce58c, bankWord = 0x2ceacc, voiceStatus = 0x2ce58c, budget = 0x2cec40;
constexpr uint32_t sceneCode = 0x154020, pair = 0x1fc, flags = 0xa8, slot = 0xb8, pools = 0x5c0, models = 0x5b4;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gameWord = 0x2f7070, bankWord = 0x2f75dc, voiceStatus = 0x2f7070, budget = 0x2f7758;
constexpr uint32_t sceneCode = 0x159600, pair = 0x260, flags = 0x198, slot = 0x1a8, pools = 0x734, models = 0x728;
#else
constexpr uint32_t gameWord = 0x2ea06c, bankWord = 0x2ea5dc, voiceStatus = 0x2ea06c, budget = 0x2ea758;
constexpr uint32_t sceneCode = 0x1584c0, pair = 0x200, flags = 0x198, slot = 0x1a8, pools = 0x670, models = 0x664;
#endif

void seed276(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    t181test::seedDefaultHeap();
    constexpr uint32_t hp = 0x00700000, slots = 0x00702000, tags = 0x00702100, free = 0x00702200;
    constexpr uint32_t holder = 0x00703000, list = 0x00704000, sentinel = 0x00705000;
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
    put32(kData_Ptr_HandleTables_t105, hp);
    put32(kData_Word_NoSlotHandle_t175, 0x0badc0de);
    put32(kData_Ptr_SceneHolder_t195, holder);
    put32(kData_Word_C01905, holder);
    put32(holder + 4, list);
    put32(list + 0x2c, sentinel);
    put32(sentinel, sentinel);
    put32(sentinel + 4, sentinel);
    put32(gameWord, mgr);
    put32(bankWord, 0x00a78000);
    put32(mgr + models, table);
    for (uint32_t i = 0; i < 128; ++i)
        put32(table + 4 * i, desc);
    put32(desc + 0xc, clump);
    put32(desc + 0x1c, motion);
    put32(motion + 0x10, 0x5f544d41);
    put32(motion + 0x14, 1);
    AxlFixedMemPool_Init(gptr<void>(mgr + pools), objects, 0x2000, 0x400);
    AxlFixedMemPool_Init(gptr<void>(mgr + pools + 0x18), atoms, 0x2000, 0x800);
    for (uint32_t i = 0; i < 16; ++i)
        put32(matrix + 4 * i, i % 5 == 0 ? 0x3f800000u : 0u);
}

void transitions276(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    seed276(env);
    put32(self + 8, owner);
    invoke<&Game_BeginPostEffect_C01359>(env, guest, kAddr_Game_BeginPostEffect_C01359, gptr<void>(self));
    GA2T_CHECK(get32(self + 0x10) ==
#if GA2_DISC_IS(EIGOU_1)
               0x73u
#else
               0x40u
#endif
    );
    GA2T_CHECK(get32(owner + pair) == sceneCode && get32(owner + pair + 4) == self);
    seed276(env);
    put32(self + flags, 1);
    invoke<&Game_StartPostEffect_C01485>(env, guest, kAddr_Game_StartPostEffect_C01485, gptr<void>(self));
    GA2T_CHECK(get32(self + flags) == 1);
    // Busy voice slots prevent an audio allocation; the CG object is a simple kind 0.
    seed276(env);
    constexpr uint32_t vm = 0x00a80000, busy = 0x00a81000;
    put32(kData_Word_VoiceManager_t227, vm);
    for (uint32_t i = 0; i < 24; ++i)
        put32(vm + 8 + 4 * i, busy);
    put32(busy + 8, 1);
    put32(self + slot, source);
    put32(self + 0x48, owner);
    invoke<&Game_StartPostEffect_C01485>(env, guest, kAddr_Game_StartPostEffect_C01485, gptr<void>(self));
    GA2T_CHECK((get32(self + flags) & 1) == 1);
    GA2T_CHECK((get32(source + 0x10) & 0x20000001u) == 0x20000001u);
}

void collisions276(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    seed276(env);
    auto emit = [&]
    {
        invoke<&Game_EmitCollisionEffect_C02015>(env, guest, kAddr_Game_EmitCollisionEffect_C02015, gptr<void>(self),
                                                 gptr<void>(index));
    };
    emit(); // state not 2
    put32(self + 0x48, 2);
    put32(self + 0x54, owner);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kind = 0x354;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kind = 0x334;
#else
    constexpr uint32_t kind = 0x2f4;
#endif
    put32(owner + kind, 1);
    emit();
    GA2T_CHECK(get32(kData_Word_ObjSerial_t195) == 0);
    auto update = [&](float dt)
    {
        invoke<&Game_UpdateCollisionEffect_C02023>(env, guest, kAddr_Game_UpdateCollisionEffect_C02023,
                                                   gptr<void>(self), dt);
    };
    put32(self + 0x100, floatBitsOf(2.f));
    update(0.5f);
    GA2T_CHECK(get32(self + 0x100) == floatBitsOf(1.5f));
    put32(self + 0x48, 4);
    put32(self + 0x64, 0);
    update(2.f);
    GA2T_CHECK(get32(self + 0x100) == 0);
    // C02026 rejects the absent candidate, including at the exact boundary.
    put32(self + 0x100, 0);
    update(0.f);
    GA2T_CHECK(get32(self + 0x100) == 0);
}

void constructors276(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    seed276(env);
    put32(owner + 0x1dc, 100);
    put32(owner + 0x280, floatBitsOf(1.5f));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t amount = 0xbc, rate = 0x2e0, debit = 0x21c, count = 0xd98;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t amount = 0xbc, rate = 0x2cc, debit = 0x210, count = 0xc98;
#else
    constexpr uint32_t amount = 0x8c, rate = 0x280, debit = 0x1dc, count = 0xac8;
#endif
    put32(owner + debit, 100);
    put32(owner + rate, floatBitsOf(1.5f));
    put32(source + amount, 3);
    uint32_t obj = static_cast<uint32_t>(invoke<&Game_CreateTimedEffect_C02232>(
        env, guest, kAddr_Game_CreateTimedEffect_C02232, gptr<void>(owner), gptr<void>(source), 6.f, 4.f, 0.f, 4.f));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
        GA2T_CHECK(get32(obj + 0x94) == floatBitsOf(2.f) && get32(obj + 0x98) == 0);
        GA2T_CHECK(get32(owner + debit) == 96 && get32(owner + count) == 1);
        GA2T_CHECK(get32(obj + 0x8c) == owner && get32(obj + 0x90) == source);
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    seed276(env);
    env.ctx.f[20] = 17.f; // not the initial travel distance
    put32(source + 0x28, 11); // The budget owner is not the amount record.
    put32(owner + 0x28, 5);
    put32(source + 0x280, floatBitsOf(2.f));
    put32(source + 0x1dc, 40);
    obj = static_cast<uint32_t>(
        invoke<&Game_CreateBudgetEffect_C06930>(env, guest, kAddr_Game_CreateBudgetEffect_C06930, gptr<void>(source),
                                                owner, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
        GA2T_CHECK(get32(obj + 0x64) == floatBitsOf(1.f) && get32(obj + 0x7c) == floatBitsOf(4.f));
        GA2T_CHECK(get32(obj + 0x84) == floatBitsOf(6.f));
        GA2T_CHECK(get32(obj + 0x88) == 0u);
        GA2T_CHECK(get32(obj + 0x90) == owner);
        GA2T_CHECK(get32(source + 0x1dc) == 30);
    }
#endif
    seed276(env);
    obj = static_cast<uint32_t>(invoke<&Game_CreateModelEffect_C02474>(env, guest, kAddr_Game_CreateModelEffect_C02474,
                                                                       uint32_t(source), uint32_t(0x1234)));
    GA2T_CHECK(obj != 0);
    if (obj)
    {
        GA2T_CHECK(get32(obj + 0x68) == source && get32(obj + 0x6c) == 0x1234);
        GA2T_CHECK(get32(obj + 0x64) != 0 && get32(obj + 0x74) == 0);
    }
#if !GA2_FAMILY_IS(A)
    seed276(env);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t limit = 0x2e98c4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t limit = 0x2f7974;
#else
    constexpr uint32_t limit = 0x2ea974;
#endif
    auto random = [&]
    {
        return static_cast<uint32_t>(invoke<&Game_CreateRandomModelEffect_C02459>(
            env, guest, kAddr_Game_CreateRandomModelEffect_C02459, gptr<void>(matrix), uint32_t(7), int32_t(0),
            gptr<void>(0), uint32_t(11), 2.f, 2.f));
    };
    put32(limit, 100);
    GA2T_CHECK(random() == 0);
    put32(limit, 99);
    obj = random();
    GA2T_CHECK(obj != 0 && get32(limit) == 100);
    if (obj)
    {
        GA2T_CHECK(get32(obj + 0x84) == 7 && get32(obj + 0x88) == 11);
        GA2T_CHECK(get32(obj + 0x8c) == floatBitsOf(2.f));
    }
#endif
}
} // namespace
int runW276Functions()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
    {
        transitions276(guest);
        collisions276(guest);
        constructors276(guest);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW276Functions);
} // namespace tests
GA2_END_DISC_NS
