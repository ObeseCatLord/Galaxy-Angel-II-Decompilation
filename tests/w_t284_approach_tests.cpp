#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t48.h"

GA2_BEGIN_DISC_NS
namespace tests
{
int runW284Approach()
{
    using namespace t181test;
    const int before=::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return ::ga2test::counters().failures-before;
    constexpr uint32_t self=0x00900000u, record=0x00910000u, target=0x00920000u;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t rec=0x9bcu, link=0x2fcu, valid=0x364u, hp=0x1d0u, budget=0x1dcu, state=0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t rec=0xbacu, link=0x360u, valid=0x3ecu, hp=0x208u, budget=0x21cu, state=0xba0u;
#else
    constexpr uint32_t rec=0xaacu, link=0x340u, valid=0x3bcu, hp=0x204u, budget=0x210u, state=0xaa0u;
#endif
    for(bool guest : {false,true})
    for(unsigned scenario=0;scenario<6u;++scenario)
    {
        clearArena(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
        put32(self+rec,record);
        put32(record+4u,scenario==0u?6u:7u);
        put32(self+link,scenario==1u?0u:target);
        put32(target+valid,scenario==2u?0u:1u);
        put32(target+hp,scenario==3u?0xffffffffu:1u);
#if GA2_DISC_IS(EIGOU_1)
        put32(target+0x184u,1u);
#endif
        put32(target+0x168u,10u);
        put32(target+0x16cu,GA2_DISC_IS(EIGOU_1)?0x14u:10u);
        ::ga2::store<float>(kData_Word1_C02098,1.0f);
        ::ga2::store<float>(kData_Word0_C02098,10.0f);
        put32(record+0x1cu,5u); put32(self+budget,scenario==4u?4u:5u);
        put32(self+state,77u); put32(self+state+4u,88u);
#if GA2_FAMILY_IS(A)
        invoke<&Game_CheckModelApproach_C06875>(env,guest,kAddr_Game_CheckModelApproach_C06875,gptr<void>(self));
#else
        invoke<&Game_CheckModelApproach_C02099>(env,guest,kAddr_Game_CheckModelApproach_C02099,gptr<void>(self));
#endif
        GA2T_CHECK(get32(self+state)==((scenario==0u || scenario==5u)?77u:3u));
        GA2T_CHECK(get32(self+state+4u)==((scenario==0u || scenario==5u)?88u:0u));
        GA2T_CHECK(!guest || env.preserved());
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW284Approach);
}
GA2_END_DISC_NS
