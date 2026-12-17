// Wave t44, game: reference and flag updates of the game proper that feed the Cg bit setter (Cg_SetBit30) and the reference replacer
// (Common_ReplaceReference_C00617). Names are descriptive (no symbols); every number that differs between the discs is taken from that
// disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW and used as a whole 64-bit argument register.
    uint64_t sx(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x203398, mugen-1 0x21cac8, mugen-2 0x204e40, eigou-1 0x229780, eigou-2 0x21db38; cluster C04153
// With the record r at self + 4 + 28 * (word +0xbc) (object words at r+0x58, +0x5c, +0x60, +0x64, +0x68) and the words +0xb4 and
// +0xb8 of self (signed; quotient and remainders by 10 as the listing's DIV / MFHI / MFLO): replaces the references of the objects
// r+0x58 <- self[0x8c + 4 * (+0xb4 % 10)], r+0x5c <- self[0x8c + 4 * (+0xb4 / 10)], r+0x60 <- self[0x8c + 4 * ((+0xb8 - 1) % 10)] (only when
// the word +0xc4 is not 0) and r+0x64 <- self[0x8c + 4 * (+0xb8 % 10)], each only when the object word is not 0 (first argument:
// the word +0x48). A non-zero r+0x60 gets Cg_SetBit30 (flag: +0xc4 != 0). When r+0x68 is not 0 its Cg_SetBit30 flag is 1 when
// (float +0xc8 < float +0xcc ? (+0xc4 != 0 and +0xb8 - 1 >= 10) : +0xb8 >= 10), else 0 (the last call is a tail call; the other
// paths leave a stale v0, so no result is claimed).
void Game_UpdateSlotReferences_C04153(gptr<void> self)
{
    const uint32_t base = self.addr;
    const auto record = [&]() { return base + 4u + field<uint32_t>(self, 0xBC) * 28u; };
    const auto manager = [&]() { return gptr<void>(field<uint32_t>(self, 0x48)); };
    const auto value = [&](uint32_t index) { return field<uint32_t>(gptr<void>(base + (index << 2)), 0x8C); };
    uint32_t object = field<uint32_t>(gptr<void>(record()), 0x58);
    if (object != 0u)
    {
        const int32_t remainder = field<int32_t>(self, 0xB4) % 10;
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(object), sx(value(static_cast<uint32_t>(remainder))));
    }
    object = field<uint32_t>(gptr<void>(record()), 0x5C);
    if (object != 0u)
    {
        const int32_t quotient = field<int32_t>(self, 0xB4) / 10;
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(object), sx(value(static_cast<uint32_t>(quotient))));
    }
    object = field<uint32_t>(gptr<void>(record()), 0x60);
    if (object != 0u)
    {
        int32_t flag = 0;
        if (field<uint32_t>(self, 0xC4) != 0u)
        {
            const int32_t remainder = (field<int32_t>(self, 0xB8) - 1) % 10;
            Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(object), sx(value(static_cast<uint32_t>(remainder))));
            flag = 1;
        }
        object = field<uint32_t>(gptr<void>(record()), 0x60);
        Cg_SetBit30(manager(), gptr<void>(object), flag);
    }
    object = field<uint32_t>(gptr<void>(record()), 0x64);
    if (object != 0u)
    {
        const int32_t remainder = field<int32_t>(self, 0xB8) % 10;
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(object), sx(value(static_cast<uint32_t>(remainder))));
    }
    object = field<uint32_t>(gptr<void>(record()), 0x68);
    if (object == 0u)
        return;
    int32_t flag;
    if (field<float>(self, 0xC8) < field<float>(self, 0xCC))
    {
        if (field<uint32_t>(self, 0xC4) == 0u)
            flag = 0;
        else
            flag = static_cast<int32_t>(field<uint32_t>(self, 0xB8) - 1u) < 10 ? 0 : 1;
    }
    else
    {
        flag = field<int32_t>(self, 0xB8) < 10 ? 0 : 1;
    }
    Cg_SetBit30(manager(), gptr<void>(object), flag);
}
GA2_END_DISC_NS
