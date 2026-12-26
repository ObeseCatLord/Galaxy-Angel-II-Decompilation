#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int32_t signKey04131(uint16_t raw)
    {
        int32_t value = static_cast<int32_t>(raw & 0xfffeu);
        if ((value & 0x8000) != 0) value -= 0x10000;
        return value / 2;
    }

    uint64_t signArg04131(int32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(value));
    }
}

// orig zettai 0x202710, mugen-1 0x21be00, mugen-2 0x2041b8, eigou-1 0x228ab8, eigou-2 0x21ce70; cluster C04131
// Apply each material record, set its timeline from the selected branch, then release untouched active slots.
void C04131(gptr<void> self, gptr<const int32_t> records)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x20u, 16u);
    w114::save(frame, 0x28u, 17u);
    w114::save(frame, 0x30u, 18u);
    w114::save(frame, 0x38u, 19u);
    w114::save(frame, 0x40u, 20u);
    w114::save(frame, 0x48u, 21u);
    w114::save(frame, 0x50u, 22u);
    w114::save(frame, 0x58u, 31u);

    const uint32_t s = self.addr;
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 8u; ++i)
        store<uint32_t>(sp + i * 4u, 1u);

    int32_t count = load<int32_t>(records.addr);
    if (count > 0)
    {
        uint32_t entry = records.addr + 4u;
        int32_t iteration = 0;
        while (iteration < count)
        {
            const int32_t index = load<int16_t>(entry);
            const uint16_t flags = load<uint16_t>(entry + 2u);
            const int32_t x = load<int16_t>(entry + 4u);
            const int32_t y = load<int16_t>(entry + 6u);
            entry += 8u;

            store<uint32_t>(sp + static_cast<uint32_t>(index) * 4u, 0u);
            C04128(self, signArg04131(index), static_cast<uint32_t>(signKey04131(flags)),
                   0u, static_cast<uint32_t>(x), static_cast<uint32_t>(y));

            const uint32_t manager = load<uint32_t>(s + 0x48u);
            const uint32_t object = load<uint32_t>(s + 0x58u + static_cast<uint32_t>(index) * 0x10u);
            if ((flags & 1u) != 0u)
            {
                if (static_cast<uint32_t>(index) < 8u &&
                    load<int32_t>(s + 0x50u + static_cast<uint32_t>(index) * 0x10u) >= 0)
                {
                    const uint32_t stateAddress = s + 0x4cu + static_cast<uint32_t>(index) * 0x10u;
                    store<uint32_t>(stateAddress, (load<uint32_t>(stateAddress) & 0xfffffffeu) | 2u);
                    (void)Cg_SetBits(gptr<void>(manager), gptr<void>(object), 0u);
                }
                const float end = Cg_GetEndTime(gptr<void>(manager), gptr<void>(object));
                (void)Cg_SetTime(end, gptr<void>(manager), gptr<void>(object));
            }
            else
            {
                const float duration = Cg_GetDuration(gptr<void>(manager), gptr<void>(object));
                (void)Cg_SetTime(duration, gptr<void>(manager), gptr<void>(object));
            }
            ++iteration;
            count = load<int32_t>(records.addr);
        }
    }

    for (uint32_t index = 0; index < 8u; ++index)
    {
        if (load<uint32_t>(sp + index * 4u) != 0u &&
            load<int32_t>(s + 0x50u + index * 0x10u) >= 0)
        {
            const uint32_t manager = load<uint32_t>(s + 0x48u);
            const uint32_t object = load<uint32_t>(s + 0x58u + index * 0x10u);
            Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(object));
            store<uint32_t>(s + 0x4cu + index * 0x10u, 0u);
            store<int32_t>(s + 0x50u + index * 0x10u, -1);
            store<uint32_t>(s + 0x58u + index * 0x10u, 0u);
        }
    }
}
GA2_END_DISC_NS
