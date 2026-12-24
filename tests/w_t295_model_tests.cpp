// t295: synthetic model selection and collision block tests.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t181_support.h"
#include "w_t295_data_support.h"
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
void seedModel295(Env &env)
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

void collision295(bool guest)
{
    for (uint32_t length : {0x10u, 0x50u, 0xd0u})
    {
        Env env;
        if (!env.ok) return;
        env.prepare();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        // A rejected path leaves the buffer zero; the original still reads its headers.
        constexpr uint32_t path = 0x950000u, out = 0x951000u;
        std::memcpy(mem(path), "dir/", 5u);
        put32(4u, 0x40u);
        put32(0x44u, length);
        std::memset(mem(out), 0x55, 0x10u);
        (void)invoke<&Game_LoadModelCol_C01787>(env, guest, kAddr_Game_LoadModelCol_C01787,
            gptr<void>(out), gptr<const char>(path));
        GA2T_CHECK(get32(out) == 0u && get32(out + 4u) == 0x10u);
        GA2T_CHECK(get32(out + 8u) == 0x50u && get32(out + 0xcu) == (length - 0x10u) / 64u);
    }
}
void loadedCollision295(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t heap = 0x2b6420u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t heap = 0x2d2920u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t heap = 0x2b7f20u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t heap = 0x2e09a0u;
#else
    constexpr uint32_t heap = 0x2d39a0u;
#endif
    seedHeap(heap, 0xb00000u);
    t295test::namedFile();
    constexpr uint32_t out = 0x950000u;
    (void)invoke<&Game_LoadModelCol_C01787>(env, guest, kAddr_Game_LoadModelCol_C01787,
        gptr<void>(out), gptr<const char>(t295test::path));
    const uint32_t buffer = get32(out);
    GA2T_CHECK(buffer != 0u);
    if (buffer != 0u)
    {
        GA2T_CHECK(get32(out + 4u) == buffer + 0x10u);
        GA2T_CHECK(get32(out + 8u) == buffer + 0x110u);
        GA2T_CHECK(get32(out + 0xcu) == 2u);
        GA2T_CHECK(get32(buffer + 0x104u) == 0x90u);
    }
}
#if !GA2_FAMILY_IS(A)
void select295(bool guest)
{
    for (unsigned test = 0; test < 3u; ++test)
    {
        Env env;
        if (!env.ok) return;
        seedModel295(env);
#if GA2_FAMILY_IS(C)
        constexpr uint32_t check = 0x5fcu, peer = 0x764u, subOff = 0x764u;
#else
        constexpr uint32_t check = 0x554u, peer = 0x684u, subOff = 0x684u;
#endif
        // Equal system word, unequal ordinary object, unequal special object.
        put32(system + check, test == 0u ? 1u : 2u);
        put32(input + 0x16cu, test == 2u ? 1u : 0u);
        constexpr uint32_t child = 0xa40000u, table = 0xa41000u, result = 0xa42000u;
        put32(input + peer, child);
        put32(input + subOff, child);
        put32(child, table);
        put32(table + 0x60u, 0u);
        put32(table + 0x64u, stubAddress(0));
        put32(table + 0x78u, 0u);
        put32(table + 0x7cu, stubAddress(0));
        put32(models + 0x9cu, desc);
        put32(0u, 0u);
        stubs().reset();
        stubs().results[0] = {test == 2u ? matrix : result};
        const uint32_t obj = static_cast<uint32_t>(invoke<&Game_SelectModelForObject_C02228>(
            env, guest, kAddr_Game_SelectModelForObject_C02228, gptr<void>(input)));
        GA2T_CHECK(obj != 0u);
        if (obj != 0u)
        {
            GA2T_CHECK(get32(obj + 0x64u) != 0u);
            GA2T_CHECK(get32(obj + 0x68u) == input);
            GA2T_CHECK(get32(obj + 0x6cu) == (test == 2u ? 0u : 6u));
        }
    }
}
#endif
int runW295Model()
{
    for (unsigned mode = 0; mode < 2u; ++mode)
    {
        collision295(mode != 0u);
        loadedCollision295(mode != 0u);
#if !GA2_FAMILY_IS(A)
        select295(mode != 0u);
#endif
    }
    return 0;
}
GA2T_REGISTER(runW295Model);
}
}
GA2_END_DISC_NS
