// t46: small functions of the game proper: a forwarder to the child's float setter, a pool node slot release and the
// release of the two pool nodes and the nested vector object held by a larger object. Names are descriptive (no symbols);
// every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register; the pool release tests and takes the whole register.
    uint64_t widen(int32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(word));
    }
}

// orig zettai 0x00289d40, mugen-1 0x002a5fb0, mugen-2 0x0028b850, eigou-1 0x002b3d50, eigou-2 0x002a7030; cluster C06353
// Applies the float t (f12, passed on untouched) to the child object stored at +0x80c (+0xcc4 on mugen-1 and eigou-2, +0xeb0 on
// eigou-1) with Game_SetFloat90And94_C02282. Only the 7 instruction entry routine is translated: the cluster is 608 bytes
// long, the rest of the gap range holds other routines.
void Game_SetChildFloat90And94_C06353(gptr<void> self, float t)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kChild = 0xEB0;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kChild = 0xCC4;
#else
    constexpr uint32_t kChild = 0x80C;
#endif
    Game_SetFloat90And94_C02282(gptr<void>(field<uint32_t>(self, kChild)), t);
}

// orig zettai 0x00207c00, mugen-1 0x00221430, mugen-2 0x002096b0, eigou-1 0x0022e130, eigou-2 0x002224a0; cluster C04219
// Releases the pool node whose pointer is stored in the word at slot (Common_ReleasePoolNode_C00195) and clears the word;
// nothing happens when the word is zero. The first argument is not used.
void Game_ReleasePoolNodeInSlot_C04219(gptr<void> unk_a0, gptr<void> slot)
{
    (void)unk_a0;
    const int32_t node = field<int32_t>(slot, 0);
    if (node == 0)
        return;
    Common_ReleasePoolNode_C00195(widen(node));
    field<uint32_t>(slot, 0) = 0u;
}

// orig zettai 0x00207ca0, mugen-1 0x002214d0, mugen-2 0x00209750, eigou-1 0x0022e1d0, eigou-2 0x00222540; cluster C04221
// Tears down the members of self: the nested vector object at +0x54 (Game_DestroyNestedVector_C04191 with flags 3, then the
// word is cleared), the two pool nodes at +0x74 and +0x74 + stride (0x14 on zettai and mugen-2, 0x1c elsewhere; each one
// released through Common_ReleasePoolNode_C00195 and cleared when nonzero), and finally the words at +0x60 and +0x48.
void Game_ReleaseMembers_C04221(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStride = 0x14;
#else
    constexpr uint32_t kStride = 0x1C;
#endif
    const uint32_t nested = field<uint32_t>(self, 0x54);
    if (nested != 0u)
    {
        Game_DestroyNestedVector_C04191(gptr<void>(nested), 3u);
        field<uint32_t>(self, 0x54) = 0u;
    }
    uint32_t slot = self.addr + 0x74u;
    for (int32_t remaining = 1; remaining >= 0; --remaining, slot += kStride)
    {
        const int32_t node = field<int32_t>(gptr<void>(slot), 0);
        if (node != 0)
        {
            Common_ReleasePoolNode_C00195(widen(node));
            field<uint32_t>(gptr<void>(slot), 0) = 0u;
        }
    }
    field<uint32_t>(self, 0x60) = 0u;
    field<uint32_t>(self, 0x48) = 0u;
}

GA2_END_DISC_NS
