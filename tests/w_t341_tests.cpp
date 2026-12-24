// Synthetic scene selection and transition cases for t341.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t scene=0x910000, child=0x920000, self=0x940000, list=0x950000,
    fixed=0x960000, part=0x970000, blend=0x980000, db=0x990000,
    root=0x9a0000, entry=0x9b0000, record=0x9c0000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t dbs[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t words[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
void boot341(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void classify341(bool guest) {
#if !GA2_FAMILY_IS(A)
    Env env; if(!env.ok) return;
    boot341(env);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    constexpr uint32_t keys[]{0,0x2fd1a8,0,0x30b788,0x2fe5d8};
    put32(keys[GA2_DISC]+4,9);
    auto run=[&](int32_t index) {
        return invoke<&Game_ClassifySceneWord_C01674>(env,guest,kAddr_Game_ClassifySceneWord_C01674,gptr<void>(0),index);
    };
    GA2T_CHECK(run(-1)==0 && run(0)==0 && run(7)==0);
    for(uint32_t value:{0u,1u,3u,4u,0xffffffffu}) {
        put32(child+words[GA2_DISC]+36,value);
        const uint32_t expected=value==0 || value==0xffffffffu?2u:value>=4?1u:0u;
        GA2T_CHECK(run(1)==expected);
    }
    GA2T_CHECK(!guest || env.preserved());
#else
    (void)guest;
#endif
}
void advance341(bool guest) {
    Env env; if(!env.ok) return;
    boot341(env);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t idx=0x88,count=0x7c,items=0x80,constant=0x84,clear=0x4c,other=0x6c,blendSlot=0x2b68f4;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t idx=0x88,count=0x7c,items=0x80,constant=0x84,clear=0x50,other=0x6c,blendSlot=0x2b83f4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t idx=0xac,count=0xa0,items=0xa4,constant=0xa8,clear=0x70,other=0x8c,blendSlot=0x2e0e74;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t idx=0xc4,count=0xb8,items=0xbc,constant=0xc0,clear=0x88,other=0xa4,blendSlot=0x2d3e74;
#else
    constexpr uint32_t idx=0xc4,count=0xb8,items=0xbc,constant=0xc0,clear=0x88,other=0xa4,blendSlot=0x2d2df4;
#endif
    put32(self+idx,0xffffffffu); put32(self+count,3); put32(self+items,list);
    put32(self+constant,fixed); put32(list,part); put32(list+4,part+0x80);
    put32(blendSlot,blend); put32(self+clear,17); put32(self+other,19);
    auto run=[&] { invoke<&Game_AdvanceVisiblePart_C01009>(env,guest,kAddr_Game_AdvanceVisiblePart_C01009,gptr<void>(self)); };
    run();
    GA2T_CHECK(get32(self+idx)==0 && (get32(fixed+0x10)&0x20000000u)!=0 && (get32(part+0x10)&0x20000000u)!=0);
    GA2T_CHECK(get32(self+clear)==0 && get32(self+other)==0 && get32(blend+8)==0x80000000u);
    run();
    GA2T_CHECK(get32(self+idx)==1 && (get32(part+0x10)&0x20000000u)==0);
    GA2T_CHECK((get32(part+0x90)&0x20000000u)!=0 && get32(blend+8)==0x80e3e3e3u);
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t gate=GA2_DISC_IS(EIGOU_1)?0x2e7594:0x2da59c;
    constexpr uint32_t slot=GA2_DISC_IS(EIGOU_1)?0x2e0bc0:0x2d3bc0;
    put32(gate,0); put32(slot,list+0x100); put32(list+0x100,self+0x100);
    put32(self+0x134,list+0x200); put16(list+0x210,0xfff8); put32(list+0x214,stubAddress(0));
    put32(self+count,2);
    run();
    GA2T_CHECK(get32(self+idx)==2 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) {
        const auto &call=stubs().seen[0];
        GA2T_CHECK(call.a0==self+0xf8 && call.a1==2 && call.a2==1 && call.a3==self+0x100);
    }
    GA2T_CHECK((get32(fixed+0x10)&0x20000000u)==0);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
void select341(bool guest) {
    Env env; if(!env.ok) return;
    boot341(env);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(dbs[GA2_DISC],db); put32(db+0x14c,root);
    put32(root+4,entry); put32(root+8,entry+0x38);
    constexpr uint32_t selector=GA2_FAMILY_IS(A)?0x14:0x18;
    put32(child+words[GA2_DISC]+selector*4,7);
    put32(entry,0); put32(entry+4,7);
    put32(entry+0xc,record); put32(entry+0x10,record+0x24);
    put32(record,2); put32(record+4,0x12345678);
    auto run=[&](int64_t kind,int64_t key,int64_t index) {
        return invoke<&Game_SelectPostEffect_C04044>(env,guest,kAddr_Game_SelectPostEffect_C04044,
            gptr<void>(self),kind,key,index);
    };
    GA2T_CHECK(run(0,0,0)==1);
    GA2T_CHECK(get32(self+0x54)==4 && get32(self+0x58)==0x12345678 && get16(self+0x5c)==0);
    GA2T_CHECK(run(0,0x100000000ll,0)==0);
    GA2T_CHECK(run(0,0,0x100000000ll)==0);
    GA2T_CHECK(run(0x100000000ll,0,0)==0);
    put32(record,0xffffffffu); put32(self+0x54,99);
    GA2T_CHECK(run(0,0,0)==1 && get32(self+0x54)==99);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW341Scene() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        classify341(guest); advance341(guest); select341(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW341Scene);
}
GA2_END_DISC_NS
