// Wave t106, common: the string slot comparison C05571 and the link chain flag applier C06107. Names are descriptive (no symbols);
// every number that differs between the discs is taken from that disc's instruction listing (neither function has any).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00262ec8, mugen-1 0x0027ead0, mugen-2 0x00264978, eigou-1 0x0028b850, eigou-2 0x0027fb40; cluster C05571
// descriptive name: a0 and a1 point at two slots that each hold a string pointer. The whole registers are compared first: the same
// slot (a1 == a0) is equal (1) without reading anything; otherwise the strings the slots hold go to Libc_strcmp and the result is 1
// when it returns 0, else 0. The registers are 64 bit (BEQ), only their low words are used as addresses.
uint32_t Common_StringSlotsEqual_C05571(uint64_t slotA, uint64_t slotB)
{
    if (slotB != slotA)
    {
        const uint32_t first = field<uint32_t>(gptr<void>(static_cast<uint32_t>(slotA)), 0);
        const uint32_t second = field<uint32_t>(gptr<void>(static_cast<uint32_t>(slotB)), 0);
        if (Libc_strcmp(gptr<const char>(first), gptr<const char>(second)) != 0)
            return 0u;
    }
    return 1u;
}

// orig zettai 0x0027e990, mugen-1 0x0029a4f0, mugen-2 0x00280450, eigou-1 0x002a7270, eigou-2 0x0029b570; cluster C06107
// descriptive name: the object of link entry idx of self (C00112, a2 is passed on as its index) and, while the object is not null,
// the word at *flagPtr (read again before every object) goes to C06091 with the object; the next object of the chain is taken with
// C06092. Like C06105 for a single entry. Returns nothing (v0 is scratch).
void Common_ApplyFlagWordToLinkChain_C06107(gptr<void> self, gptr<void> flagPtr, int32_t idx)
{
    gptr<void> object = Common_ObjectOfLink(self, idx);
    if (object.addr == 0u)
        return;
    do
    {
        const int32_t flag = field<int32_t>(flagPtr, 0);
        Common_C06091(object, static_cast<int64_t>(flag));
        object = Common_OffsetNullableMember_C06092(object);
    } while (object.addr != 0u);
}
GA2_END_DISC_NS
