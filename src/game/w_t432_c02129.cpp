#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig eigou-1 0x18d020; cluster C02129
// Create the unit's clump-frame sprites and transformed tasks, then claim its post-effect record.
void CUnitEnemy_vfn_8(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u);
    w114::save(frame, 0x28u, 31u);
    store<float>(frame.addr() + 0x30u, ::ga2::g_env.ctx->f[20]);
    struct RestoreF20 {
        uint32_t at;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = load<float>(at); }
    } restore{frame.addr() + 0x30u};

    const uint32_t unit = self.addr;
    const uint32_t current = load<uint32_t>(load<uint32_t>(unit + 0x7a4u) + 8u);
    const uint32_t clump = Common_CurrentRecordWord4(gptr<void>(current));
    const uint32_t kind = load<uint32_t>(unit + 0x170u);
    const uint32_t game = load<uint32_t>(kData_Ptr_Game_t200);
    const uint32_t config = load<uint32_t>(game + 0xea4u);

    if (kind == 0x3du) {
        ::ga2::g_env.ctx->f[20] = 0.0f;
        for (uint32_t i = 0u; i < 4u; ++i) {
            const uint32_t found = AxlClumpGetFrameByUserId(
                static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clump))),
                static_cast<uint64_t>(0x12cu + i)).addr;
            if (found != 0u) {
                // UNVERIFIED: requires the live sprite/model managers consumed by C02404 and C03066.
                const uint64_t matrix = static_cast<uint64_t>(found + 0x70u);
                for (uint32_t sprite = 0u; sprite < 4u; ++sprite)
                    (void)Game_NewIndexedCloneSprite_C02404(
                        static_cast<int32_t>(0x77u + sprite), matrix, 1u, 1u, 0.0f, 0.0f, 0.0f);
                (void)Game_CreateTransformedTask_C03066(
                    gptr<void>(config + 0x1c80u),
                    static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(unit))),
                    gptr<void>(found + 0x70u), 0x32, 0x33);
            }
        }
        C01941(self, 0x1bu);
        store<uint32_t>(unit + 0x238u, 0u);
        return;
    }

    const uint32_t found = AxlClumpGetFrameByUserId(
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clump))), 0x12cu).addr;
    if (found == 0u)
        return;

    // UNVERIFIED: requires the live sprite/model managers consumed by C02404 and C03066.
    const uint64_t matrix = static_cast<uint64_t>(found + 0x70u);
    (void)Game_NewIndexedCloneSprite_C02404(0x67, matrix, 1u, 1u, 0.0f, 0.0f, 0.0f);
    (void)Game_NewIndexedCloneSprite_C02404(0x68, matrix, 1u, 1u, 0.0f, 0.0f, 0.0f);
    (void)Game_NewIndexedCloneSprite_C02404(0x69, matrix, 1u, 1u, ::ga2::floatFromBits(0x3e999999u), 0.0f, 0.0f);
    (void)Game_CreateTransformedTask_C03066(
        gptr<void>(config + 0x1c00u),
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(unit))),
        gptr<void>(found + 0x70u), 0x2a, 0x2b);
    C01941(self, 0x1bu);
}
#endif // GA2_DISC_IS(EIGOU_1)
GA2_END_DISC_NS
