// Synthetic menu and effect cases for t287.
#include "ga2/data_addr_wave_t6.h"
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

void seed287(Env &env)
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


#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t amount=0xbc, rate=0x2e0, debit=0x21c, count=0xd98;
#elif GA2_FAMILY_IS(B)
constexpr uint32_t amount=0xbc, rate=0x2cc, debit=0x210, count=0xc98;
#else
constexpr uint32_t amount=0x8c, rate=0x280, debit=0x1dc, count=0xac8;
#endif

void lists287(bool guest)
{
    Env env;
    if (!env.ok) return;
    seed287(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t listOff=0x340, indexed=0x9b0;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t listOff=0x3c4, indexed=0xba0;
#else
    constexpr uint32_t listOff=0x394, indexed=0xaa0;
#endif
    constexpr uint32_t entries=0x00908000, a=0x00909000, b=0x0090a000, end=0x0090b000;
    put32(self+listOff,entries);
    put32(entries,a); put32(entries+4,b); put32(entries+8,end);
    put32(a,1); put32(a+4,123); put32(b,1); put32(b+4,456); put32(end,2);
    auto timed=[&] { invoke<&Game_CreateTimedEffectsForList_C01938>(
        env,guest,kAddr_Game_CreateTimedEffectsForList_C01938,gptr<void>(self),gptr<void>(source),10.f,20.f); };
    timed();
    GA2T_CHECK(get32(self+count)==0); // no matching codes
    put32(a+4,9000); put32(b+4,9001);
    put32(self+debit,100); put32(self+rate,floatBitsOf(1.f));
    put32(a+amount,2); put32(b+amount,3);
    timed();
    GA2T_CHECK(get32(self+count)==2 && get32(self+debit)==95);

    put32(self+indexed+4,entries); put32(self+indexed+8,entries+8);
    put32(index,399); put32(a+0x48,0);
    auto dispatch=[&] { invoke<&Game_EmitIndexedCollisionEffect_C02055>(
        env,guest,kAddr_Game_EmitIndexedCollisionEffect_C02055,gptr<void>(self),gptr<void>(index)); };
    dispatch();
    put32(index,402); dispatch();
    put32(index,400); dispatch(); // present entry, inactive state
    put32(entries+4,0); put32(index,401); dispatch();
    GA2T_CHECK(get32(a+0x48)==0);
}

void menu287(bool guest)
{
    Env env;
    if (!env.ok) return;
    seed287(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t flags=0xa8;
#else
    constexpr uint32_t flags=0x198;
#endif
    auto update=[&](float dt) { invoke<&CSnapMenu_vfn_2>(env,guest,kAddr_CSnapMenu_vfn_2,gptr<void>(self),dt); };
    update(0.5f); // inactive
    put32(self+0x48,1); update(0.5f); // empty
    put32(self+0x50,1); put32(self+flags,2);
#if !GA2_FAMILY_IS(A)
    put32(self+0x11c,floatBitsOf(1.f)); put32(self+0x144,floatBitsOf(1.25f));
#endif
    update(0.5f); // enabled, no group
#if !GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(self+0x144)==floatBitsOf(0.25f));
    put32(self+0x11c,0); update(0.5f);
    GA2T_CHECK(get32(self+0x144)==0);
#endif
    GA2T_CHECK(get32(self+flags)==2);
    put32(self+0x4c,owner); put32(self+flags,3);
    update(0.f); // group present, no enabled children
    GA2T_CHECK(get32(self+flags)==3);
    constexpr uint32_t keys=0x0090c000, child=0x0090d000, vt=0x0090e000;
    put32(owner+0x48,keys); put32(owner,child); put32(child,vt);
    put32(vt+0x14,stubAddress(0)); put32(keys+6*4,0x1234);
#if GA2_FAMILY_IS(A)
    put32(self+0xb0,stubAddress(1));
#else
    put32(self+0x1a0,stubAddress(1));
    put32(self+0x3d0+6*4,1);
#endif
    stubs().reset(); stubs().results[0]={1};
    update(0.f);
    GA2T_CHECK(stubs().served[0]==1 && stubs().served[1]==2);
}

void moving287(bool guest)
{
    Env env;
    if (!env.ok) return;
    seed287(env);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t timeout=0x2cd038;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t timeout=0x2e95c0;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t timeout=0x2ceb58;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t timeout=0x2f7670;
#else
    constexpr uint32_t timeout=0x2ea670;
#endif
    put32(timeout,floatBitsOf(10.f));
    // Mode 4 uses +0x64 as the candidate; an absent candidate selects the reroll path.
    put32(self+0x48,4); put32(self+0x50,1);
    put32(self+0xfc,floatBitsOf(0.f));
    invoke<&Game_UpdateMovingEffect_C02019>(env,guest,kAddr_Game_UpdateMovingEffect_C02019,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x48)==7 && get32(self+0xfc)==floatBitsOf(0.5f));
    put32(timeout,floatBitsOf(0.75f)); put32(self+0x48,4);
    invoke<&Game_UpdateMovingEffect_C02019>(env,guest,kAddr_Game_UpdateMovingEffect_C02019,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x48)==7 && get32(self+0xfc)==floatBitsOf(0.75f));
}

#if !GA2_FAMILY_IS(A)
void mapped287(bool guest)
{
    Env env;
    if (!env.ok) return;
    seed287(env);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t limit=0x2e98c4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t limit=0x2f7974;
#else
    constexpr uint32_t limit=0x2ea974;
#endif
    constexpr uint32_t tags[]={0x1e,0x1a,0x1b,0x1c,0x1d,0x3b,0x40,0x41,0x1e};
    for(uint32_t i=0;i<9;++i) {
        seed287(env);
        constexpr uint32_t descs=0x00a90000, motions=0x00aa0000;
        for(uint32_t j=0;j<128;++j) {
            uint32_t d=descs+0x40*j, m=motions+0x40*j;
            put32(table+4*j,d); put32(d+0xc,clump); put32(d+0x1c,m);
            put32(m+0x10,0x5f544d41); put32(m+0x14,1);
        }
        // A one-bone model with zero-duration motion must finish on its first update.
        if (i == 7) {
            put32(kData_Word_2cf7a4, 0x30);
            put32(kData_Word_2cf78c, 0x40);
            put32(clump + 4, 0x00ab0000);
            put32(clump + 8, 1);
        }
        uint32_t word=i==8?0xffffffffu:i;
        put32(limit,0);
        uint32_t obj=static_cast<uint32_t>(invoke<&Game_CreateMappedModelEffect_C02462>(
            env,guest,kAddr_Game_CreateMappedModelEffect_C02462,gptr<void>(matrix),word,gptr<void>(0),uint32_t(17),2.f,2.f));
        GA2T_CHECK(obj!=0);
        if(obj) {
            GA2T_CHECK(get32(obj+0x84)==word && get32(obj+0x88)==17 && get32(obj+0x8c)==floatBitsOf(2.f));
            uint32_t model=get32(obj+0x64), anim=get32(model+4);
            GA2T_CHECK(get32(anim+0x1c)==motions+0x40*tags[i]);
            if (i == 7) {
                GA2T_CHECK(get32(anim) == 0);
                const uint32_t node = get32(model + 8);
                GA2T_CHECK(node != 0 && get32(get32(node + 4) + 0xb0) == floatBitsOf(1.f));
            }
        }
        GA2T_CHECK(get32(limit)==1);
    }
    put32(limit,100);
    GA2T_CHECK(invoke<&Game_CreateMappedModelEffect_C02462>(
        env,guest,kAddr_Game_CreateMappedModelEffect_C02462,gptr<void>(matrix),uint32_t(1),gptr<void>(0),uint32_t(17),2.f,2.f)==0);
}
#endif

#if GA2_FAMILY_IS(A)
void transformed287(bool guest)
{
    Env env;
    if (!env.ok) return;
    seed287(env);
    constexpr uint32_t row=0x0090c000;
    put32(source+4,9000); put32(source+0x20,floatBitsOf(2.f));
    for(uint32_t i=0;i<16;++i) put32(owner+0x710+4*i,i%5==0?floatBitsOf(1.f):0);
    put32(owner+0x984,row);
    put32(row+0xc0,floatBitsOf(1.f)); put32(row+0xc4,floatBitsOf(2.f)); put32(row+0xc8,floatBitsOf(3.f));
    put32(source+0x28,2); put32(owner+0x280,floatBitsOf(1.f)); put32(owner+0x1dc,100);
    invoke<&Game_CreateTransformedBudgetEffect_C06938>(
        env,guest,kAddr_Game_CreateTransformedBudgetEffect_C06938,gptr<void>(source),gptr<void>(owner));
    GA2T_CHECK(get32(owner+0x1dc)==98);
}
#endif
} // namespace
int runW287Functions()
{
    int before=counters().failures;
    for(bool guest : {false,true}) {
        lists287(guest); menu287(guest); moving287(guest);
#if !GA2_FAMILY_IS(A)
        mapped287(guest);
#else
        transformed287(guest);
#endif
    }
    return counters().failures-before;
}
GA2T_REGISTER(runW287Functions);
} // namespace tests
GA2_END_DISC_NS
