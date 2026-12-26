#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t119.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kModelSlot=0x970u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kModelSlot=0xb50u;
#else
constexpr uint32_t kModelSlot=0xa50u;
#endif
}
// orig zettai 0x17da90, mugen-1 0x188418, mugen-2 0x17f530, eigou-1 0x18d400, eigou-2 0x188f38; cluster C02136
// Release the prior subobject when a cached model is present, load the replacement, then set its four state words.
void C02136(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    if(::ga2::load<uint32_t>(self.addr+kModelSlot)!=0u) Game_ReleaseSubObject_C02216(self);
    const uint32_t holder=::ga2::load<uint32_t>(kData_Ptr_2b6640_t119);
    const gptr<void> model=C00419(gptr<void>(::ga2::load<uint32_t>(holder+4u)),path,0u);
    ::ga2::store<uint32_t>(self.addr+kModelSlot,model.addr);
    ::ga2::store<uint32_t>(model.addr+0xdcu,1u);
    ::ga2::store<uint32_t>(model.addr+0xd0u,0u);
    ::ga2::store<uint32_t>(model.addr+0x64u,0u);
    ::ga2::store<uint32_t>(model.addr+0x68u,0u);
}
GA2_END_DISC_NS
