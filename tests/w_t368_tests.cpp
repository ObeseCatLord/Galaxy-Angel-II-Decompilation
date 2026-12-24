// Synthetic record selection, scene stepping and empty render-list cases.
#include "ga2gen.h"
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
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,node); put32(self+0x24,1);
    put32(cameraSlots[GA2_DISC],cameraOwner); put32(cameraOwner+0xc,cameraOwner+0x20);
    put32(cameraOwner+0x20,camera); put32(camera+0x120,0xffffffff);
    put32(node+0x50,0xdeadbeef); put32(camera+0x11c,0xdeadbeef);
    put32(self+(GA2_FAMILY_IS(A)?0x7c:0x80),list);
    invoke<&C03940>(env,guest,kAddr_C03940,gptr<void>(self),int64_t(3),int64_t(0));
    constexpr uint32_t indexed[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    GA2T_CHECK(get32(self+0x78)==3);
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
