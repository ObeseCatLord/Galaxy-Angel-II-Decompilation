// Wave t103, game: the lazily created RA handle table users that fill a frame buffer first (C03959, C03712). Names are descriptive (no
// symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The same lazy creation as the lookups of src/game/w_t103_handle.cpp (word kData_Word_2b64c0_t103).
    gptr<void> ensureRaHandleTable2()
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

// orig zettai 0x001f8508, mugen-1 0x00211ac0, mugen-2 0x001f9fb0, eigou-1 0x0021e158, eigou-2 0x00212820; cluster C03959
// descriptive name: the five words of the table kData_Tbl_2e5d50_t103 are copied to the frame (ldl/ldr/lw: 20 bytes at sp + 0),
// the table of C03966 is created when missing, Common_SetBit0OfIndexedWords(table, flag, frame, 5) runs, then
// Cg_SetVisible(word +8 of self, word +0x6c + 4 * i of self, flag == 0) for i = 0, 1. The flag is tested as a whole register
// (sltiu s3, s1, 1), so it is u64 (and passed on to the callee as the register it is).
void Game_SetRaHandleIndexedBitsAndVisible_C03959(gptr<void> self, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x50); // the original's frame; the copy is at sp + 0
    const gptr<int32_t> indices = frame.ptr<int32_t>(0);
    for (uint32_t i = 0; i < 5u; ++i)
        at<uint32_t>(indices.addr + 4u * i) = at<uint32_t>(kData_Tbl_2e5d50_t103 + 4u * i);
    const gptr<void> table = ensureRaHandleTable2();
    const int32_t visible = flag == 0u ? 1 : 0; // sltiu s3, s1, 1
    Common_SetBit0OfIndexedWords(table, static_cast<int64_t>(flag), indices, 5);
    uint32_t word = self.addr + 0x6Cu;
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t obj = at<uint32_t>(word);
        word += 4u;
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 8)), gptr<void>(obj), visible);
    }
}

// orig zettai 0x001e78e8, mugen-1 0x001fffc8, mugen-2 0x001e9390, eigou-1 0x0020a970, eigou-2 0x00200bc8; cluster C03712
// descriptive name: the table is created when missing (kData_Word_2b64c0_t103, as C03966); the node of the handle word +0x14 of self
// gets Game_SetCgPairAndStep(node, x, y) with the floats at +0x60 / +0x64 of self (+0x64 / +0x68 on eigou-1). The word is read again,
// the table created when it is still missing, and the node of the handle word +0x18 gets Game_SetSlotObjectFloatPair with the
// same floats.
void Game_SetRaHandleNodePairs_C03712(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffX = 0x64u, kOffY = 0x68u;
#else
    constexpr uint32_t kOffX = 0x60u, kOffY = 0x64u;
#endif
    const gptr<void> table = ensureRaHandleTable2();
    const uint32_t first = HandleTable_GetValue(table, field<uint32_t>(self, 0x14));
    Game_SetCgPairAndStep(gptr<void>(first), field<float>(self, kOffX), field<float>(self, kOffY));
    const gptr<void> table2 = ensureRaHandleTable2();
    const uint32_t second = HandleTable_GetValue(table2, field<uint32_t>(self, 0x18));
    Game_SetSlotObjectFloatPair(gptr<void>(second), field<float>(self, kOffX), field<float>(self, kOffY));
}
GA2_END_DISC_NS
