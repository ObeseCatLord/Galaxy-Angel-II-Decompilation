// Scene transition calls from the SLG status fields.
#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void slg398(bool guest)
{
    constexpr uint32_t self=0x900000, holderPtr=0x910000,holder=0x920000;
    constexpr uint32_t scene=0x930000, child=0x940000, manager=0x950000, object=0x960000,table=0x970000;
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t managerSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t modes[]{0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
    constexpr uint32_t stage=GA2_FAMILY_IS(A)?0x16c:0x170, choice=GA2_FAMILY_IS(A)?0x160:0x164;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(self+8,holderPtr); put32(holderPtr,holder);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(managerSlots[GA2_DISC],manager); put32(manager,object); put32(object+0x34,table);
    put16(table+0x10,8); put32(table+0x14,stubAddress(0));
    auto run=[&](uint32_t mode,uint32_t select) {
        stubs().seen.clear(); put32(child+modes[GA2_DISC],mode); put32(holder+choice,select);
        env.prepare(); invoke<&CScene_Slg_vfn_2>(env,guest,kAddr_CScene_Slg_vfn_2,gptr<void>(self));
    };
    put32(holder+stage,5); run(0,1); GA2T_CHECK(stubs().seen.empty());
    put32(holder+stage,6); run(0,1);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+8 && stubs().seen[0].a1==2 && stubs().seen[0].a2==(GA2_DISC_IS(EIGOU_2)?4u:3u));
    run(0,2); GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a1==6 && stubs().seen[0].a2==0);
#if !GA2_FAMILY_IS(A)
    // Bit 12 changes this choice on the three non-A discs.
    constexpr uint32_t flags=GA2_DISC_IS(EIGOU_1)?0x769c:GA2_DISC_IS(EIGOU_2)?0x7328:0x7324;
    put32(child+flags+0x100,1u<<12); run(0,2);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a1==2 && stubs().seen[0].a2==(GA2_DISC_IS(EIGOU_2)?4u:3u));
#endif
    run(0,3); GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a1==1 && stubs().seen[0].a2==0);
    run(1,2); GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a1==(GA2_FAMILY_IS(A)?7u:10u) && stubs().seen[0].a2==(GA2_FAMILY_IS(A)?0u:1u));
    run(3,1);
    GA2T_CHECK(stubs().seen.size()==(GA2_FAMILY_IS(A)?0u:1u));
    if(!GA2_FAMILY_IS(A) && stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a1==13 && stubs().seen[0].a2==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW398Slg()
{
    const int before=::ga2test::counters().failures;
    slg398(false); slg398(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW398Slg);
}
GA2_END_DISC_NS
