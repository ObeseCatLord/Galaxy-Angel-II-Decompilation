#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // LW sign extends before the 64-bit BEQ.
    int32_t findGroup278(uint32_t self, uint64_t value)
    {
        const int32_t count = load<int32_t>(self + 0x50u);
        for (int32_t i = 0; i < count; ++i)
            if (static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self + 0x54u + 4u * static_cast<uint32_t>(i)))) == value)
                return i;
        return -1;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x15da88, eigou-1 0x15fae8, eigou-2 0x15e4b8; cluster C01490
// Set the word corresponding to the first matching group, then update references.
void Game_SetGroupValue_C01490(gptr<void> self, uint64_t value, int64_t mode)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const int32_t i = findGroup278(self.addr, value);
    if (i < 0)
        return;
    const uint32_t v = mode < 0 ? 0u : mode > 3 ? 3u : static_cast<uint32_t>(mode);
    store<uint32_t>(self.addr + 0x7cu + 4u * static_cast<uint32_t>(i), v);
    Game_UpdateGroupReferences_C01474(self);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1578b8, mugen-2 0x159350; cluster C06778
// Set or clear the matching group's bit, then update references.
void Game_SetGroupBit_C06778(gptr<void> self, uint64_t value, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const int32_t i = findGroup278(self.addr, value);
    if (i < 0)
        return;
    const uint32_t bit = 1u << (static_cast<uint32_t>(i) & 31u);
    const uint32_t flags = load<uint32_t>(self.addr + 0xacu);
    store<uint32_t>(self.addr + 0xacu, mode ? flags | bit : flags & ~bit);
    Game_UpdateGroupReferences_C06775(self);
}
#endif
GA2_END_DISC_NS
