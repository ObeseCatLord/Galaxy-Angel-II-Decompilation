// orig zettai 0x1d0d50, mugen-1 0x1e8860, mugen-2 0x1d27f0, eigou-1 0x1f2818, eigou-2 0x1e9440; cluster C03293
// Construct the balloon-win task and load its advanced particle textures.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t v8=0x2d5bf8u,v24=0x2d5c38u,v2c=0x2d5c20u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t v8=0x2f2410u,v24=0x2f2450u,v2c=0x2f2438u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t v8=0x2d7740u,v24=0x2d7780u,v2c=0x2d7768u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t v8=0x300650u,v24=0x300690u,v2c=0x300678u;
#else
constexpr uint32_t v8=0x2f34d0u,v24=0x2f3510u,v2c=0x2f34f8u;
#endif
}
void C03293(gptr<void> self,uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame,0u,w114::kS0);w114::save(frame,8u,w114::kS1);w114::save(frame,0x10u,w114::kRa);
        (void)Common_ConstructTaskBase_C00086(self,0x11u,0u);
        store<uint32_t>(self.addr+0x48u,value);
        store<uint32_t>(self.addr+8u,v8);store<uint32_t>(self.addr+0x24u,v24);store<uint32_t>(self.addr+0x2cu,v2c);
        store<uint32_t>(self.addr+0x4cu,0u);
    }
    Game_LoadAdvParticleTextures_C03285(self);
}
GA2_END_DISC_NS
