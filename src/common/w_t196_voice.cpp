// t196: the voice request of eigou-1.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00127208; cluster C00664
// Remembers the request (entry at +0xc0, its arguments at +0xc4, +0xc8, +0xcc; +0xa8 = 1) and queues it (C04242, slot 0)
// only when one of the four differs; the arguments are compared as whole registers with the sign-extended words. With
// `active` zero the record is cleared and command 0x14 queued for voice 0. A nonzero `flush` then flushes. Frame 0x10.
void Common_RequestVoice_C00664(gptr<void> self, uint64_t active, uint64_t entry, uint64_t arg1, uint64_t arg2,
                                uint64_t arg3, uint64_t flush)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t at = self.addr;
    const auto word = [](uint32_t address) {
        return static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(address)));
    };
    if (active != 0u)
    {
        const uint64_t previous = word(at + 0xc0u);
        store<uint32_t>(at + 0xa8u, 1u);
        bool queue = true;
        if (entry == previous && arg1 == word(at + 0xc4u) && arg2 == word(at + 0xc8u))
        {
            if (arg3 == word(at + 0xccu))
                queue = false;
        }
        if (queue)
        {
            store<uint32_t>(at + 0xccu, static_cast<uint32_t>(arg3));
            store<uint32_t>(at + 0xc0u, static_cast<uint32_t>(entry));
            store<uint32_t>(at + 0xc4u, static_cast<uint32_t>(arg1));
            store<uint32_t>(at + 0xc8u, static_cast<uint32_t>(arg2));
            (void)C04242(0u, static_cast<int64_t>(entry), arg1, arg1, arg2, arg3);
        }
    }
    else
    {
        store<uint32_t>(at + 0xa8u, 0u);
        store<uint32_t>(at + 0xc0u, 0u);
        store<uint32_t>(at + 0xc4u, 0u);
        store<uint32_t>(at + 0xc8u, 0u);
        store<uint32_t>(at + 0xccu, 0u);
        (void)Game_SoundCommand14_C04307(0u);
    }
    if (flush != 0u)
        (void)Game_SoundFlushIOPCommand_C04241(0u);
}
#endif
GA2_END_DISC_NS
