// Wave t109, game: two leaf routines that build a 32 bit mask from a table of 0x58 byte slot records (gap/game/
// eventmode_to_ramblingrender_04, caller C03917). The block at self holds, per index idx, a count word at self + 4 * idx and
// the records at self + 0x580 * idx + 0x10 (stride 0x58); word 0 of a record is a flag word, word 1 a key. Names are
// descriptive (no symbols). The key's remainder modulo 100 (signed div; the sign stays, sllv uses the low five bits) picks the bit.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // 1 << (key % 100 & 31): the listing's div / mfhi / sllv on 32 bit words (the divisor is constant 100, so the break on a
    // zero divisor can not be reached).
    inline uint32_t bitOfKey(int32_t key)
    {
        const int32_t remainder = key % 100;
        return 1u << (static_cast<uint32_t>(remainder) & 31u);
    }
}

// orig zettai 0x001f31f0, mugen-1 0x0020c618, mugen-2 0x001f4ca8, eigou-1 0x00218c40, eigou-2 0x0020d378; cluster C03903
// descriptive name: ORs the key bit of every record of group idx (count word self[idx]; a count of 0 or less does nothing) whose
// flag word has bit 1 set, or has bits 2 and 3 equal to 1 (flags & 0xc == 4). Returns the mask (sign extended like any word).
uint32_t Game_KeyMaskOfSlotsWithFlag2Or4_C03903(gptr<void> self, int32_t idx)
{
    int32_t count = field<int32_t>(self, static_cast<uint32_t>(idx) * 4u);
    uint32_t mask = 0u;
    if (count > 0)
    {
        uint32_t record = self.addr + static_cast<uint32_t>(idx) * 0x580u + 0x10u;
        do
        {
            const uint32_t flags = field<uint32_t>(gptr<void>(record), 0);
            if ((flags & 2u) != 0u || (flags & 0xCu) == 4u)
                mask |= bitOfKey(field<int32_t>(gptr<void>(record), 4));
            count -= 1;
            record += 0x58u;
        } while (count != 0);
    }
    return mask;
}

// orig zettai 0x001f3280, mugen-1 0x0020c6a8, mugen-2 0x001f4d38, eigou-1 0x00218cd0, eigou-2 0x0020d408; cluster C03904
// descriptive name: the same walk as C03903 with the test "flag word has bit 3 (8) set". Returns the mask.
uint32_t Game_KeyMaskOfSlotsWithFlag8_C03904(gptr<void> self, int32_t idx)
{
    int32_t count = field<int32_t>(self, static_cast<uint32_t>(idx) * 4u);
    uint32_t mask = 0u;
    if (count > 0)
    {
        uint32_t record = self.addr + static_cast<uint32_t>(idx) * 0x580u + 0x10u;
        do
        {
            if ((field<uint32_t>(gptr<void>(record), 0) & 8u) != 0u)
                mask |= bitOfKey(field<int32_t>(gptr<void>(record), 4));
            count -= 1;
            record += 0x58u;
        } while (count != 0);
    }
    return mask;
}
GA2_END_DISC_NS
