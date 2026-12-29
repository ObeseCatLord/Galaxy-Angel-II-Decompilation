// Synthetic record selection, scene stepping and empty render-list cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, game=0x910000, record=0x920000;
constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t offsets[]{0x620,0x680,0x620,0x760,0x680};
constexpr uint32_t tables[]{0x174,0x178,0x174,0x178,0x178};
void setup(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void recordCases(bool guest) {
    Env env; if(!env.ok) return;
    setup(env);
    put32(games[GA2_DISC],game);
    const uint32_t off=offsets[GA2_DISC], table=game+tables[GA2_DISC];
    auto random=[&](int32_t idx) {
        invoke<&C01924>(env,guest,kAddr_C01924,gptr<void>(self),idx);
    };
    auto paired=[&] { invoke<&C01943>(env,guest,kAddr_C01943,gptr<void>(self)); };
    put32(self+off,0xffffffffu);
    random(2); paired();
    GA2T_CHECK(get32(kData_RandomIndex)==0 && get32(self+off)==0xffffffffu);
    put32(self+off,1);
    put32(table+8,record);
    put32(table+12,record);
    put32(record+off,2);
    // Disabled game: both orderings still consume exactly one random word.
    for(uint32_t bit=0;bit<2;++bit) {
        put32(kData_RandomIndex,0);
        put32(kData_RandomState+4,bit*2);
        random(2);
        GA2T_CHECK(get32(kData_RandomIndex)==1 && get32(self+off)==1);
    }
    paired();
    GA2T_CHECK(get32(self+off)==1 && get32(record+off)==2);
    GA2T_CHECK(!guest || env.preserved());
}
void spinningCases(bool guest) {
    Env env; if(!env.ok) return;
    setup(env);
    constexpr uint32_t spinAt[]{0x98,0xd4,0x98,0xbc,0xd4};
    constexpr uint32_t stateAt[]{0x6c,0xa4,0x6c,0x8c,0xa4};
    constexpr uint32_t framework[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t spin=0x930000, entries=0x940000, clumps=0x950000, nodes=0x960000;
    put32(framework[GA2_DISC],game);
    put32(game+0x24,record);
    put32(self+spinAt[GA2_DISC],spin);
    for(uint32_t i=0;i<4;++i) {
        put32(spin+0x24+4*i,entries+0x10*i);
        put32(entries+0x10*i+4,clumps+0x40*i);
        put32(clumps+0x40*i+0xc,nodes+0x100*i);
        for(uint32_t j=0;j<4;++j) put32(nodes+0x100*i+0x30+0x10*j,0x3f800000);
    }
    put32(self+stateAt[GA2_DISC],9);
    put32(spin+0x2c,0x40000000); put32(spin+0x30,0xc0400000);
    put32(spin+0x34,0x40400000); put32(spin+0x38,0x3f000000);
    invoke<&C01013>(env,guest,kAddr_C01013,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(spin+0x38)==0xbe800000u);
    GA2T_CHECK(get32(self+stateAt[GA2_DISC])==9);
    // A kind-four object with an empty part list can be started without external assets.
    constexpr uint32_t cg=0x970000, parts=0x980000, probe=0x990000;
    put32(self+0x10,cg);
    put32(cg+8,4); put32(cg+0x28,parts);
#if GA2_DISC_IS(MUGEN_2)
    put32(self+0x18,probe); put32(probe+8,4); put32(cg+0x10,4);
#endif
    put32(self+stateAt[GA2_DISC],0);
    invoke<&C01013>(env,guest,kAddr_C01013,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+stateAt[GA2_DISC])==0);
#if GA2_DISC_IS(MUGEN_2)
    put32(cg+0x10,0); put32(probe+0x10,4);
#else
    put32(cg+0x10,4);
#endif
    invoke<&C01013>(env,guest,kAddr_C01013,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+stateAt[GA2_DISC])==1);
#if GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK((get32(cg+0x10)&1u)!=0);
#endif
    // No selection is activated just by highlighting it. A confirm starts
    // the transition and fades music except for the settings entry.
    constexpr uint32_t sceneState[]{0x68,0xa0,0x68,0x88,0xa0};
    constexpr uint32_t selection[]{0x58,0x94,0x5c,0x7c,0x94};
    constexpr uint32_t counts[]{0x5c,0x98,0x60,0x80,0x98};
    constexpr uint32_t music[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
    constexpr uint32_t flags[]{0x7878,0xabb8,0x83b8,0xd8b8,0xabb8};
    constexpr uint32_t menu[]{0,0x2f9b20,0x2dee90,0x307da0,0x2fae50};
    constexpr uint32_t jumps[]{0,0x2f9c70,0x2defd0,0x307ee0,0x2fafa0};
    constexpr uint32_t fadeCase[]{0,0x13cdc0,0x13c8a8,0x13ce68,0x13dca8};
    constexpr uint32_t plainCase[]{0,0x13cd98,0x13c8e8,0x13ce40,0x13dc80};
    constexpr uint32_t bgm=0x9a0000, blend=0x9b0000, voices=0x9c0000;
    constexpr uint32_t pad=0x9d0000, table=pad+0x100, keys=pad+0x200;
    put32(music[GA2_DISC],bgm);
    put32(music[GA2_DISC]+4,blend);
    put32(kData_Word_VoiceManager_t227,voices);
    for(uint32_t i=0;i<24;++i) put32(voices+8+4*i,voices+0x100);
    put32(voices+0x108,1);
    put32(self+counts[GA2_DISC],4);
    put32(record+0x48,keys);
    put32(keys+20,0x2000);
    put32(pad,table);
    put32(table+0x14,stubAddress(0));
    for(bool confirm:{false,true}) for(uint32_t choice:{0u,1u,2u,3u}) {
        stubs().reset();
        stubs().results[0]={1u};
        put32(record,confirm?pad:0u);
        put32(self+sceneState[GA2_DISC],4u);
        put32(self+selection[GA2_DISC],choice);
        put32(blend+4,0u);
        put32(bgm+flags[GA2_DISC],0u);
        if(menu[GA2_DISC]) {
            put32(menu[GA2_DISC]+4*choice,choice);
            put32(jumps[GA2_DISC]+4*choice,choice==2?plainCase[GA2_DISC]:fadeCase[GA2_DISC]);
        }
        invoke<&C01013>(env,guest,kAddr_C01013,0.25f,gptr<void>(self));
        GA2T_CHECK(get32(self+sceneState[GA2_DISC])==(confirm?(GA2_DISC_IS(MUGEN_2)?6u:5u):4u));
        GA2T_CHECK(get32(blend+4)==(confirm?1u:0u));
        GA2T_CHECK(get32(bgm+flags[GA2_DISC])==(confirm && choice!=2?1u:0u));
    }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // Both menus poll up and down. Only Mugen 1 also polls left and right.
    stubs().reset();
    put32(record,pad);
    put32(table+0x24,stubAddress(1));
    for(uint32_t key=1;key<=4;++key) put32(keys+4*key,1u<<key);
    put32(self+sceneState[GA2_DISC],4u);
    put32(self+selection[GA2_DISC],1u);
    invoke<&C01013>(env,guest,kAddr_C01013,0.25f,gptr<void>(self));
    GA2T_CHECK(stubs().served[1]==(GA2_DISC_IS(MUGEN_1)?4u:2u));
    GA2T_CHECK(get32(self+selection[GA2_DISC])==1u);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
void renderCases(bool guest) {
    Env env; if(!env.ok) return;
    setup(env);
    constexpr uint32_t ramble[]{0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
    constexpr uint32_t scene[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t cameraSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t list=0x930000, target=0x960000, table=0x970000, groups=0x980000,
        slots=0x990000, generations=0x9a0000, node=0x9b0000, camera=0x9c0000, cameraOwner=0x9d0000;
    put32(ramble[GA2_DISC],game); put32(game+0x14,groups);
    put32(groups,1); put32(groups+0x10,0xf); put32(groups+0x14,5); put32(groups+0x64,0x1234);
    put32(scene[GA2_DISC],record); put32(record+0x1c,target);
    put32(handles[GA2_DISC],table);
    constexpr uint32_t interfaceSlots[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    constexpr uint32_t manager=0x9e0000, panel=0x9f0000;
    put32(interfaceSlots[GA2_DISC],manager); put32(manager+4+6*4,2);
    put32(table+4,slots); put32(table+8,slots+12); put32(table+0x14,generations);
    put32(slots+8,panel); put32(slots+4,node); put32(self+0x24,1);
    put32(cameraSlots[GA2_DISC],cameraOwner); put32(cameraOwner+0xc,cameraOwner+0x20);
    put32(cameraOwner+0x20,camera); put32(camera+0x120,0xffffffff);
    put32(node+0x50,0xdeadbeef); put32(camera+0x11c,0xdeadbeef);
    put32(self+(GA2_FAMILY_IS(A)?0x7c:0x80),list);
    // Block the page update using the flag unique to each list layout.
    put32(list+(GA2_FAMILY_IS(A)?0x1c:0x24),1);
    invoke<&C03940>(env,guest,kAddr_C03940,gptr<void>(self),int64_t(3),int64_t(1));
    constexpr uint32_t indexed[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    GA2T_CHECK(get32(self+0x78)==3);
    GA2T_CHECK(get32(interfaceSlots[GA2_DISC])==manager);
    GA2T_CHECK(get32(groups+0x10)==1 && get32(groups+0x64)==0);
    GA2T_CHECK(get32(node+0x50)==0 && get32(camera+0x11c)==0x3f800000u);
    GA2T_CHECK(get32(target+indexed[GA2_DISC]+0x11c)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW368Scene() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        recordCases(guest); spinningCases(guest); renderCases(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW368Scene);
}
GA2_END_DISC_NS
