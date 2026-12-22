// Wave t166, common: a key is inserted into / erased from every CTaskGroup key tree a bit mask selects. The trees are the
// 16 byte elements of the vector at self+4 (begin) / self+8 (end); bit i of the mask words selects element i.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t word166(uint32_t at) { return ::ga2::load<uint32_t>(at); }
    bool selected166(uint32_t mask, uint32_t index)
    {
        return (word166(mask + (index >> 5) * 4u) & (1u << (index & 31u))) != 0u;
    }
    uint32_t count166(uint32_t end, uint32_t begin) // subu; sra 4; compared unsigned
    {
        return static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 4);
    }
}

// orig zettai 0x00107148, mugen-1 0x001071a8, mugen-2 0x001071d0, eigou-1 0x001071a8, eigou-2 0x001071a8; cluster C00132
// descriptive name: Game_InsertUniqueTaskGroupKey_C06110 of key into every selected tree.
void Common_InsertKeyInMaskedGroups_C00132(::ga2::gptr<void> self, uint32_t key, ::ga2::gptr<const uint32_t> mask)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x58, w114::kRa);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint32_t>(sp, key);
    uint32_t begin = word166(self.addr + 4u);
    uint32_t end = word166(self.addr + 8u);
    if (count166(end, begin) == 0u)
        return;
    uint32_t i = 0u;
    do
    {
        if (selected166(mask.addr, i))
        {
            ::ga2::store<uint32_t>(sp + 4u, word166(sp));
            (void)Game_InsertUniqueTaskGroupKey_C06110(sp + 0x20u, gptr<void>(begin + i * 16u),
                                                       gptr<const uint32_t>(sp + 4u));
            const uint32_t node = word166(sp + 0x20u);
            const uint32_t inserted = word166(sp + 0x24u);
            ::ga2::store<uint32_t>(sp + 0x10u, node);
            ::ga2::store<uint32_t>(sp + 0x14u, inserted);
            end = word166(self.addr + 8u);
            begin = word166(self.addr + 4u);
        }
        ++i;
    } while (i < count166(end, begin));
}

// orig zettai 0x00107430, mugen-1 0x00107490, mugen-2 0x001074b8, eigou-1 0x00107490, eigou-2 0x00107490; cluster C00140
// descriptive name: Game_EraseTaskGroupKey_C06111 of key from every selected tree.
void Common_EraseKeyFromMaskedGroups_C00140(::ga2::gptr<void> self, uint32_t key, ::ga2::gptr<const uint32_t> mask)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint32_t>(sp, key);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kRa);
    uint32_t begin = word166(self.addr + 4u);
    uint32_t end = word166(self.addr + 8u);
    if (count166(end, begin) == 0u)
        return;
    uint32_t i = 0u;
    do
    {
        if (selected166(mask.addr, i))
        {
            ::ga2::store<uint32_t>(sp + 4u, word166(sp));
            (void)Game_EraseTaskGroupKey_C06111(gptr<void>(begin + i * 16u), gptr<const uint32_t>(sp + 4u));
            end = word166(self.addr + 8u);
            begin = word166(self.addr + 4u);
        }
        ++i;
    } while (i < count166(end, begin));
}
GA2_END_DISC_NS
