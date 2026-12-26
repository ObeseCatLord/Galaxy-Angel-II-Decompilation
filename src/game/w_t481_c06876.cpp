// Advance the model collision timer and emit the model tasks when its scene record is ready.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x17c688, mugen-2 0x17e128; cluster C06876
void C06876(gptr<void> self, float delta)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,31u);
    auto *ctx=::ga2::g_env.ctx;
    const float savedF20=ctx->f[20];
    store<float>(frame.addr()+0x18u,savedF20);
    struct RestoreF20 { R5900Context *ctx; float value; ~RestoreF20(){ctx->f[20]=value;} } restore{ctx,savedF20};

    const uint32_t object=self.addr;
    const uint32_t record=load<uint32_t>(object+0x9bcu);
    const float timer=load<float>(object+0x9b4u)+delta;
    // swc1 in the state comparison's delay slot runs even when the state is not 7.
    store<float>(object+0x9b4u,timer);
    if(load<int32_t>(record+4u)!=7)
        return;

    const uint32_t source=load<uint32_t>(object+0x2fcu);
    if(source==0u || load<uint32_t>(source+0x364u)==0u || load<int32_t>(source+0x1d0u)<=0 ||
       load<int32_t>(object+0x1dcu)<load<int32_t>(record+0x1cu))
    {
        store<uint32_t>(object+0x9b4u,0u);
        store<uint32_t>(object+0x9b0u,3u);
        return;
    }

    // UNVERIFIED: threshold-hit and already-started paths call the native model/task constructors.
    if(load<uint32_t>(object+0x9b8u)==0u)
    {
        constexpr uint32_t thresholdAddress=GA2_DISC_IS(ZETTAI)?0x2cd1c8u:0x2cece8u;
        if(!(load<float>(thresholdAddress)<=timer))
        {
            // The listing repeats the budget comparison on this early-return path.
            if(load<int32_t>(object+0x1dcu)>=load<int32_t>(record+0x1cu))
                return;
        }
        else
        {
            const uint32_t matrix=load<uint32_t>(object+0x9c0u)+0x70u;
            (void)Game_CreatePartTask_C07179(gptr<void>(record),self,gptr<void>(matrix));
            store<uint32_t>(object+0x9b8u,1u);
        }
    }

    const uint32_t matrix=load<uint32_t>(object+0x9c0u)+0x70u;
    ctx->f[20]=0.0f;
    (void)Game_CreateIndexedModelTask_C06979(0xcu,gptr<void>(matrix),0.0f);
    Game_ClaimCurrentSceneRecord_C06848(self,0x1bu);
    store<uint32_t>(object+0x9b4u,0u);
    store<uint32_t>(object+0x9b0u,3u);
}
#endif

GA2_END_DISC_NS
