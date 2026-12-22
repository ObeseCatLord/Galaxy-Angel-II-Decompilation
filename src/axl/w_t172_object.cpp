// t172: the routine that runs the callbacks of a render object.
#include "ga2gen.h"

#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00237898, mugen-1 0x002512f8, mugen-2 0x00239348, eigou-1 0x0025dff8, eigou-2 0x00252368; cluster C04840
// Descriptive name. `object` (null: nothing) has a pipeline at +4, a parameter at +8, a count of extra words at +0xc and a
// flag at +0x10; the words start at +0x20. With a pipeline: makes it current, sets the current state word from the
// selected words 5 and 4 (word 4 nonzero: 3, or 2 when word 5 is 0; else whether word 5 is nonzero), then calls the
// pipeline's callbacks +0x34 (with `override`'s first word, or the parameter when `override` is 0), +0x2c (optional), +0x1c,
// +0x30 and, when the flag is set, +0x78 (packet buffer, data behind the extra words; its result in words moves the buffer
// base). Finally, when the count is nonzero, queues a DMA call tag to the extra words.
void Axl_RunObjectCallbacks_C04840(uint64_t object, uint64_t override)
{
    ::ga2::GuestFrame frame(0x40u);
    t115::spill(frame, 0x10u, 16u);
    t115::spill(frame, 0x18u, 17u);
    t115::spill(frame, 0x20u, 18u);
    t115::spill(frame, 0x28u, 19u);
    t115::spill(frame, 0x30u, 20u);
    t115::spill(frame, 0x38u, 31u);
    if (object == 0u)
        return;
    const uint32_t self = static_cast<uint32_t>(object);
    const uint32_t count = at<uint32_t>(self + 0xcu);
    const uint32_t words = self + 0x20u;
    const uint32_t pipeline = at<uint32_t>(self + 4u);
    const uint32_t behind = words + (count << 2);
    if (pipeline != 0u)
    {
        Axl_SetCurrentObject_C04725(t115::word(pipeline));
        const uint32_t sp = frame.addr();
        (void)Axl_CopySelectedWord_C04624(5u, gptr<void>(sp));
        (void)Axl_CopySelectedWord_C04624(4u, gptr<void>(sp + 4u));
        uint32_t state;
        if (at<uint32_t>(sp + 4u) != 0u)
            state = at<uint32_t>(sp) == 0u ? 2u : 3u;
        else
            state = at<uint32_t>(sp) != 0u ? 1u : 0u;
        (void)Axl_SetObjectWord10(state);
        const uint32_t first = at<uint32_t>(pipeline + 0x34u);
        if (override == 0u)
            ::ga2::call<void(uint64_t)>(first, t115::word(at<uint32_t>(self + 8u)));
        else
            ::ga2::call<void(uint64_t)>(first, t115::word(at<uint32_t>(static_cast<uint32_t>(override))));
        const uint32_t optional = at<uint32_t>(pipeline + 0x2cu);
        if (optional != 0u)
            ::ga2::call<void()>(optional);
        ::ga2::call<void()>(at<uint32_t>(pipeline + 0x1cu));
        ::ga2::call<void()>(at<uint32_t>(pipeline + 0x30u));
        if (at<uint32_t>(self + 0x10u) != 0u)
        {
            const uint32_t buffer = Axl_FlipPacketBuffer().addr;
            const uint32_t used = ::ga2::call<uint32_t(uint64_t, uint64_t)>(at<uint32_t>(pipeline + 0x78u), t115::word(buffer),
                                                                          t115::word(behind));
            Axl_SetPacketBase(buffer + (used << 2));
        }
    }
    if (at<uint32_t>(self + 0xcu) != 0u)
        Axl_AddCallTag(words);
}
GA2_END_DISC_NS
