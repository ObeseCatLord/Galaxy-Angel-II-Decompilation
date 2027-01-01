#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_FAMILY_IS(A)
constexpr uint32_t pos292=0x180u;
#else
constexpr uint32_t pos292=0x190u;
#endif
float axis292(uint32_t self,unsigned axis)
{
    const uint32_t vt=load<uint32_t>(self);
    const int32_t adjust=load<int16_t>(vt+0x78u);
    const uint32_t matrix=::ga2::call<uint32_t(gptr<void>)>(load<uint32_t>(vt+0x7cu),gptr<void>(self+static_cast<uint32_t>(adjust)));
    return load<float>(matrix+0x30u+4u*axis);
}
}
// orig zettai 0x198f70, mugen-1 0x1a6fd8, mugen-2 0x19aa10, eigou-1 0x1ac578, eigou-2 0x1a7b60; cluster C02424
// Emit the timed burst around the linked frame, using its virtual matrix getter when present.
void Game_StepRandomBurst_C02424(float dt,gptr<void> self)
{
    ::ga2::GuestFrame f(0x50u);
    w114::save(f,0x10u,w114::kS0); w114::save(f,0x18u,w114::kS0+1u); w114::save(f,0x20u,w114::kRa);
    const uint32_t sp=f.addr(), s=self.addr+0x60u;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x28u,ctx->f[20]); store<float>(sp+0x30u,ctx->f[21]);
    store<float>(sp+0x38u,ctx->f[22]); store<float>(sp+0x40u,ctx->f[23]);
    const float period=::ga2::floatFromBits(0x3fd99999u);
    float t=load<float>(s+8u);
    if(period<=t)
    {
        const uint32_t link=load<uint32_t>(s);
        const uint32_t fallback=load<uint32_t>(s+4u);
        if(link || fallback)
        {
            float span;
            if(link) span=load<float>(link+0x30u)*0.5f;
            else
            {
#if GA2_FAMILY_IS(A)
                span=Game_GetFloatByRange168(gptr<void>(fallback))*0.5f;
#else
                span=Game_GetFloatByState16C(gptr<void>(fallback))*0.5f;
#endif
            }
            for(unsigned i=0;i<3;++i)
            {
                const float base=link?axis292(load<uint32_t>(s),i):load<float>(load<uint32_t>(s+4u)+pos292+4u*i);
                // The EE scales the draw before division and subtracts half of that span.
                const float draw=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
                const float scaled=::ga2::fdivS(span*draw,::ga2::floatFromBits(0x4effffffu));
                store<float>(sp+4u*i,(base+scaled)-span*0.5f);
            }
        }
#if GA2_FAMILY_IS(A)
        (void)Game_NewModelBurstTask_C06996(load<float>(sp),load<float>(sp+4u),load<float>(sp+8u),0u);
#else
        (void)Game_CreateModelGroupTask_C02421(0u,load<float>(sp),load<float>(sp+4u),load<float>(sp+8u));
#endif
        t=load<float>(s+8u)-period;
        store<float>(s+8u,t);
    }
    store<float>(s+8u,t+dt);
}
GA2_END_DISC_NS
