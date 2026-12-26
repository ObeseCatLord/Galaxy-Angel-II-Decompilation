#include "ga2/bits.h"
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig mugen-1 0x18d030, eigou-1 0x192640, eigou-2 0x18db50; cluster C02186
// Emit the transformed shot, then add a random-scaled increment and the bias to the parameter value.
void C02186(gptr<void> self, gptr<void> input, gptr<void> params, gptr<void> other)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17); w114::save(frame,0x20,31);
    const uint32_t position=input.addr+0x190u;
    const uint32_t transform=load<uint32_t>(params.addr+4u);
    const float dx=load<float>(position)-load<float>(transform+0x30u);
    const float dy=load<float>(position+4u)-load<float>(transform+0x34u);
    const float dz=load<float>(position+8u)-load<float>(transform+0x38u);
    store<float>(frame.addr(),dx); store<float>(frame.addr()+4u,dy); store<float>(frame.addr()+8u,dz);
    Game_EmitTransformedShot_C02155(self,params,other,input);
    const float scale=load<float>(other.addr+0x10u);
    const float random=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
    const float product=scale*random;
    const float normalized=::ga2::fdivS(product,::ga2::floatFromBits(0x4effffffu));
    const float increment=load<float>(other.addr+0x0cu)+normalized;
    const float result=load<float>(params.addr+0x10u)+increment;
    store<float>(params.addr+0x10u,result);
}
#endif
GA2_END_DISC_NS
