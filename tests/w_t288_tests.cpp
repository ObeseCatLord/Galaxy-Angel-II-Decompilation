// Synthetic t288: timed model callbacks and scene transitions.
#include "ga2gen.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self288=0x710000, scene288=0x720000, mgr288=0x730000,
                   child288=0x740000, vt288=0x750000, bank288=0x760000, rec288=0x770000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t timer=0x9c4,state=0x970,flag=0x338,clear=0x1e8,child=0x624,
                   limit=0x2cd138,manager=0x2b68f0,bank=0x2ccfac,status=0x2cca6c,code=0x153730,pair=0x1fc;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t timer=0x9c4,state=0x970,flag=0x338,clear=0x1e8,child=0x624,
                   limit=0x2cec58,manager=0x2b83f0,bank=0x2ceacc,status=0x2ce58c,code=0x154020,pair=0x1fc;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t timer=0xbb4,state=0xb50,flag=0x398,clear=0x228,child=0x764,
                   limit=0x2f7770,manager=0x2e0e70,bank=0x2f75dc,status=0x2f7070,code=0x159600,pair=0x260;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t timer=0xab4,state=0xa50,flag=0x378,clear=0x21c,child=0x684,
                   limit=0x2e96c0,manager=0x2d2df0,bank=0x2e952c,status=0x2e8fbc,code=0x157650,pair=0x200;
#else
constexpr uint32_t timer=0xab4,state=0xa50,flag=0x378,clear=0x21c,child=0x684,
                   limit=0x2ea770,manager=0x2d3e70,bank=0x2ea5dc,status=0x2ea06c,code=0x1584c0,pair=0x200;
#endif
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t visibleIndex=0x254,visibleTable=0x158,signOff=0xd880,postCode=0x73;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t visibleIndex=0x1f4,visibleTable=0x128,signOff=0xab80,postCode=0x40;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t visibleIndex=0x1f0,visibleTable=0x124,signOff=0x8380,postCode=0x40;
#else
constexpr uint32_t visibleIndex=0x1f0,visibleTable=0x124,signOff=0x7840,postCode=0x40;
#endif
void seed288() {
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memset(mem(self288),0,0x70000);
    put32(bank,bank288); put32(status,mgr288);
    put32(manager,mgr288);
    put32(self288+child,child288);
    put32(child288,vt288);
    put16(vt288+0x28,0x10); put32(vt288+0x2c,stubAddress(0));
    put16(vt288+0x38,0xfff0); put32(vt288+0x3c,stubAddress(1));
    put32(limit,floatBitsOf(10.f));
}
void timed288(bool guest) {
    for(unsigned n=0;n<4;++n) {
        Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
        seed288(); e.prepare(); e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
        put32(self288+timer,floatBitsOf(1.f)); put32(self288+clear,99);
        if(n==1) { put32(self288+state,1); stubs().results[1]={1}; }
        if(n==2) put32(self288+state,2);
        if(n==3) put32(limit,floatBitsOf(3.f));
        invoke<&Game_AdvanceModelCollectionEffect_C02068>(e,guest,kAddr_Game_AdvanceModelCollectionEffect_C02068,gptr<void>(self288),2.f);
        GA2T_CHECK(get32(self288+flag)==1 && get32(self288+clear)==0);
        GA2T_CHECK(get32(self288+timer)==floatBitsOf(n==3?0.f:3.f));
        GA2T_CHECK(get32(self288+state)==(n==0||n==3?2u:n==1?1u:2u));
        if(n==0||n==3) {
            GA2T_CHECK(stubs().seen.size()==3);
            if(stubs().seen.size()==3) {
                GA2T_CHECK(stubs().seen[0].stub==0 && stubs().seen[0].a0==child288+0x10 && stubs().seen[0].a1==1 && stubs().seen[0].a2==child288);
                GA2T_CHECK(stubs().seen[1].stub==1 && stubs().seen[1].a0==child288-0x10 && stubs().seen[1].a1==child288);
                GA2T_CHECK(stubs().seen[2].stub==0 && stubs().seen[2].a1==2 && stubs().seen[2].a2==child288);
            }
        } else if(n==1) GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].stub==1);
        else GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(!guest || e.preserved());
    }
}
void transitions288(bool guest) {
    {
        Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
        seed288(); e.prepare(); t181test::seedDefaultHeap();
        // Nonzero mode prevents consumption of pending flags.
        invoke<&Game_SetPostEffectRecord_C01358>(e,guest,kAddr_Game_SetPostEffectRecord_C01358,
                                                 gptr<void>(self288),1u,0u,scene288);
        GA2T_CHECK(get32(self288)==1 && get32(self288+4)==0 && get32(self288+8)==scene288);
        GA2T_CHECK(get32(self288+0xc)==0xffffffffu && get32(self288+0x10)==postCode);
        GA2T_CHECK(get32(scene288+pair)==code && get32(scene288+pair+4)==self288);
        GA2T_CHECK(!guest || e.preserved());
    }
    for(unsigned n=0;n<4;++n) {
        Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
        seed288(); e.prepare();
        put32(self288,1); put32(self288+8,scene288); put32(self288+0xc,n==0?0xffffffffu:0u);
        if(n==1) { put32(scene288+visibleIndex,0); put32(scene288+visibleTable,rec288); put32(rec288+0x10,0x20000000); }
        if(n==2) put32(mgr288+signOff,0);
        else put32(mgr288+signOff,0x80000000u);
        invoke<&Game_UpdatePostEffectWhenReady_C01361>(e,guest,kAddr_Game_UpdatePostEffectWhenReady_C01361,gptr<void>(self288));
        GA2T_CHECK(get32(self288+0xc)==(n==0?0xffffffffu:n==3?0xffffffffu:0u));
        GA2T_CHECK(!guest || e.preserved());
    }
}
void wrappers288(bool guest) {
    Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
    seed288(); e.prepare(); put32(self288+8,scene288);
    // Null target, then both modes with an existing target and inactive flags.
    invoke<&CScene_Slg_vfn_4>(e,guest,kAddr_CScene_Slg_vfn_4,gptr<void>(self288),uint64_t{0});
    put32(scene288,rec288);
    invoke<&CScene_Slg_vfn_4>(e,guest,kAddr_CScene_Slg_vfn_4,gptr<void>(self288),uint64_t{0});
    invoke<&CScene_Slg_vfn_4>(e,guest,kAddr_CScene_Slg_vfn_4,gptr<void>(self288),uint64_t{1});
    GA2T_CHECK(get32(scene288)==rec288);
    // The interface wrapper reorders object, mode, receiver. Check both state and mode rejection.
    constexpr uint32_t objState=
#if GA2_DISC_IS(EIGOU_1)
        0x254;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        0x1f4;
#else
        0x1f0;
#endif
    invoke<&Game_SetInterfaceSceneReordered_C04065>(e,guest,kAddr_Game_SetInterfaceSceneReordered_C04065,
                                                    gptr<void>(scene288),uint64_t{1},gptr<void>(self288));
    put32(scene288+objState,28);
    invoke<&Game_SetInterfaceSceneReordered_C04065>(e,guest,kAddr_Game_SetInterfaceSceneReordered_C04065,
                                                    gptr<void>(scene288),uint64_t{2},gptr<void>(self288));
    GA2T_CHECK(get32(self288+0x48)==0 && get32(scene288+objState)==28);
    // Resolve both interface handles to the same already active slot. Starting it is a no-op,
    // and the final pair clear proves that the accepted mode reached the callee.
    constexpr uint32_t handles=0x780000, slots=0x781000, generations=0x782000, interface=0x783000;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t tableWord=0x2b64c0, interfaceWord=0x2d481c;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t tableWord=0x2d29c0, interfaceWord=0x2f0e60;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t tableWord=0x2b7fc0, interfaceWord=0x2d631c;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t tableWord=0x2e0a40, interfaceWord=0x2feff0;
#else
    constexpr uint32_t tableWord=0x2d3a40, interfaceWord=0x2f1f20;
#endif
    put32(tableWord,handles); put32(interfaceWord,interface);
    put32(handles+4,slots); put32(handles+8,slots+4); put32(handles+0x14,generations);
    put32(generations,1); put32(slots,rec288);
    put32(interface+4+4*9,0x10000);
#if GA2_DISC_IS(EIGOU_1)
    put32(interface+4+4*11,0x10000);
#else
    put32(interface+4+4*10,0x10000);
#endif
    put32(rec288+0x6c,1); put32(rec288+0x70,0);
    put32(rec288+pair,0xaaaa); put32(rec288+pair+4,0xbbbb);
    invoke<&Game_SetInterfaceSceneReordered_C04065>(e,guest,kAddr_Game_SetInterfaceSceneReordered_C04065,
                                                    gptr<void>(scene288),uint64_t{1},gptr<void>(self288));
    GA2T_CHECK(get32(rec288+pair)==0 && get32(rec288+pair+4)==0);

    GA2T_CHECK(!guest || e.preserved());
}
}
int runW288() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { timed288(guest); transitions288(guest); wrappers288(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW288);
}
GA2_END_DISC_NS
