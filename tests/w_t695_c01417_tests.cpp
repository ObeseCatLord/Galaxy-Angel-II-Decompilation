#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry695[]={0x1555e8u,0x159500u,0x155ee0u,0x15b4c8u,0x15a370u};
constexpr uint32_t kSceneSlot695[]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kLookupA695[]={0x8b4au,0x9d96u,0x8b52u,0xaeaau,0x9d9au};
constexpr uint32_t kLookupB695[]={0x8b48u,0x9d94u,0x8b50u,0xaea8u,0x9d98u};
void case695(bool guest,uint16_t first,uint16_t second,uint32_t index)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); t44idx::setupLibc(); t181test::seedDefaultHeap();
    constexpr uint32_t self=0x00960000u,scene=0x00970000u,sceneData=0x00a00000u;
    constexpr uint32_t stateSlots[]={0x2bceac,0x2d93ac,0x2be9ac,0x2e742c,0x2da454};
    put32(stateSlots[GA2_DISC],0x990000u);
    put32(kSceneSlot695[GA2_DISC],scene);
    put32(scene+0x1cu,sceneData);
    put16(sceneData+kLookupA695[GA2_DISC],first);
    put16(sceneData+kLookupB695[GA2_DISC],second);
    const uint32_t indexed=sceneData+(GA2_DISC==3u?0x769cu:GA2_DISC==4u?0x7328u:GA2_DISC==2u?0x5c5cu:GA2_DISC==1u?0x7324u:0x5c54u);
    put32(indexed+(GA2_FAMILY_IS(A)?0x14u:0x18u)*4u,index);
    for(uint32_t off=0;off<0x60u;off+=4u)put32(self+off,0u);
    put32(self+8u,0u);
    put32(self+0x3cu,0x12345678u);
    for(uint32_t off=0x40;off<=0x54;off+=4) put32(self+off,0xfeedfaceu);
    const uint32_t beforeSp=get(env.ctx,29u);
    invoke<&C01417>(env,guest,kEntry695[GA2_DISC],gptr<void>(self));
    GA2T_CHECK(get(env.ctx,29u)==beforeSp);
    GA2T_CHECK(get32(self+0x30u)==first&&get32(self+0x34u)==second);
    GA2T_CHECK(get32(self+0x38u)==index);
    GA2T_CHECK(get32(self+0x10u)!=0u&&get32(self+0x14u)!=0u);
    GA2T_CHECK(get32(self+0x28u)==0u);
    GA2T_CHECK(get32(self+0x3cu)==0x12345678u);
    for(uint32_t off=0x40;off<=0x54;off+=4) GA2T_CHECK(get32(self+off)==0u);
    GA2T_CHECK(env.preserved());
    if(GA2_DISC==0u||GA2_DISC==2u) GA2T_CHECK(get64(beforeSp-0x250u+0x248u)==kReturn);
    else GA2T_CHECK(get64(beforeSp-0x250u+0x240u)==kReturn);
}
}
int runW695C01417()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        case695(guest,0x1234u,0x5678u,7u);
        case695(guest,0xffffu,0x0002u,0u);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW695C01417);
}
GA2_END_DISC_NS
