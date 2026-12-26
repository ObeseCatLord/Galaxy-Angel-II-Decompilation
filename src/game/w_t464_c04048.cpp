#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t kSceneSlot[5] = {0x002d3be8u, 0x002f01e8u, 0x002d56e8u, 0x002fe2e8u, 0x002f12a8u};
constexpr uint32_t kPostEffectSlot[5] = {0x002cdb80u, 0x002ea1b0u, 0x002cf6a0u, 0x002f82b0u, 0x002eb260u};
constexpr uint32_t kRecordOffset[5] = {0x134u, 0x1804u, 0x13cu, 0x1b3cu, 0x1808u};
constexpr int64_t kResetPostEffectKey[5] = {1, 1, 8, 1, 8};
constexpr unsigned kDisc = GA2_DISC;

uint32_t sceneData04048()
{
    uint32_t scene = load<uint32_t>(kSceneSlot[kDisc]);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(kSceneSlot[kDisc], scene);
    }
    return load<uint32_t>(scene + 0x1cu);
}

int64_t signedMinusOne04048(int64_t value)
{
    const uint32_t low = static_cast<uint32_t>(value);
    return static_cast<int64_t>(static_cast<int32_t>(low - 1u));
}
}

// orig zettai 0x1fdc60, mugen-1 0x218328, mugen-2 0x1ff708, eigou-1 0x223e90, eigou-2 0x219398; cluster C04048
// Reset or copy the selected galaxy-scene record, then select the requested post effect.
void C04048(gptr<void> self, int64_t first, int64_t second)
{
    bool tailResetScene = false;
    bool tailPostEffect = false;
    int64_t tailKey = 0;
    int64_t tailIndex = 0;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, 16u);
        w114::save(frame, 0x08u, 17u);
        w114::save(frame, 0x10u, 18u);
        w114::save(frame, 0x18u, 19u);
        w114::save(frame, 0x20u, 20u);
        w114::save(frame, 0x28u, 31u);

        if (first == 1 && second == 1) {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            tailResetScene = true;
#else
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Game_ResetSaveLoadState(gptr<void>(sceneData04048() + kRecordOffset[kDisc]));
#endif
            C04045(self);
            tailPostEffect = true;
            tailKey = kResetPostEffectKey[kDisc];
#endif
        } else {
            (void)C01601(static_cast<int32_t>(first), static_cast<int32_t>(second));
            const uint32_t record = sceneData04048();
            Game_CopyRecordByLookup_C01584(gptr<void>(record + kRecordOffset[kDisc]),
                                           static_cast<int32_t>(first), static_cast<int32_t>(second));
            C04045(self);
            (void)Game_SelectPostEffect_C04044(gptr<void>(load<uint32_t>(kPostEffectSlot[kDisc])), 0,
                                                first, signedMinusOne04048(second));
        }
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    if (tailResetScene)
        Game_ResetGalaxyScene_C04046(self);
#else
    (void)tailResetScene;
#endif
    if (tailPostEffect)
        (void)Game_SelectPostEffect_C04044(gptr<void>(load<uint32_t>(kPostEffectSlot[kDisc])), 0,
                                           tailKey, tailIndex);
}
GA2_END_DISC_NS
