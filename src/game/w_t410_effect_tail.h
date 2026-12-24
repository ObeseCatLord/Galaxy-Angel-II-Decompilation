#pragma once
// Common post-update path of the C03099 effect task. The caller owns the guest frame.
#include "ga2gen.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace effect410 {
inline void finishFrame(::ga2::gptr<void> self, float elapsed)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    const uint32_t model=load<uint32_t>(self.addr+0x64);
    EffectModelAnimUpdate(gptr<void>(model),elapsed);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(self.addr+0x64)));
    uint32_t animation=load<uint32_t>(load<uint32_t>(self.addr+0x64)+4);
    if(!Axl_GetBit0OfWord0(gptr<void>(animation))) {
        animation=load<uint32_t>(load<uint32_t>(self.addr+0x64)+4);
        Axl_SetFloat_4(gptr<void>(animation),0.0f);
        animation=load<uint32_t>(load<uint32_t>(self.addr+0x64)+4);
        Axl_SetWord_0(gptr<void>(animation),1);
    }
    const uint32_t record=load<uint32_t>(self.addr+0x140);
    store<float>(record+0x24,load<float>(record+0x24)+elapsed);
    const uint32_t params=load<uint32_t>(record+0x30);
    const float limit=load<float>(params+(load<uint32_t>(record+0x58)?0xc4u:0x34u));
    if(limit<=load<float>(record+0x24) && load<uint32_t>(self.addr+0x104)==1) {
        C03079(gptr<void>(record));
        Common_QueueTreeOfWord30_C00090(self);
    }
}
}
GA2_END_DISC_NS
#endif
