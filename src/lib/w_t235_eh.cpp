// t235: the frame description search of the runtime library (libgcc frame.c), beside frame_init (w_t227_eh.cpp).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t215.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t sx235e(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void signal235() { (void)SignalSema(sx235e(load<uint32_t>(kData_Word_FrameObjectSema_t215))); }
}

// orig zettai 0x002624b0, mugen-1 0x0027e0b8, mugen-2 0x00263f60, eigou-1 0x0028ae38, eigou-2 0x0027f128; cluster C05565
// Under the frame object semaphore: finds the registered object (list linked at +0x14) whose range [+0, +4) holds pc
// (unsigned, whole register), initialising an object with no range or no table. A sorted table (+0xc, +0x10 entries,
// each with start +8 and length +0xc) is binary searched after the semaphore is released; an object that could not be
// sorted is searched list by list (C05563). Returns the description or 0. Frame 0x30: s0..s3 +0..0x18, ra +0x20.
gptr<void> Libgcc_FindFde_C05565(uint64_t pc)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    (void)WaitSema(sx235e(load<uint32_t>(kData_Word_FrameObjectSema_t215)));
    uint32_t object = load<uint32_t>(kData_Ptr_FrameObjects_t215);
    for (;;)
    {
        if (object == 0u)
        {
            signal235();
            return gptr<void>(0u);
        }
        uint32_t low = load<uint32_t>(object);
        if (low == 0u)
        {
            frame_init(gptr<void>(object));
            low = load<uint32_t>(object);
        }
        if (!(pc < sx235e(low)) && pc < sx235e(load<uint32_t>(object + 4u)))
            break;
        object = load<uint32_t>(object + 0x14u);
    }

    uint32_t table = load<uint32_t>(object + 0xcu);
    if (table == 0u || table == load<uint32_t>(object + 8u))
    {
        frame_init(gptr<void>(object));
        table = load<uint32_t>(object + 0xcu);
    }
    const uint32_t single = load<uint32_t>(object + 8u);

    if (table != 0u && table != single)
    {
        signal235();
        uint32_t high = load<uint32_t>(object + 0x10u);
        if (high == 0u)
            return gptr<void>(0u);
        uint32_t low = 0u;
        const uint32_t entries = load<uint32_t>(object + 0xcu);
        do
        {
            const uint32_t middle = (low + high) >> 1u;
            const uint32_t entry = load<uint32_t>(entries + (middle << 2u));
            const uint32_t start = load<uint32_t>(entry + 8u);
            if (pc < sx235e(start))
                high = middle;
            else
            {
                if (pc < sx235e(start + load<uint32_t>(entry + 0xcu)))
                    return gptr<void>(entry);
                low = middle + 1u;
            }
        } while (low < high);
        return gptr<void>(0u);
    }

    const uint32_t key = static_cast<uint32_t>(pc);
    gptr<void> found(0u);
    if (table != 0u)
    {
        uint32_t list = load<uint32_t>(table);
        for (;;)
        {
            found = Game_FindListRange_C05563(gptr<void>(list), key);
            if (found.addr != 0u)
                break;
            table += 4u;
            list = load<uint32_t>(table);
            if (list == 0u)
                break;
        }
    }
    else
        found = Game_FindListRange_C05563(gptr<void>(single), key);
    signal235();
    return found;
}
GA2_END_DISC_NS
