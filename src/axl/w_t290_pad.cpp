// t290: poll the Axl controller slot state machine.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x242e40, mugen-1 0x25ca40, mugen-2 0x2448f0, eigou-1 0x269740, eigou-2 0x25dab0; cluster C05007
// Advance one slot's pad mode negotiation; return its input buffer when ready.
gptr<void> Axl_PollPadSlot_C05007(uint64_t port, uint64_t slot)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t r = 0; r < 8u; ++r) w114::save(frame, r * 8u, 16u + r);
    w114::save(frame, 0x40u, w114::kRa);
    if (port >= 2u || slot >= 4u) return gptr<void>(0u);
    const uint32_t i = static_cast<uint32_t>(port * 4u + slot);
    const uint32_t a = kData_SlotTableA_2cf970 + i * 4u;
    const uint32_t b = kData_SlotTableB_2cf9b0 + i * 4u;
    const uint32_t c = kData_SlotValues_2cf9d0 + i * 4u;
    const uint32_t d = kData_SlotTableD_2cf9f0 + i * 4u;
    const uint32_t data = kData_SlotFlags_7fea00 + 0xa0u + i * 0x20u;
    const int32_t p = static_cast<int32_t>(port), s = static_cast<int32_t>(slot);
    if (!load<uint32_t>(kData_SlotFlags_7fea00 + i * 4u)) return gptr<void>(0u);
    const int32_t state = scePadGetState(p, s);
    store<uint32_t>(kData_SlotFlags_7fea00 + 0x20u + i * 4u, static_cast<uint32_t>(state));
    uint32_t ready = 0u;
    if (state == 0)
        Axl_ClearSlotEntry(static_cast<uint32_t>(port), static_cast<uint32_t>(slot));
    else if (state == 2)
    {
        if (Axl_PadReadSlot_C05001(port, slot))
        {
            ready = 1u;
            const uint32_t mode = load<uint8_t>(data + 1u) >> 4;
            if (mode != load<uint32_t>(b))
            {
                store<uint32_t>(b, mode);
                store<uint32_t>(c, 0xffffffffu);
                store<uint32_t>(d, 0u);
                ready = 0u;
            }
        }
    }
    else if (state == 6)
    {
        switch (load<uint32_t>(a))
        {
        case 0:
            store<uint32_t>(a, load<uint32_t>(c) == 0u ? 3u : 1u);
            break;
        case 1:
        {
            const int32_t count = scePadInfoMode(p, s, 4, -1);
            int32_t n = 0;
            while (n < count && scePadInfoMode(p, s, 4, n) != 7) ++n;
            if (n == count) store<uint32_t>(a, 3u);
            else if (scePadSetMainMode(port, slot, static_cast<uint32_t>(n), 3u) == 1)
                store<uint32_t>(a, 2u);
            break;
        }
        case 2:
        case 4:
        case 6:
        {
            const uint32_t phase = load<uint32_t>(a);
            const int32_t req = scePadGetReqState(p, s);
            if (req == 1) store<uint32_t>(a, phase == 2u ? 1u : phase == 4u ? 3u : 5u);
            else if (req == 0) store<uint32_t>(a, phase == 2u ? 3u : phase == 4u ? 5u : 7u);
            else if (req != 2) store<uint32_t>(a, 0u);
            break;
        }
        case 3:
        {
            const int32_t count = scePadInfoAct(p, s, -1, 0);
            store<uint32_t>(c, static_cast<uint32_t>(count));
            if (count < 1) store<uint32_t>(a, 5u);
            else
            {
                (void)Axl_PadAlignSlot_C05003(port, slot);
                store<uint32_t>(a, 4u);
            }
            break;
        }
        case 5:
            if (scePadInfoPressMode(p, s) == 1)
            {
                if (scePadEnterPressMode(port, slot) == 1)
                {
                    store<uint32_t>(a, 6u);
                    store<uint32_t>(d, 2u);
                }
            }
            else
            {
                store<uint32_t>(d, 1u);
                store<uint32_t>(a, 7u);
            }
            break;
        case 7:
        {
            const int32_t mode = scePadInfoMode(p, s, 1, 0);
            store<uint32_t>(a, 8u);
            store<uint32_t>(b, static_cast<uint32_t>(mode));
            break;
        }
        case 8:
            if (Axl_PadReadSlot_C05001(port, slot))
            {
                ready = 1u;
                if (load<uint32_t>(b) != 7u)
                {
                    if (load<uint32_t>(b))
                    {
                        Axl_ClearSlotEntry(static_cast<uint32_t>(port), static_cast<uint32_t>(slot));
                        store<uint32_t>(a, 0u);
                        ready = 0u;
                    }
                }
                else if ((load<uint8_t>(data + 1u) >> 4) != 7u)
                {
                    Axl_ClearSlotEntry(static_cast<uint32_t>(port), static_cast<uint32_t>(slot));
                    store<uint32_t>(a, 0u);
                    ready = 0u;
                }
                else if (load<uint32_t>(c) && !load<uint8_t>(data + 2u) && !load<uint8_t>(data + 3u))
                {
                    store<uint32_t>(a, 0u);
                    ready = 0u;
                }
            }
            break;
        default: break;
        }
    }
    return gptr<void>(ready ? data : 0u);
}
GA2_END_DISC_NS
