// Seek the stream when the initialized scene enables this route.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig eigou-1 0x1c91f8; cluster C02934
uint64_t C02934(gptr<uint32_t> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,31u);
    constexpr uint32_t sceneSlot=0x2fe2e8u;
    uint32_t scene=load<uint32_t>(sceneSlot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    const uint32_t child=load<uint32_t>(scene+0x1cu);
    if(load<uint8_t>(child+0xaea0u)!=0u)
        Common_SeekStream(self,static_cast<int32_t>(Common_GetTableWord(self,0)));
    return 0u;
}
GA2_END_DISC_NS
#endif
