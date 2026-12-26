// t480: save/load-to-posteffect scene initialization and release entries.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001550b0, mugen-1 0x00158fc8, mugen-2 0x001559a8, eigou-1 0x0015af90, eigou-2 0x00159e38; cluster C01406
// Initialize the embedded reader/list state and transfer to C01407.
uint32_t Game_InitSaveLoadToPostEffect_C01406(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t testMat = 0x002de948u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t testMat = 0x002fb4a8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t testMat = 0x002e04f8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t testMat = 0x00309898u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t testMat = 0x002fc8c8u;
#endif
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        Common_ClearWords_8_0_4_C00271(gptr<void>(self.addr + 8u));
        const gptr<void> list = C00059(8u);
        Common_ListInit(list);
        store<uint32_t>(self.addr, list.addr);
        store<uint32_t>(self.addr + 0x14u, 0xffffffffu);
        store<uint32_t>(self.addr + 0x24u, 1u);
        store<uint32_t>(self.addr + 0x04u, 0u);
        store<uint32_t>(self.addr + 0x18u, 0u);
        store<uint32_t>(self.addr + 0x1cu, 0u);
        store<uint32_t>(self.addr + 0x20u, 0u);
        for (uint32_t i = 0; i < 10u; ++i)
            store<uint8_t>(self.addr + 0x28u + i, load<uint8_t>(testMat + i));
    }
    return C01407(self);
}
GA2_END_DISC_NS
