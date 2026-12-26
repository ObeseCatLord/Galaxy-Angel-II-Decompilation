#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_n6_b.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
// orig zettai 0x1a2248, mugen-1 0x1afd00, mugen-2 0x1a3ce8, eigou-1 0x1b57c8, eigou-2 0x1b0898; cluster C02573
// Load a model into the indexed slot, clear its motion fields, update its motion once, then mark it initialized.
void C02573(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    const uint32_t holder=::ga2::load<uint32_t>(kData_ObjPtr_2b6640);
    const gptr<void> model=C00419(gptr<void>(::ga2::load<uint32_t>(holder+4u)),path,0u);
    ::ga2::store<uint32_t>(self.addr+0x60u,model.addr);
    ::ga2::store<uint32_t>(model.addr+0x70u,0u);
    ::ga2::store<uint32_t>(model.addr+0x18u,1u);
    ::ga2::store<uint32_t>(model.addr+0x64u,0u);
    ::ga2::store<uint32_t>(model.addr+0x68u,0u);
    ::ga2::store<uint32_t>(model.addr+0x74u,0u);
    ::ga2::store<uint32_t>(model.addr+0x78u,0u);
    ::ga2::store<uint32_t>(model.addr+0x7cu,0u);
    ::ga2::store<uint32_t>(model.addr+0xe0u,0u);
    ::ga2::store<uint32_t>(model.addr+0xe4u,0u);
    ::ga2::store<uint32_t>(model.addr+0x14u,0u);
    Common_UpdateModelMotion_C00398(model,::ga2::load<float>(model.addr+0x70u));
    ::ga2::store<uint32_t>(self.addr+0x64u,0u);
    ::ga2::store<uint32_t>(model.addr+0xe8u,1u);
}
GA2_END_DISC_NS
