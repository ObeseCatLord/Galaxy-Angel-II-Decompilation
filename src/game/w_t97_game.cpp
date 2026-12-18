// Wave t97, game area: the CConfigWin1 reset slot C01061, the name copy C01211, the node re-keying C03436, the counted record store
// C03897 and the member vector walk C04116. Names are descriptive except the RTTI vtable slot of C01061. Every number that differs
// between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0013e9e8, mugen-1 0x00140920, mugen-2 0x0013f598, eigou-1 0x00140530, eigou-2 0x00141750; cluster C01061
// CConfigWin1::vfn_2 (RTTI class, db/vtables.tsv slot 2): clears the words +8, +0xc, +0x14 and +0x1c, then calls
// ReturnImmediately_C01064() and Game_ReplaceThreeReferences_C01066(self). v0 is the last callee's (void).
void CConfigWin1_vfn_2(gptr<void> self)
{
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0xC) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x1C) = 0u;
    ReturnImmediately_C01064();
    Game_ReplaceThreeReferences_C01066(self);
}

// orig zettai 0x001475e0, mugen-1 0x0014a420, mugen-2 0x00147e88, eigou-1 0x0014b750, eigou-2 0x0014afe8; cluster C01211
// descriptive name: Libc_strncpy(self + 0x14, src, 0x3e) (self + 0x1c on mugen-1, eigou-1 and eigou-2); the result of strncpy (the
// destination) is left in v0 and returned.
gptr<char> Game_CopyName62_C01211(gptr<void> self, gptr<const char> src)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kName = 0x14u;
#else
    constexpr uint32_t kName = 0x1Cu;
#endif
    return Libc_strncpy(gptr<char>(self.addr + kName), src, 0x3Eu);
}

// orig zettai 0x001d7eb8, mugen-1 0x001f03f8, mugen-2 0x001d9960, eigou-1 0x001fa588, eigou-2 0x001f0fd8; cluster C03436
// descriptive name: the key is Cg_GetWord0C(word +4, word +0x18) (the words are read again for the second call); when it is not
// below 0x44c (unsigned) the node word +0x18 of the list head word +4 is re-sorted with the key - 0x258 (32 bit) and a3 = 0 by
// Common_ReinsertSortedNodeIfAny, whose result is returned. Below 0x44c nothing else happens and v0 is the 1 of the SLTIU.
uint32_t Game_RekeyCgNodeIfLate_C03436(gptr<void> self)
{
    const uint32_t key = Cg_GetWord0C(gptr<void>(field<uint32_t>(self, 4)), gptr<void>(field<uint32_t>(self, 0x18)));
    if (key < 0x44Cu)
        return 1u;
    return Common_ReinsertSortedNodeIfAny(gptr<void>(field<uint32_t>(self, 4)), gptr<void>(field<uint32_t>(self, 0x18)),
                                          key - 0x258u, 0u);
}

// orig zettai 0x001f2d68, mugen-1 0x0020c190, mugen-2 0x001f4820, eigou-1 0x002187b8, eigou-2 0x0020cef0; cluster C03897
// descriptive name: with the signed counter at +0x3c not above 0 the counter is incremented (before the call: the store is in the
// delay slot of the JAL) and Game_StoreFiveFloats_C03898(self, old counter, f12 .. f16) is called, which stores the five floats of the
// arguments untouched; 1 is returned. A positive counter returns 0 without any effect.
uint32_t Game_StoreFiveFloatsNextSlot_C03897(gptr<void> self, float a, float b, float c, float d, float e)
{
    const int32_t count = field<int32_t>(self, 0x3C);
    if (count > 0)
        return 0u;
    field<uint32_t>(self, 0x3C) = static_cast<uint32_t>(count) + 1u;
    Game_StoreFiveFloats_C03898(self, count, a, b, c, d, e);
    return 1u;
}

// orig zettai 0x00201ac0, mugen-1 0x0021b1a8, mugen-2 0x00203568, eigou-1 0x00227e60, eigou-2 0x0021c218; cluster C04116
// descriptive name: over the elements between the words begin and end (at +4 and +8 of the vector header at self + 0x58 on zettai and
// mugen-2, at self + 0x5c on the other discs; both are read once): when begin != end every element
// is visited with Game_VisitTypedMembers_C04110 and the cursor moves on by the element size (0xdc on zettai and mugen-2, 0xe8 on
// mugen-1 and eigou-2, 0xec on eigou-1) until it equals end (compared after the step, as the listing does).
void Game_VisitTypedMemberVector_C04116(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kVector = 0x58u, kStride = 0xDCu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVector = 0x5Cu, kStride = 0xECu;
#else
    constexpr uint32_t kVector = 0x5Cu, kStride = 0xE8u;
#endif
    const gptr<void> vector(self.addr + kVector);
    const uint32_t end = field<uint32_t>(vector, 8);
    uint32_t cursor = field<uint32_t>(vector, 4);
    if (cursor == end)
        return;
    do
    {
        Game_VisitTypedMembers_C04110(gptr<void>(cursor));
        cursor += kStride;
    } while (cursor != end);
}
GA2_END_DISC_NS
