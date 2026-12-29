// Synthetic cache, camera, resource and unit cases for t319.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t181.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj=0x900000, path=0x910000, node=0x920000, data=0x930000,
    db=0x940000, heap=0x950000, block=0xb00000, list=0x960000, other=0x970000;
constexpr uint32_t dbSlot[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t lists[]={0x4e6598,0x504120,0x4e8218,0x5129a0,0x5055a0};
constexpr uint32_t count[]={0x2ccb20,0x2e9070,0x2ce640,0x2f7120,0x2ea120};
constexpr uint32_t manager[]={0x2d3d80,0x2f0380,0x2d5880,0x2fe480,0x2f1440};
void setup(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void txt(uint32_t p,const char *s) { std::strcpy(reinterpret_cast<char *>(mem(p)),s); }
void named() {
    put32(kData_NodeList_7fb700,node+0x1c);
    put32(node+0x1c,kData_NodeList_7fb700);
    put32(node+0x18,4); txt(node+0x34,"ship"); txt(path,"dir/ship.agi");
}
void cacheCases(Env &e,bool guest) {
    setup(e);
    put32(obj+4,heap); put32(heap+0x78,node+0x88); put32(heap+0x7c,node+0x88);
    put32(node+0x88,heap+0x78); put32(node+0x8c,heap+0x78);
    put32(node+0x90,0); put32(node+0x94,0); txt(node,"bank"); txt(path,"bank");
    auto r=invoke<&Game_RequestFileCacheEntry_C03247>(e,guest,kAddr_Game_RequestFileCacheEntry_C03247,
        gptr<void>(obj),int32_t(1),gptr<const char>(path),9ull);
    GA2T_CHECK(r==1 && get32(node+0x94)==9 && (get32(node+0x90)&2));
    put32(node+0x90,1);
    r=invoke<&Game_RequestFileCacheEntry_C03247>(e,guest,kAddr_Game_RequestFileCacheEntry_C03247,
        gptr<void>(obj),int32_t(1),gptr<const char>(path),1ull);
    GA2T_CHECK(r==2 && get32(node+0x94)==1);
    GA2T_CHECK(!guest || e.preserved());
}
void textureCases(Env &e,bool guest) {
    setup(e); named();
    auto r=invoke<&Game_LoadCachedTexture_C03239>(e,guest,kAddr_Game_LoadCachedTexture_C03239,
        gptr<void>(obj),int32_t(0),gptr<const char>(path),0ull,1ull);
    GA2T_CHECK(r==node && get32(node+0x18)==5);
    std::memset(mem(path),'x',0x90); *mem(path+0x90)=0;
    r=invoke<&Game_LoadCachedTexture_C03239>(e,guest,kAddr_Game_LoadCachedTexture_C03239,
        gptr<void>(obj),int32_t(0),gptr<const char>(path),0ull,1ull);
    GA2T_CHECK(r==0 && get32(node+0x18)==5);
    txt(path,"dir/missing.agi"); put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
    put32(obj,heap); put32(heap+0x78,heap+0x78); put32(heap+0x7c,heap+0x78);
    r=invoke<&Game_LoadCachedTexture_C03239>(e,guest,kAddr_Game_LoadCachedTexture_C03239,
        gptr<void>(obj),int32_t(0),gptr<const char>(path),0ull,1ull);
    GA2T_CHECK(r==0);
    GA2T_CHECK(!guest || e.preserved());
}
void resourceCases(Env &e,bool guest) {
    setup(e); named();
    put32(dbSlot[GA2_DISC],db);
    const uint32_t a=db+0x14+0x38,b=db+0x14+0x70;
    put32(a+0x2c,data); put32(a+0x30,data+0x28);
    put32(b+0x2c,data+0x40); put32(b+0x30,data+0x68);
    txt(data,"dir/ship.agi"); txt(data+0x40,"dir/ship.agi");
    put32(obj+0x48,other);
    for(uint32_t i=0;i<4;++i) {
        put32(obj+0x54+4*i,other+0x100*i);
        put32(other+0x100*i+8,0); put32(other+0x100*i+0x28,0);
    }
    invoke<&Game_ChangeAdvResource_C03338>(e,guest,kAddr_Game_ChangeAdvResource_C03338,gptr<void>(obj),int32_t(0));
    GA2T_CHECK(get32(obj+0x64)==node && get32(obj+0x68)==node && get32(node+0x18)==10);
    for(uint32_t i=0;i<4;++i) GA2T_CHECK(get32(other+0x100*i+0x28)==node);
    GA2T_CHECK(get32(obj+0x6c)==0);
    GA2T_CHECK(!guest || e.preserved());
}
void cameraCases(Env &e,bool guest) {
    setup(e);
    put32(lists[GA2_DISC],list); put32(lists[GA2_DISC]+4,list+0x100);
    std::memset(mem(list),0,0x200);
    put32(list+4,data); put32(list+8,data+0x38);
    put32(list+0x104,other); put32(list+0x108,other+0x14);
    const uint32_t firstGuard=list+(GA2_FAMILY_IS(A) ? 5u : 6u)*0x10;
    const uint32_t secondGuard=list+0x150;
    for(uint32_t offset:{0u,0x10u}) {
        put32(firstGuard-offset+4,data); put32(firstGuard-offset+8,data+0x38);
        put32(secondGuard-offset+4,other); put32(secondGuard-offset+8,other+0x14);
    }
    put32(count[GA2_DISC],2); put32(manager[GA2_DISC],heap);
    invoke<&CSLGCamera_vfn_1>(e,guest,kAddr_CSLGCamera_vfn_1,gptr<void>(obj),0ull);
    GA2T_CHECK(get32(count[GA2_DISC])==1 && get32(list+8)==data && get32(list+0x108)==other);
    GA2T_CHECK(get32(firstGuard-8)==data && get32(firstGuard+8)==data+0x38);
    GA2T_CHECK(get32(secondGuard-8)==other && get32(secondGuard+8)==other+0x14);
    GA2T_CHECK(get32(obj+0xc8)!=0 && get32(obj+0xd0)!=0);
    GA2T_CHECK(!guest || e.preserved());
}
#if GA2_FAMILY_IS(A)
void unitCases(Env &e,bool guest) {
    setup(e); seedHeap(kData_Heap_t181,block,0x40000);
    std::memset(mem(obj),0,0xa00);
    invoke<&CUnit_Construct_C06839>(e,guest,kAddr_CUnit_Construct_C06839,gptr<void>(obj));
    GA2T_CHECK(get32(obj+0x48)==2 && get32(obj+0x168)==0xffffffffu);
    GA2T_CHECK(get32(obj+0x938)!=0 && get32(obj+0x93c)!=0 && get32(obj+0x938)!=get32(obj+0x93c));
    GA2T_CHECK(get32(obj+0x7e0)==0x3fb33333 && get32(obj+0x7e4)==0x42480000);
    GA2T_CHECK(get32(obj+0x710)==0x3f800000 && get32(obj+0x7cc)==0x3f800000);
    GA2T_CHECK(!guest || e.preserved());
}
void stepCases(Env &e,bool guest) {
    setup(e); std::memset(mem(obj),0,0x900); std::memset(mem(data),0,0x800);
    put32(path,0); put32(path+4,0); put32(path+8,0); put32(path+0xc,6); put32(path+0x10,0);
    auto run=[&]() { invoke<&Game_StepUnitEntry_C06808>(e,guest,kAddr_Game_StepUnitEntry_C06808,
        gptr<void>(obj),gptr<int32_t>(path)); };
    run(); // no entry
    put32(obj+0x174,data); put32(data+0x364,1); put32(data+0x1ec,1);
    put32(data+0x1e4,10); put32(data+0x1e8,2); put32(data+0x298,0x3f000000);
    put32(obj+0x564,4); put32(obj+0x54c,1); put32(obj+0x544,9);
    put32(data+0x4b0,123);
    run();
    GA2T_CHECK(get32(data+0x1e8)==7 && get32(data+0x374)==1 && get32(data+0x4b0)==0);
    put32(data+0x1e8,20); put32(obj+0x54c,0); run();
    GA2T_CHECK(get32(data+0x1e8)==10);
    constexpr uint32_t systems[]={0x2cca6c,0,0x2ce58c,0,0};
    constexpr uint32_t sys=0x980000, selected=0x981000;
    std::memset(mem(sys),0,0x600); std::memset(mem(selected),0,0x700);
    put32(systems[GA2_DISC],sys); put32(sys+0x174,selected);
    put32(obj+0x178,other); put32(other+0x364,1); put32(other+0x618,4);
    put32(path+4,4); put32(path+8,1); put32(data+0x168,7);
    put32(data+0x284,0x3f000000); put32(data+0x1d0,8); put32(data+0x614,3);
    put32(obj+0x54c,1); run();
    GA2T_CHECK(get32(data+0x1d0)==6 && get32(data+0x614)==5 && get32(other+0x618)==6);
    GA2T_CHECK(get32(data+0x378)==1 && get32(data+0x4b4)==0);

    // The queue holder has state zero. The manager selects queue two.
    // Their distances to the target differ, and neither is in range for allocation.
    constexpr uint32_t holders[]={0x2b6640,0,0x2b8140,0,0};
    constexpr uint32_t tables[]={0x2ccb30,0,0x2ce650,0,0};
    constexpr uint32_t pending[]={0x2ccb18,0,0x2ce638,0,0};
    constexpr uint32_t holder=0x982000, queues=0x983000, child=0x984000;
    std::memset(mem(holder),0,0x3000);
    put32(obj+0x544,1); put32(obj+0x448,2); put32(obj+0x6fc,child);
    put32(obj+0x54c,0); put32(data+0x168,1); put32(path+4,0);
    put32(sys+0x448,2); put32(holders[GA2_DISC],holder); put32(holder+0xc,queues);
    put32(queues,queues+0x100); put32(queues+8,queues+0x200);
    put32(queues+0x190,0x41000000); // queue zero, distance 8
    put32(queues+0x290,0x40400000); put32(queues+0x294,0x40800000);
    std::memset(mem(data+0x180),0,16);
    const uint32_t pair=tables[GA2_DISC]+(4*6+2)*8;
    put32(pair,1); put32(pair+4,0);
    put32(pending[GA2_DISC],0); put32(pending[GA2_DISC]+4,0);
    put32(lists[GA2_DISC],queues+0x400);
    e.ctx.vu0_q=0.f;
    run();
    GA2T_CHECK(get32(child+0x164)==1 && get32(child+0x184)==0x3e23d70a);
    GA2T_CHECK(e.ctx.vu0_q==5.f);
    GA2T_CHECK(get32(pending[GA2_DISC])==0);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
}
int runW319Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env e; if(e.ok) cacheCases(e,guest); }
        { Env e; if(e.ok) textureCases(e,guest); }
        { Env e; if(e.ok) resourceCases(e,guest); }
        { Env e; if(e.ok) cameraCases(e,guest); }
#if GA2_FAMILY_IS(A)
        { Env e; if(e.ok) unitCases(e,guest); }
        { Env e; if(e.ok) stepCases(e,guest); }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW319Functions);
}
GA2_END_DISC_NS
