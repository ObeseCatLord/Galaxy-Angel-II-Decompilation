#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t196.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
constexpr uint32_t self=0x00900000u, game=0x00910000u, bank=0x00912000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t bankWord=0x2ccfacu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t bankWord=0x2e952cu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t bankWord=0x2ceaccu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t bankWord=0x2f75dcu;
#else
constexpr uint32_t bankWord=0x2ea5dcu;
#endif
}
int runW284Small()
{
    const int before=::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return ::ga2test::counters().failures-before;
    for(bool guest : {false,true})
    {
        clearArena();
        env.prepare(); ::ga2::g_env.ctx=&env.ctx;
        put32(bankWord,bank);
        put32(kData_Ptr_GameSystem_t196,game);
        put32(self+0x9b4u,123u);
        invoke<&Game_SetActiveAndNotify_C02107>(env,guest,kAddr_Game_SetActiveAndNotify_C02107,gptr<void>(self));
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t state=0xba0u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t state=0xaa0u;
#else
        constexpr uint32_t state=0x9b0u;
#endif
        GA2T_CHECK(get32(self+state)==1u && get32(self+state+4u)==0u);
        GA2T_CHECK(!guest || env.preserved());
#if GA2_FAMILY_IS(A)
        for(int64_t mode : {-1ll,0ll,3ll,5ll,6ll,0x100000000ll})
        {
            clearArena(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
            put32(self+0x50u,2u); put32(self+0x54u,0xffffffffu); put32(self+0x58u,42u);
            put32(self+0x7cu,99u);
            invoke<&Game_SetGroupMode_C06780>(env,guest,kAddr_Game_SetGroupMode_C06780,
                                              gptr<void>(self),UINT64_MAX,mode);
            GA2T_CHECK(get32(self+0x7cu)==(mode<0?0u:mode>5?5u:static_cast<uint32_t>(mode)));
            GA2T_CHECK(!guest || env.preserved());
        }
        clearArena(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
        put32(self+0x50u,1u); put32(self+0x54u,42u); put32(self+0x7cu,77u);
        invoke<&Game_SetGroupMode_C06780>(env,guest,kAddr_Game_SetGroupMode_C06780,
                                          gptr<void>(self),uint64_t{0x10000002aull},int64_t{2});
        GA2T_CHECK(get32(self+0x7cu)==77u);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW284Small);
}
GA2_END_DISC_NS
