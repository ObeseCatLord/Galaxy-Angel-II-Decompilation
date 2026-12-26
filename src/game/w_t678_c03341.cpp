// orig zettai 0x1d2c10, mugen-1 0x1eae40, mugen-2 0x1d46b0, eigou-1 0x1f4e30, eigou-2 0x1eba20; cluster C03341
// Construct the place-board task and refresh its advanced resource cache.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t v8=0x2d5ca8u,v24=0x2d5ce8u,v2c=0x2d5cd0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t v8=0x2f24c0u,v24=0x2f2500u,v2c=0x2f24e8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t v8=0x2d77f0u,v24=0x2d7830u,v2c=0x2d7818u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t v8=0x300700u,v24=0x300740u,v2c=0x300728u;
#else
constexpr uint32_t v8=0x2f3580u,v24=0x2f35c0u,v2c=0x2f35a8u;
#endif
}
void C03341(gptr<void> self,uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame,0u,w114::kS0);w114::save(frame,8u,w114::kS1);w114::save(frame,0x10u,w114::kRa);
        (void)Common_ConstructTaskBase_C00086(self,0x11u,0u);
        store<uint32_t>(self.addr+0x48u,value);
        store<uint32_t>(self.addr+8u,v8);store<uint32_t>(self.addr+0x24u,v24);store<uint32_t>(self.addr+0x2cu,v2c);
        store<uint32_t>(self.addr+0x6cu,0xffffffffu);store<uint32_t>(self.addr+0x70u,0xffffffffu);
    }
    Game_RefreshAdvResourceCache_C03336(self);
}
GA2_END_DISC_NS
