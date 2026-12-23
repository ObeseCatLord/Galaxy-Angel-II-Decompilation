// t222: the per-frame pass over the list of sound entries that drives the sound driver (C00804).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx222a(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The three functions whose addresses are handed to the driver as callbacks.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kDone222 = 0x0012f238u, kStarted222 = 0x0012f280u, kLoaded222 = 0x0012f1a8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kDone222 = 0x0012f8f8u, kStarted222 = 0x0012f940u, kLoaded222 = 0x0012f868u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDone222 = 0x0012fc10u, kStarted222 = 0x0012fc58u, kLoaded222 = 0x0012fb80u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kDone222 = 0x0012fab0u, kStarted222 = 0x0012faf8u, kLoaded222 = 0x0012fa20u;
#endif

    // Moves the node from the active list to the free list (count at list+0x18, free head at list+0xc), clears bit 8 of the
    // entry's flags and, for an entry with bit 4, takes a node of the second list's free ring and appends the entry there.
    void retire222(uint32_t list, uint32_t node, uint32_t entry, uint32_t frameAddress)
    {
        if (load<uint32_t>(list + 0x18u) != 0u)
        {
            const uint32_t previous = load<uint32_t>(node + 4u);
            const uint32_t next = load<uint32_t>(node);
            const uint32_t count = load<uint32_t>(list + 0x18u);
            store<uint32_t>(previous, next);
            const uint32_t after = load<uint32_t>(node);
            const uint32_t before = load<uint32_t>(node + 4u);
            store<uint32_t>(list + 0x18u, count - 1u);
            store<uint32_t>(after + 4u, before);
            const uint32_t free = load<uint32_t>(list + 0xcu);
            store<uint32_t>(node + 4u, list + 0xcu);
            store<uint32_t>(node, free);
            store<uint32_t>(load<uint32_t>(list + 0xcu) + 4u, node);
            store<uint32_t>(list + 0xcu, node);
        }
        store<uint32_t>(entry, load<uint32_t>(entry) & 0xfffffeffu);
        if ((load<uint32_t>(entry) & 0x10u) == 0u)
            return;
        const uint32_t pool = kData_Obj_SoundPool_t222;
        const uint32_t head = load<uint32_t>(pool + 4u);
        if (head == 0u || load<uint32_t>(pool + 0x18u) == 0x100u)
            return;
        const uint32_t ring = pool + 0xcu;
        const uint32_t taken = load<uint32_t>(ring);
        if (taken == ring)
            return;
        store<uint32_t>(ring, load<uint32_t>(taken));
        store<uint32_t>(load<uint32_t>(taken) + 4u, ring);
        if (taken == 0u)
            return;
        store<uint32_t>(taken + 4u, head);
        const uint32_t count = load<uint32_t>(pool + 0x18u) + 1u;
        const uint32_t first = load<uint32_t>(head);
        const uint32_t kept = load<uint32_t>(frameAddress);
        store<uint32_t>(taken, first);
        store<uint32_t>(taken + 8u, kept);
        const uint32_t second = load<uint32_t>(head);
        store<uint32_t>(pool + 0x18u, count);
        store<uint32_t>(second + 4u, taken);
        store<uint32_t>(head, taken);
    }
}

// orig zettai 0x0012dc90, mugen-1 0x0012e508, mugen-2 0x0012e350, eigou-1 0x0012e668, eigou-2 0x0012e508; cluster C00804
// Walks the list of sound entries once. An entry: +0 flags, +4 driver handle, +8 state, +0xc counter, +0x10..+0x20 the
// values of the start command, +0x18 an index into the word table, +0x24 data of a pending start. `self` is asked for a
// bank through the method at its vtable +0x20; a non-zero `stop` ends every entry. Frame 0x60: stop +4, entry +0,
// s0..fp +0x10..+0x50, ra +0x58. The listing has an unreachable break (a divisor that is the constant 0xb4).
void Common_C00804(gptr<void> self, int32_t stop)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, 22u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x48u, 23u);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, w114::kRa);
    store<uint32_t>(sp + 4u, static_cast<uint32_t>(stop));

    const uint32_t list = kData_Obj_SoundList_t222;
    const uint32_t table = kData_Table_SoundIds_t222;
    uint32_t node = load<uint32_t>(list);
    if (node == load<uint32_t>(load<uint32_t>(list + 4u)))
        return;
    do
    {
        const uint32_t entry = load<uint32_t>(node + 8u);
        const uint32_t next = load<uint32_t>(node);
        store<uint32_t>(sp, entry);
        if ((load<uint32_t>(entry) & 8u) != 0u)
        {
            store<uint32_t>(entry + 0xcu, load<uint32_t>(entry + 0xcu) + 1u);
        }
        else
        {
            if ((load<uint32_t>(entry) & 1u) != 0u)
            {
                store<uint32_t>(entry + 8u, 5u);
                if (load<uint32_t>(entry + 4u) != 0u)
                {
                    (void)Sce_ScreamCommand11_C05412(load<uint32_t>(entry + 4u));
                    store<uint32_t>(entry + 4u, 0u);
                }
            }
            bool retire = false;
            const uint32_t state = load<uint32_t>(entry + 8u);
            if (state == 5u || state == 0u)
                retire = true;
            else if (load<int32_t>(sp + 4u) != 0)
            {
                const uint32_t handle = load<uint32_t>(entry + 4u);
                store<uint32_t>(entry + 8u, 5u);
                if (handle != 0u)
                {
                    (void)Sce_ScreamCommand11_C05412(load<uint32_t>(entry + 4u));
                    store<uint32_t>(entry + 4u, 0u);
                    retire = true;
                }
            }
            if (retire)
            {
                retire222(list, node, entry, sp);
            }
            else
            {
                if ((load<uint32_t>(entry) & 4u) != 0u)
                {
                    (void)Sce_ScreamCommandF_C05420(load<uint32_t>(entry + 4u));
                    store<uint32_t>(entry, load<uint32_t>(entry) | 2u);
                    store<uint32_t>(entry, load<uint32_t>(entry) & 0xfffffffbu);
                }
                const uint32_t now = load<uint32_t>(entry + 8u);
                if (now == 4u)
                {
                    const uint32_t data = load<uint32_t>(entry + 0x24u);
                    store<uint32_t>(entry, load<uint32_t>(entry) | 8u);
                    store<uint32_t>(entry + 0xcu, 0u);
                    if (data != 0u)
                    {
                        const uint32_t index = load<uint32_t>(entry + 0x18u);
                        const uint32_t t1 = load<uint32_t>(entry + 0x20u);
                        store<uint32_t>(entry, load<uint32_t>(entry) | 0x80u);
                        const uint32_t a2 = load<uint32_t>(entry + 0x14u);
                        const uint32_t handle = load<uint32_t>(entry + 4u);
                        const uint32_t a3 = load<uint32_t>(table + (index << 2u));
                        (void)Sce_ScreamCommand1D_C05438(handle, data, a2, a3, load<uint32_t>(entry + 0x1cu), t1,
                                                         kDone222, entry);
                        store<uint32_t>(entry + 0x24u, 0u);
                    }
                    else
                    {
                        store<uint32_t>(entry, load<uint32_t>(entry) | 0x40u);
                        (void)Sce_ScreamCommand15_C05427(load<uint32_t>(entry + 4u), kStarted222, entry);
                    }
                }
                else if (now == 2u)
                {
                    store<uint32_t>(entry, load<uint32_t>(entry) | 8u);
                    const uint32_t id = load<uint32_t>(entry + 0x10u);
                    const uint32_t method = load<uint32_t>(self.addr) + 0x20u;
                    const int32_t adjust = load<int16_t>(method);
                    const uint32_t function = load<uint32_t>(method + 4u);
                    store<uint32_t>(entry, load<uint32_t>(entry) | 0x20u);
                    store<uint32_t>(entry + 0xcu, 0u);
                    store<uint32_t>(entry + 8u, 1u);
                    // a2..t0 are what the original leaves there: the entry in the upper half, the inverted id, 1
                    const uint32_t high = static_cast<uint32_t>(static_cast<int32_t>(id) >> 16);
                    const uint64_t bank = ::ga2::call<uint64_t(uint32_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
                        function, self.addr + static_cast<uint32_t>(adjust), sx222a(id == 0xffffffffu ? 0xffffffffu : high),
                        static_cast<uint64_t>(entry) << 32u, sx222a(~id), 1u);
                    const uint32_t index = load<uint32_t>(entry + 0x18u);
                    const uint32_t again = load<uint32_t>(entry + 0x10u);
                    const uint32_t t1 = load<uint32_t>(entry + 0x20u);
                    const uint32_t a3 = load<uint32_t>(table + (index << 2u));
                    const uint32_t a2 = load<uint32_t>(entry + 0x14u);
                    const uint32_t a1 = again == 0xffffffffu ? 0xffffffffu : again & 0xffffu;
                    (void)Sce_ScreamCommandD_C05408(static_cast<uint32_t>(bank), a1, a2, a3, load<uint32_t>(entry + 0x1cu), t1,
                                                    kLoaded222, entry);
                }
                else if (now == 3u)
                {
                    const uint32_t data = load<uint32_t>(entry + 0x24u);
                    if (data != 0u)
                    {
                        store<uint32_t>(entry, load<uint32_t>(entry) | 8u);
                        const uint32_t index = load<uint32_t>(entry + 0x18u);
                        const uint32_t t1 = load<uint32_t>(entry + 0x20u);
                        const uint32_t a2 = load<uint32_t>(entry + 0x14u);
                        const uint32_t t0 = load<uint32_t>(entry + 0x1cu);
                        store<uint32_t>(entry, load<uint32_t>(entry) | 0x80u);
                        store<uint32_t>(entry + 0xcu, 0u);
                        const uint32_t handle = load<uint32_t>(entry + 4u);
                        const uint32_t a3 = load<uint32_t>(table + (index << 2u));
                        (void)Sce_ScreamCommand1D_C05438(handle, data, a2, a3, t0, t1, kDone222, entry);
                        store<uint32_t>(entry + 0x24u, 0u);
                    }
                }
            }
        }
        node = next;
    } while (node != load<uint32_t>(load<uint32_t>(list + 4u)));
}
GA2_END_DISC_NS
