#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_n5_b.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t kOwnerSlot611[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
void saveFpr611(const ::ga2::GuestFrame &frame,uint32_t offset,unsigned reg)
{::ga2::store<uint32_t>(frame.addr()+offset,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[reg]));}
float randomPos611(uint32_t random)
{
    const float value=static_cast<float>(static_cast<int32_t>(random));
    const float scaled=value*::ga2::floatFromBits(0x43c80000u);
    return ::ga2::fdivS(scaled,::ga2::floatFromBits(0x4effffffu))-::ga2::floatFromBits(0x43c80000u);
}
}
// orig zettai 0x18a208, mugen-1 0x197820, mugen-2 0x18bca8, eigou-1 0x19ced0, eigou-2 0x198380; cluster C02303
// Construct the model, draw three sequential random coordinates, and mark the model initialized.
void C02303(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kRa);
    saveFpr611(frame,0x10u,20u);saveFpr611(frame,0x18u,21u);
    const uint32_t owner=load<uint32_t>(load<uint32_t>(kOwnerSlot611[GA2_DISC])+4u);
    const gptr<void> created=C00419(gptr<void>(owner),path,2u);
    store<uint32_t>(self.addr+0x60u,created.addr);
    store<uint32_t>(created.addr+0x68u,0u);store<uint32_t>(created.addr+0x64u,0u);
    uint32_t current=load<uint32_t>(self.addr+0x60u);
    store<float>(current+0x70u,randomPos611(Common_RandomNext31()));
    current=load<uint32_t>(self.addr+0x60u);
    store<float>(current+0x74u,randomPos611(Common_RandomNext31()));
    const float third=randomPos611(Common_RandomNext31());
    current=load<uint32_t>(self.addr+0x60u);
    store<uint32_t>(current+0xdcu,1u);store<uint32_t>(current+0x7cu,0u);
    store<uint32_t>(current+0xe0u,0u);store<uint32_t>(current+0xe4u,0u);store<uint32_t>(current+0xe8u,1u);
    store<float>(current+0x78u,third);
}
GA2_END_DISC_NS
