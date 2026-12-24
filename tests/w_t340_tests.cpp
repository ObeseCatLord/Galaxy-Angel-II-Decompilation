// Synthetic scene claims and effect creation for t340.
#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t8.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t29.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, scene=0x910000u, child=0x920000u, owner=0x930000u,
    table=0x940000u, db=0x950000u, header=0x960000u, node=0x970000u,
    resource=0x980000u, entries=0x990000u, cache=0x9a0000u, image=0x9b0000u;
void str(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }
void setup(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
// One keyed record with an immediately selectable entry. Selection 3 must reach it.
void pickedTable(uint32_t key) {
    put32(table+4u,entries); put32(table+8u,entries+0x14u);
    put32(entries,key); put32(entries+8u,db); put32(entries+0xcu,db+0x18u);
    put32(db,0x1234u); put32(db+0xcu,header);
#if GA2_DISC_IS(EIGOU_1)
    put32(db+0x10u,header+0x24u);
    *mem(header+0x20u)=2u;
    put32(kData_Thresholds_C01799+12u,0u);
#else
    put32(db+0x10u,header+0x20u);
    *mem(header+0xfu)=2u;
    put32(kData_Table6_2e0260+12u,0u);
#endif
    put32(header+4u,0x11223344u); // ring lookup key must not match an empty slot
}
void checkPicked(uint32_t key) {
    GA2T_CHECK(get32(table+0x10u)==header && get32(table+0x20u)==0x11223344u);
    GA2T_CHECK(get32(table+0x24u)==key && get32(table+0x28u)==0x1234u);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(header+0x10u)==1u);
#else
    GA2T_CHECK(get32(header+0x14u)==1u);
#endif
}
void sceneClaim(Env &e,bool guest) {
    setup(e);
    put32(kData_FindTablePtr,table); // empty record table
#if GA2_FAMILY_IS(A)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t ownerSlot=0x2cca6cu, sceneSlot=0x2d3be8u, gate=0x8b40u,
        keys=0x2dff48u, words=0x5c54u;
#else
    constexpr uint32_t ownerSlot=0x2ce58cu, sceneSlot=0x2d56e8u, gate=0x8b48u,
        keys=0x2e1be8u, words=0x5c5cu;
#endif
    put32(ownerSlot,owner); put32(sceneSlot,scene); put32(scene+0x1cu,child);
    auto run=[&](uint64_t value) {
        invoke<&Game_ClaimCurrentSceneRecord_C06848>(e,guest,kAddr_Game_ClaimCurrentSceneRecord_C06848,
            gptr<void>(self),value);
    };
    put32(owner+0x670u,0xfeedbeefu);
    put32(self+0x620u,0xffffffffu); run(0x1122334455667788ull);
    GA2T_CHECK(get32(owner+0x670u)==0xfeedbeefu);
    put32(self+0x620u,0u); run(0x1122334455667788ull);
    GA2T_CHECK(get32(owner+0x670u)==0xfeedbeefu); // owner disabled
    put32(owner+0x6f0u,1u); run(0x1122334455667788ull);
    GA2T_CHECK(get32(owner+0x670u)==0xfeedbeefu); // scene gate closed
    *mem(child+gate)=1u;
    run(0x1122334455667788ull);
    GA2T_CHECK(get32(owner+0x670u)==0x55667788u);
    put32(self+0x620u,1u); put32(keys+4u,0u); put32(child+words,0x80000055u);
    run(0xfedcba9876543210ull);
    GA2T_CHECK(get32(owner+0x674u)==0x76543210u && get32(owner+0x670u)==0x55667788u);
    pickedTable(1u); put32(child+words,3u);
    run(0u); // value is the record index, selection is read from the scene
    GA2T_CHECK(get32(owner+0x674u)==0u);
    checkPicked(1u);
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t sceneSlot=0x2fe2e8u, gate=0xae9cu, enabled=0xd80u, saved=0xc70u,
        state=0x760u, words=0x30b788u, childWords=0x769cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sceneSlot=0x2f01e8u, gate=0x9d89u, enabled=0xb94u, saved=0xb04u,
        state=0x680u, words=0x2fd1a8u, childWords=0x7324u;
#else
    constexpr uint32_t sceneSlot=0x2f12a8u, gate=0x9d8du, enabled=0xb94u, saved=0xb04u,
        state=0x680u, words=0x2fe5d8u, childWords=0x7328u;
#endif
    put32(sceneSlot,scene); put32(scene+0x1cu,child); put32(self+saved,0xfeedbeefu);
    auto run=[&](int64_t index,uint64_t value) {
        invoke<&Game_ClaimPostEffectSceneRecord_C01722>(e,guest,kAddr_Game_ClaimPostEffectSceneRecord_C01722,
            gptr<void>(self),index,value);
    };
    run(0,0x1122334455667788ull);
    GA2T_CHECK(get32(self+saved)==0xfeedbeefu);
    put32(self+enabled,1u); *mem(child+gate)=1u;
    run(-1,0x1122334455667788ull); GA2T_CHECK(get32(self+saved)==0xfeedbeefu);
    *mem(child+gate)=0u; run(0,0x1122334455667788ull); GA2T_CHECK(get32(self+saved)==0xfeedbeefu);
    *mem(child+gate)=1u;
    put32(self+0x17cu,node); put32(node+state,0u); put32(node+0x170u,1u);
    put32(words+4u,0u); put32(child+childWords,0x80000055u);
    run(0,0x1122334455667788ull);
    GA2T_CHECK(get32(self+saved)==0x55667788u);
    run(1,0xfedcba9876543210ull); // no matching entry
    GA2T_CHECK(get32(self+saved+4u)==0x76543210u);
    pickedTable(1u); put32(node+state,1u); put32(child+childWords,3u);
    run(1,0u);
    GA2T_CHECK(get32(self+saved+4u)==0u);
    checkPicked(1u);
#endif
    GA2T_CHECK(!guest || e.preserved());
}
void effect(Env &e,bool guest) {
    setup(e);
    // A one-node resource tree, one string entry and a resident empty image.
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    put32(db+8u,header); put32(header+4u,node);
    put32(node+8u,0u); put32(node+0xcu,0u); put32(node+0x10u,5u); put32(node+0x14u,resource);
    put32(resource+0x144u,entries); put32(resource+0x148u,entries+0x2cu);
    put32(entries,0u); str(entries+4u,"item");
    str(kData_DataObj_2e43f0,"pre");
    constexpr uint32_t heaps[]{0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
    constexpr uint32_t alloc[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    put32(heaps[GA2_DISC],cache); put32(cache,cache); put32(cache+4u,cache);
    put32(cache+0x78u,image+0x88u); put32(cache+0x7cu,image+0x88u);
    put32(image+0x88u,cache+0x78u); put32(image+0x8cu,cache+0x78u);
    str(image,"preitem"); put32(image+0x80u,0x20u); put32(image+0x84u,0u);
    put32(image+0x90u,0u); put32(image+0x94u,0u); put32(image+0xc8u,0x20u);
    seedHeap(alloc[GA2_DISC],0xb00000u,0x40000u);
#if GA2_FAMILY_IS(A)
    auto run=[&](uint64_t key,uint64_t flags) {
        return invoke<&Game_CreateModelEffect_C07194>(e,guest,kAddr_Game_CreateModelEffect_C07194,key,flags);
    };
    // Empty string table returns null without allocating an effect.
    put32(resource+0x148u,entries); GA2T_CHECK(run(5u,0u)==0u);
    put32(resource+0x148u,entries+0x2cu);
    const uint32_t p=static_cast<uint32_t>(run(0x100000005ull,0x4000u));
    GA2T_CHECK(p!=0u && (get32(p)&4u)!=0u && get32(p+4u)!=0u);
    const uint32_t q=static_cast<uint32_t>(run(5u,0u));
    GA2T_CHECK(q!=0u && q!=p && (get32(q)&4u)==0u);
#else
    auto run=[&](uint64_t key,uint64_t flags) {
        return invoke<&Game_CreateAdvEffect_C03407>(e,guest,kAddr_Game_CreateAdvEffect_C03407,key,flags);
    };
    GA2T_CHECK(run(6u,0u)==0u);
    put32(resource+0x148u,entries); GA2T_CHECK(run(5u,0u)==0u);
    put32(resource+0x148u,entries+0x2cu);
    const uint32_t p=static_cast<uint32_t>(run(0x100000005ull,0xb0000u));
    GA2T_CHECK(p!=0u && (get32(p)&0x0eu)==0x0eu && (get32(p)&0x10u)==0u && get32(p+4u)!=0u);
    GA2T_CHECK(get32(p+0xacu)==0u);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t transition=static_cast<uint32_t>(run(5u,0x2000000u));
    GA2T_CHECK(transition!=0u && (get32(transition)&0x20u)!=0u);
#endif
    const uint32_t q=static_cast<uint32_t>(run(5u,0x140000u));
    GA2T_CHECK(q!=0u && q!=p && (get32(q)&0x18u)==0x18u && (get32(q)&2u)==0u && get32(q+0xacu)==1u);
    const uint32_t r=static_cast<uint32_t>(run(5u,0u));
    GA2T_CHECK(r!=0u && (get32(r)&0x3eu)==0u);
#endif
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW340Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env e; if(e.ok) sceneClaim(e,guest); }
        { Env e; if(e.ok) effect(e,guest); }
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW340Functions);
}
GA2_END_DISC_NS
