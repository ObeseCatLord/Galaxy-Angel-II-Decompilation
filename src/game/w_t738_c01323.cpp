#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::GuestFrame;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
struct C01323Data {
    uint32_t frameworkSlot;
    uint32_t fadeSlot;
    uint32_t sceneTaskSize;
};
#if GA2_DISC_IS(ZETTAI)
constexpr C01323Data kC01323{0x002d3be4u, 0x002b68f4u, 0x110u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C01323Data kC01323{0x002f01e4u, 0x002d2df4u, 0x170u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C01323Data kC01323{0x002d56e4u, 0x002b83f4u, 0x110u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C01323Data kC01323{0x002fe2e4u, 0x002e0e74u, 0x1a8u};
#else
constexpr C01323Data kC01323{0x002f12a4u, 0x002d3e74u, 0x170u};
#endif
}

// orig Z 0x14f3f0, M1 0x152f08, M2 0x14fc58, E1 0x1548e8, E2 0x153b20.
void C01323(gptr<void> self, uint64_t transition)
{
    GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);

    const uint32_t owner = self.addr;
    // Both branch paths join at the framework lookup.
    store<uint32_t>(owner + 0x10u, transition != 0u ? 1u : 0u);

    uint32_t framework = load<uint32_t>(kC01323.frameworkSlot);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kC01323.frameworkSlot, framework);
    }
    store<uint32_t>(owner + 0x0cu,
                    Common_ExchangeWord1C(gptr<void>(framework), 1u));
    (void)Common_RefFontTexture_C00275();
    Common_InitFade(gptr<void>(load<uint32_t>(kC01323.fadeSlot)));

    const uint32_t task = C00059(kC01323.sceneTaskSize).addr;
    C01316(gptr<void>(task));
    store<uint32_t>(owner + 0x08u, task);
}
#endif
GA2_END_DISC_NS
