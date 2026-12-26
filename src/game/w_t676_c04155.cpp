// orig zettai 0x203630, mugen-1 0x21cd60, mugen-2 0x2050d8, eigou-1 0x229a18, eigou-2 0x21ddd0; cluster C04155
// Construct the adventure thumbnail phase task, then load its thumbnail resources.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t v8=0x2d6578u,v24=0x2d65b8u,v2c=0x2d65a0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t v8=0x2f2d90u,v24=0x2f2dd0u,v2c=0x2f2db8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t v8=0x2d80c0u,v24=0x2d8100u,v2c=0x2d80e8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t v8=0x300fd0u,v24=0x301010u,v2c=0x300ff8u;
#else
constexpr uint32_t v8=0x2f3e50u,v24=0x2f3e90u,v2c=0x2f3e78u;
#endif
}
void C04155(gptr<void> self,uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame,0u,w114::kS0);w114::save(frame,8u,w114::kS1);w114::save(frame,0x10u,w114::kRa);
        (void)Common_ConstructTaskBase_C00086(self,0x12u,0u);
        store<uint32_t>(self.addr+0x48u,value);
        store<uint32_t>(self.addr+8u,v8);store<uint32_t>(self.addr+0x24u,v24);store<uint32_t>(self.addr+0x2cu,v2c);
    }
    Game_LoadAdvMatPlayThumbnail_C04151(self);
}
GA2_END_DISC_NS
