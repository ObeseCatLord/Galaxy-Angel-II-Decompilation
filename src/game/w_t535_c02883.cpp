// Seek the stream when the initialized scene's list word is zero.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t gate=0x8b4cu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t gate=0x9d9cu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t gate=0x8b54u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gate=0xaeb0u;
#else
constexpr uint32_t gate=0x9da0u;
#endif
uint32_t ensureScene() {
    uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
    if(scene==0u) { scene=C00059(0x20u).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene)); store<uint32_t>(sceneSlots[GA2_DISC],scene); }
    return scene;
}
}

// orig zettai 0x1bde68, mugen-1 0x1c1018, mugen-2 0x1bf908, eigou-1 0x1c8290, eigou-2 0x1c1bb0; cluster C02883
uint64_t C02883(gptr<uint32_t> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,31u);
    const uint32_t scene=ensureScene();
    const uint32_t child=load<uint32_t>(scene+0x1cu);
    if(load<int32_t>(child+gate)!=0) return 0u;
    const uint32_t offset=Common_GetTableWord(self,0);
    Common_SeekStream(self,static_cast<int32_t>(offset));
    return 0u;
}
GA2_END_DISC_NS
