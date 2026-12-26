#include "ga2gen.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t sceneSlot04046[] = {0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t postEffectSlot04046[] = {0x2cdb80u, 0x2ea1b0u, 0x2cf6a0u, 0x2f82b0u, 0x2eb260u};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneRecordOffset04046 = 0x134u;
constexpr uint32_t postEffectIndex04046 = 1u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneRecordOffset04046 = 0x1804u;
constexpr uint32_t postEffectIndex04046 = 1u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sceneRecordOffset04046 = 0x13cu;
constexpr uint32_t postEffectIndex04046 = 8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneRecordOffset04046 = 0x1b3cu;
constexpr uint32_t postEffectIndex04046 = 0u;
#else
constexpr uint32_t sceneRecordOffset04046 = 0x1808u;
constexpr uint32_t postEffectIndex04046 = 8u;
#endif
}

// orig zettai 0x1fece0, mugen-1 0x2170a0, mugen-2 0x200788, eigou-1 0x223b50, eigou-2 0x217ed8; cluster C04046
// Ensure the scene singleton exists, reset its save state, then reset this scene and select its post effect.
void Game_ResetGalaxyScene_C04046(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0, 16);
    w114::save(frame, 8, 17);
    w114::save(frame, 16, 18);
    w114::save(frame, 24, 31);
    auto sceneData = []() {
        uint32_t scene = load<uint32_t>(sceneSlot04046[GA2_DISC]);
        if (!scene)
        {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(sceneSlot04046[GA2_DISC], scene);
        }
        return load<uint32_t>(scene + 0x1cu);
    };
    Game_ResetSaveLoadState(gptr<void>(sceneData() + sceneRecordOffset04046));
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t clearOffset = GA2_DISC_IS(EIGOU_1) ? 0xaea4u :
                                     GA2_DISC_IS(MUGEN_1) ? 0x9d90u : 0x9d94u;
    store<uint32_t>(sceneData() + clearOffset, 0u);
#endif
    C04045(self);
#if GA2_DISC_IS(EIGOU_2)
    Game_SetWordAt(Game_AddressOf5C54(gptr<void>(sceneData())), 0x18, 6u);
#endif
    (void)Game_SelectPostEffect_C04044(gptr<void>(load<uint32_t>(postEffectSlot04046[GA2_DISC])),
                                       0, postEffectIndex04046, 0);
}
GA2_END_DISC_NS
