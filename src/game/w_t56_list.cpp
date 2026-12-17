// Wave t56, game: the active-entry list builder of a 16-entry table (C03546). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001dc9b0, mugen-1 0x001f5050, mugen-2 0x001de458, eigou-1 0x001ff3c8, eigou-2 0x001f5c30; cluster C03546
// descriptive name: self holds 16 entries i (flag word at +0xa8 + 0x18 * i, halfword at +0xb0 + 0x18 * i, an object word at +0x68 +
// 4 * i). Each entry whose flag word has bit 0 set and bit 2 clear is appended to the list out (count at +0, then records of 12
// bytes from +4): the index i (word +0), Common_GetWord10OfWord0OrMinus1 of the object word's address (word +4), the halfword
// (+8) and Common_GetWord18OfWord0 of the same address (halfword +10). The count of appended records is stored last.
void Game_CollectActiveEntries_C03546(gptr<void> self, gptr<void> out)
{
    uint32_t record = out.addr + 4u;
    uint32_t objAddr = self.addr + 0x68u;
    uint32_t flagOff = 0xA0u;
    int32_t count = 0;
    for (int32_t i = 0; i < 0x10; ++i)
    {
        const uint32_t flags = field<uint32_t>(self, 8u + flagOff);
        if ((flags & 1u) != 0u && (flags & 4u) == 0u)
        {
            field<int32_t>(gptr<void>(record), 0) = i;
            count = count + 1;
            const int32_t first = Common_GetWord10OfWord0OrMinus1(gptr<void>(objAddr));
            field<int32_t>(gptr<void>(record), 4) = first;
            field<uint16_t>(gptr<void>(record), 8) = field<uint16_t>(self, 0x10u + flagOff);
            const uint32_t second = Common_GetWord18OfWord0(gptr<void>(objAddr));
            field<uint16_t>(gptr<void>(record), 10) = static_cast<uint16_t>(second);
            record += 0xCu;
        }
        objAddr += 4u;
        flagOff += 0x18u;
    }
    field<int32_t>(out, 0) = count;
}
GA2_END_DISC_NS
