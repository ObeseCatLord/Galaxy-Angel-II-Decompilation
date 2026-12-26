#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1478b8, mugen-1 0x14a630, mugen-2 0x148160, eigou-1 0x14b960, eigou-2 0x14b1f8; cluster C01217
// Apply the score attack page selection and update its three image-manager flags.
void COmakeScoreAttackPage_vfn_4(gptr<void> self, int32_t mode, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, 31u);
    if (mode == 11)
        C01140(self);
#else
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0u, 16u); w114::save(frame, 8u, 17u); w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u); w114::save(frame, 0x20u, 20u); w114::save(frame, 0x28u, 31u);
    constexpr uint32_t inputSlot[]{0u, 0x2d93b4u, 0u, 0x2e7434u, 0x2da45cu};
    constexpr uint32_t sceneSlot[]{0u, 0x2f01e8u, 0u, 0x2fe2e8u, 0x2f12a8u};
    constexpr uint32_t dataOffset[]{0u, 0x9d98u, 0u, 0xaeacu, 0x9d9cu};
    constexpr int32_t helperMode = GA2_DISC_IS(EIGOU_1) ? 10 : 11;
    if (mode == helperMode) {
        C01140(self);
    } else if (mode == 1) {
        uint32_t scene = load<uint32_t>(sceneSlot[GA2_DISC]);
        store<uint32_t>(inputSlot[GA2_DISC], value); // Executes in the bnez delay slot too.
        if (scene == 0u) {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(sceneSlot[GA2_DISC], scene);
        }
        const uint32_t data = load<uint32_t>(scene + 0x1cu);
        store<uint32_t>(data + dataOffset[GA2_DISC], load<uint32_t>(inputSlot[GA2_DISC]));
    }

    const uint32_t manager = load<uint32_t>(self.addr + 4u);
    for (uint32_t i = 0; i < 3u; ++i) {
        const uint32_t selected = load<uint32_t>(inputSlot[GA2_DISC]);
        const uint32_t object = load<uint32_t>(self.addr + 0x28u + 4u * i);
        (void)Cg_SetBit30(gptr<void>(manager), gptr<void>(object), i == selected ? 1 : 0);
    }
#endif
}
GA2_END_DISC_NS
#endif
