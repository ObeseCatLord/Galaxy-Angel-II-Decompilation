// Wave t96, game: the lookup in the integer keyed map at +0x160 (C02532) and the eigou-1 stream seek C02932. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t96.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x19f360, mugen-1 0x1ad0b0, mugen-2 0x1a0e00, eigou-1 0x1b2b30, eigou-2 0x1adc38; cluster C02532
// descriptive name: finds `key` (the key word is a local at sp + 0 of the original's 0x50 byte frame) in the integer keyed tree at
// self + 0x160 with Game_IntMapFindNode_C06483 (the found node or the header goes to the local word at sp + 0x20) and returns the word
// +0x14 of the node, or 0 when the node is the header (the word at self + 0x164).
uint32_t Game_LookupIntMapValue_C02532(gptr<void> self, int32_t key)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t keyLocal = frame.addr();
    const uint32_t nodeLocal = keyLocal + 0x20u;
    const uint32_t tree = self.addr + 0x160u;
    field<int32_t>(gptr<void>(keyLocal), 0) = key;
    (void)Game_IntMapFindNode_C06483(nodeLocal, gptr<void>(tree), gptr<const int32_t>(keyLocal));
    const uint32_t node = field<uint32_t>(gptr<void>(nodeLocal), 0);
    if (node == field<uint32_t>(gptr<void>(tree), 4))
        return 0u;
    return field<uint32_t>(gptr<void>(node), 0x14);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1c9138; cluster C02932
// descriptive name (the eigou-1 only sibling of Game_SeekStreamIfByteNotBelowActiveSlots_C02925): when the signed script byte 0 of self
// (Common_GetIndexedByte2B) equals the word +0x5f8 of the object the game pointer kData_Ptr_2f7070_t96 names (read after the call), the
// stream of self is moved to its table word 0 (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamIfByteIsGameWord_C02932(gptr<void> self)
{
    const int32_t byte0 = Common_GetIndexedByte2B(self, 0u);
    const gptr<void> object(at<uint32_t>(kData_Ptr_2f7070_t96));
    if (byte0 == field<int32_t>(object, 0x5F8))
    {
        const gptr<uint32_t> table(self.addr);
        const uint32_t word = Common_GetTableWord(table, 0);
        Common_SeekStream(table, static_cast<int32_t>(word));
    }
    return 0u;
}
#endif
GA2_END_DISC_NS
