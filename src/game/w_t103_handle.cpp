// Wave t103, game: the lazily created RA handle table lookups C03966, C03793 and C03867. Names are descriptive (no symbols); every number that differs
// between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/field.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

// The listings of C03966, C03793 and C03867 all start with the same lazy creation of the table (word kData_Word_2b64c0_t103).
gptr<void> ensureRaHandleTable()
{
    uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);
    if (table == 0u)
    {
        const gptr<void> block = C00059(0x144Cu);
        Common_InitRaHandleTables_C00077(block);
        table = block.addr;
        at<uint32_t>(kData_Word_2b64c0_t103) = table;
    }
    return gptr<void>(table);
}
}

// orig zettai 0x001f8740, mugen-1 0x00211cf8, mugen-2 0x001fa1e8, eigou-1 0x0021e390, eigou-2 0x00212a58; cluster C03966
// descriptive name: when the pointer word kData_Word_2b64c0_t103 is 0 a 0x144c byte object is taken from the default heap (C00059),
// set up by Common_InitRaHandleTables_C00077 (the RA handle tables) and stored to the word. Then the listing jumps (j) to
// HandleTable_GetValue(table, word +0x24 of self), whose result is returned.
uint32_t Game_GetRaHandleValue_C03966(gptr<void> self)
{
    const gptr<void> table = ensureRaHandleTable();
    return HandleTable_GetValue(table, field<uint32_t>(self, 0x24));
}

// orig zettai 0x001eda08, mugen-1 0x002069d0, mugen-2 0x001ef4c0, eigou-1 0x00212b88, eigou-2 0x00207638; cluster C03793
// descriptive name: the table as in C03966, the node of the handle word +0x18 of self (HandleTable_GetValue) goes to
// Game_NoSlotObjectBusy; returns 1 when that is 0 (sltiu v0, v0, 1), else 0.
uint32_t Game_RaHandleNodeNotBusy_C03793(gptr<void> self)
{
    const gptr<void> table = ensureRaHandleTable();
    const uint32_t node = HandleTable_GetValue(table, field<uint32_t>(self, 0x18));
    return Game_NoSlotObjectBusy(gptr<void>(node)) == 0u ? 1u : 0u;
}

// orig zettai 0x001f0600, mugen-1 0x00209a28, mugen-2 0x001f20b8, eigou-1 0x00216050, eigou-2 0x0020a788; cluster C03867
// descriptive name: the table as in C03966, the node of the handle word +0x120 of self. 1 when there is no node (handle does not
// resolve or the slot is empty); else 1 unless 1.5f (0x3FC00000) < |float +0x114 of self - float +0x54 of the node|, then 0.
uint32_t Game_RaHandleNodeNearFloat_C03867(gptr<void> self)
{
    const gptr<void> table = ensureRaHandleTable();
    const uint32_t node = HandleTable_GetValue(table, field<uint32_t>(self, 0x120));
    if (node == 0u)
        return 1u;
    const float diff = field<float>(self, 0x114) - field<float>(gptr<void>(node), 0x54);
    return 1.5f < std::fabs(diff) ? 0u : 1u;
}
GA2_END_DISC_NS
