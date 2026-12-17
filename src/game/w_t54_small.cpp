// t54: small functions of the game proper (descriptive names; every number that differs between the discs is taken from that
// disc's instruction listing).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x002078f8, mugen-1 0x002210f0, mugen-2 0x002093a8, eigou-1 0x0022ddf0, eigou-2 0x00222160; cluster C04214
// Destroys the nested vector object at +0x54 (Game_DestroyNestedVector_C04191 with flags 3; the word is cleared) when it is
// there, then calls Game_ReleasePoolNodeInSlot_C04219(self, slot) for the slot at +0x74 and for the one a stride later (0x14
// on zettai and mugen-2, 0x1c elsewhere), whether or not they hold a node. Game_ReleaseMembers_C04221 does the same
// teardown (releasing the nodes itself) and also clears +0x60 and +0x48; this routine does not.
void Game_DestroyMembers_C04214(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStride = 0x14;
#else
    constexpr uint32_t kStride = 0x1C;
#endif
    using ::ga2::field;
    const uint32_t nested = field<uint32_t>(self, 0x54);
    if (nested != 0u)
    {
        Game_DestroyNestedVector_C04191(gptr<void>(nested), 3u);
        field<uint32_t>(self, 0x54) = 0u;
    }
    uint32_t slot = self.addr + 0x74u;
    for (int32_t remaining = 1; remaining >= 0; --remaining, slot += kStride)
        Game_ReleasePoolNodeInSlot_C04219(self, gptr<void>(slot));
}
GA2_END_DISC_NS
