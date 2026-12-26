#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
constexpr uint32_t kSceneSingleton543[] = {0x002d3be8u, 0u, 0x002d56e8u, 0u, 0u};
constexpr uint32_t kSceneByteOffset543 = GA2_DISC_IS(MUGEN_2) ? 0x8b4cu : 0x8b44u;
}

// orig zettai 0x13eee0, mugen-2 0x13fa90; cluster C06734
// Initialize the shared galaxy scene when absent and copy the object's byte into its scene state.
void Game_StoreGalaxySceneByte_C06734(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t global = kSceneSingleton543[GA2_DISC];
    uint32_t scene = load<uint32_t>(global);
    if (scene == 0u)
    {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(global, scene);
    }
    const uint32_t sceneState = load<uint32_t>(scene + 0x1cu);
    const uint32_t source = load<uint8_t>(self.addr + 0x3cu);
    store<uint8_t>(sceneState + kSceneByteOffset543, static_cast<uint8_t>(source));
}
#endif
GA2_END_DISC_NS
