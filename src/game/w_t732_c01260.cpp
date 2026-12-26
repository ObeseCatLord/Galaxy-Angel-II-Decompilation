#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1494a0, mugen-1 0x14c708, mugen-2 0x149d08, eigou-1 0x14db60, eigou-2 0x14d320; cluster C01260
// Return the scene word, with Eigou-1's state-byte advance, completion and post-effect callback.
uint32_t C01260(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
#if GA2_DISC_IS(EIGOU_1)
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
#else
    w114::save(frame, 0u, w114::kRa);
#endif
    const uint32_t word = Game_GetWord8(self);
#if GA2_DISC_IS(EIGOU_1)
    if (word != 0u)
    {
        const uint32_t state = load<uint8_t>(self.addr + 0x20u);
        if (state == 1u)
        {
            store<uint8_t>(self.addr + 0x20u, static_cast<uint8_t>(state + 1u));
            return state;
        }
        if (state == 2u)
        {
            store<uint8_t>(self.addr + 0x20u, 0u);
            return C04047(gptr<void>(load<uint32_t>(0x2f82b0u)));
        }
        return 2u;
    }
#endif
    return word;
}
GA2_END_DISC_NS
