// Dispatch the selected OCSharp callback, then run the old-crest update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x17c0d0, mugen-1 0x186df0, mugen-2 0x17db70, eigou-1 0x18ad18, eigou-2 0x187910; cluster C02089
void CUnitOCSharp_vfn_2(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 31u);
    store<float>(sp + 0x10u, ::ga2::g_env.ctx->f[20]);
    ::ga2::g_env.ctx->f[20] = dt;

    if (load<uint32_t>(self.addr + 0x160u) != 0u)
    {
        constexpr uint32_t indexOffsets[]{0x9b0u, 0xaa0u, 0x9b0u, 0xba0u, 0xaa0u};
        constexpr uint32_t tables[]{0x2cd188u, 0x2e9710u, 0x2ceca8u, 0x2f77c0u, 0x2ea7c0u};
        const uint32_t index = load<uint32_t>(self.addr + indexOffsets[GA2_DISC]);
        const uint32_t row = tables[GA2_DISC] + index * 8u;
        const int32_t selector = load<int16_t>(row + 2u);
        const int32_t slotAdjust = load<int16_t>(row);
        uint32_t function = 0u;
        int32_t objectAdjust = slotAdjust;
        if (selector < 0)
        {
            function = load<uint32_t>(row + 4u);
        }
        else
        {
            const int32_t objectOffset = load<int16_t>(row + 4u);
            const uint32_t array = load<uint32_t>(self.addr + static_cast<uint32_t>(objectOffset));
            const uint32_t entry = array + static_cast<uint32_t>(selector) * 8u - 8u;
            const uint64_t packed = load<uint64_t>(entry);
            function = static_cast<uint32_t>(packed >> 32u);
            const int32_t entryAdjust = static_cast<int16_t>(static_cast<uint16_t>(packed));
            objectAdjust += entryAdjust;
        }
        ::ga2::call<void(uint32_t)>(function, self.addr + static_cast<uint32_t>(objectAdjust));
    }

    CUnitOldCrest_vfn_2(self, dt);
    ::ga2::g_env.ctx->f[20] = load<float>(sp + 0x10u);
}
#endif

GA2_END_DISC_NS
