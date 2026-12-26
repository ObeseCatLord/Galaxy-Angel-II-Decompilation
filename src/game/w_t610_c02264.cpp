#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
void saveFpr610(const ::ga2::GuestFrame &frame,uint32_t offset,unsigned reg)
{
    ::ga2::store<uint32_t>(frame.addr()+offset,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[reg]));
}
constexpr uint32_t kOwnerSlot610[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
}
// orig zettai 0x188850, mugen-1 0x195e58, mugen-2 0x18a2f0, eigou-1 0x19b508, eigou-2 0x1969b8; cluster C02264
// Construct the model and place its six input floats, applying the disc-specific angle wrapping and owner field store.
void C02264(float f12,float f13,float f14,float f15,float f16,float f17,gptr<void> self,gptr<const char> path,uint32_t ownerWord)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kRa);
    saveFpr610(frame,0x10u,20u); saveFpr610(frame,0x18u,21u); saveFpr610(frame,0x20u,22u);
    saveFpr610(frame,0x28u,23u); saveFpr610(frame,0x30u,24u); saveFpr610(frame,0x38u,25u);
#else
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    saveFpr610(frame,0x18u,20u); saveFpr610(frame,0x20u,21u); saveFpr610(frame,0x28u,22u);
    saveFpr610(frame,0x30u,23u); saveFpr610(frame,0x38u,24u); saveFpr610(frame,0x40u,25u);
#endif
    const uint32_t holder=load<uint32_t>(kOwnerSlot610[GA2_DISC]);
    const gptr<void> model=C00419(gptr<void>(load<uint32_t>(holder+4u)),path,2u);
    store<uint32_t>(self.addr+0x60u,model.addr);
    store<uint32_t>(model.addr+0x70u,::ga2::bitsOfFloat(f12));
    store<uint32_t>(model.addr+0x74u,::ga2::bitsOfFloat(f13));
    store<uint32_t>(model.addr+0x78u,::ga2::bitsOfFloat(f14));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(self.addr+0x70u,ownerWord);
    const float a=Axl_WrapAngle(f15);
    const float b=Axl_WrapAngle(f16);
    const float c=Axl_WrapAngle(f17);
#else
    const float a=f15, b=f16, c=f17;
#endif
    store<uint32_t>(model.addr+0x80u,::ga2::bitsOfFloat(a));
    store<uint32_t>(model.addr+0x84u,::ga2::bitsOfFloat(b));
    store<uint32_t>(model.addr+0x88u,::ga2::bitsOfFloat(c));
    store<uint32_t>(model.addr+0x64u,0u); store<uint32_t>(model.addr+0x68u,0u);
    store<uint32_t>(model.addr+0xdcu,1u); store<uint32_t>(model.addr+0xe0u,1u);
    store<uint32_t>(model.addr+0xe4u,1u); store<uint32_t>(model.addr+0xe8u,1u);
}
GA2_END_DISC_NS
