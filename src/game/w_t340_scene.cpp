// Wave t340: claim a scene record when the corresponding scene is enabled.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_FAMILY_IS(A)
// orig zettai 0x171750, mugen-2 0x1731f0; cluster C06848
// Forward the stored scene index and the entire value register when the index is nonnegative.
void Game_ClaimCurrentSceneRecord_C06848(gptr<void> self, uint64_t value)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, 31u);
    const int32_t index = load<int32_t>(self.addr + 0x620u);
    if (index < 0)
        return;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t ownerSlot = 0x2cca6cu;
#else
    constexpr uint32_t ownerSlot = 0x2ce58cu;
#endif
    Game_ClaimSceneRecord_C06812(gptr<void>(load<uint32_t>(ownerSlot)), index, value);
}
#else
// orig mugen-1 0x16fc50, eigou-1 0x173920, eigou-2 0x170770; cluster C01722
// Resolve the scene selection, claim its record, and remember the low word of the value.
void Game_ClaimPostEffectSceneRecord_C01722(gptr<void> self, int64_t index, uint64_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u);
    w114::save(frame, 0x28u, 31u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled = 0xd80u, sceneGate = 0xae9cu, stored = 0xc70u;
#else
    constexpr uint32_t enabled = 0xb94u, stored = 0xb04u;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sceneGate = 0x9d89u;
#else
    constexpr uint32_t sceneGate = 0x9d8du;
#endif
#endif
    if (load<uint32_t>(self.addr + enabled) == 0u || index < 0)
        return;
    constexpr uint32_t scenes[]{0u, 0x2f01e8u, 0u, 0x2fe2e8u, 0x2f12a8u};
    const uint32_t sceneSlot = scenes[GA2_DISC];
    uint32_t scene = load<uint32_t>(sceneSlot);
    if (scene == 0u)
    {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot, scene);
    }
    if (load<uint8_t>(load<uint32_t>(scene + 0x1cu) + sceneGate) == 0u)
        return;
    const uint32_t selection = C01675(self, static_cast<uint64_t>(index));
    const uint64_t signedSelection = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(selection)));
    (void)Game_ClaimPickedRecordNoExtras_C01819(
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(kData_FindTablePtr)))),
        static_cast<uint64_t>(index), signedSelection, value);
    store<uint32_t>(self.addr + stored + static_cast<uint32_t>(index) * 4u, static_cast<uint32_t>(value));
}
#endif
GA2_END_DISC_NS
