// t114, game: the scene list reset C01731 and the keyed forwarder C03476 (direct calls of native functions only; the
// functions with a vtable call are in w_t114_game.cpp). Names are descriptive; every number that differs between the discs
// is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t114.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1659d8, mugen-1 0x16ffd8, mugen-2 0x167478, eigou-1 0x173ca8, eigou-2 0x170af8; cluster C01731
// descriptive name: the object at the pointer variable kData_Ptr_2cca6c_t114 supplies two children: the word +0x660 (+0xB00
// on mugen-1 and eigou-2, +0xC6C on eigou-1) goes to Game_InitListNodesBySelector188_C02538, then (the variable read again)
// the word +0x828 (+0xCE0, +0xECC) goes to Game_C06836 (zettai, mugen-2) or Game_SetCgVisibleIfModeMatches (the other discs)
// with (0, 1). Returns nothing.
void Game_InitSceneChildren_C01731()
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFirst = 0xB00u, kSecond = 0xCE0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirst = 0xC6Cu, kSecond = 0xECCu;
#else
    constexpr uint32_t kFirst = 0x660u, kSecond = 0x828u;
#endif
    Game_InitListNodesBySelector188_C02538(gptr<void>(field<uint32_t>(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t114)), kFirst)));
    const gptr<void> second(field<uint32_t>(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t114)), kSecond));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_C06836(second, 0, 1);
#else
    (void)Game_SetCgVisibleIfModeMatches(second, 0, 1);
#endif
}

// orig mugen-1 0x1f1078, eigou-1 0x1fb3b0, eigou-2 0x1f1c58; cluster C03476 (no zettai or mugen-2 code)
// descriptive name: the slots of 8 bytes from +0x50 (4 of them, 6 on eigou-1) are searched in order for a non-zero object whose
// word +8 equals key (the sign-extended word against the whole 64-bit register); the object's child at +0x10, when non-zero, gets
// Game_SetBit4OfWord0AndTimer(child, on, fast) and the search ends there (no match, or a match without child: nothing).
void Game_ForwardBit4ToSlotChild_C03476(gptr<void> self, int64_t key, int64_t on, int64_t fast)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlots = 6u;
#else
    constexpr uint32_t kSlots = 4u; // mugen-1 and eigou-2 listings; zettai and mugen-2 have no copy of the function
#endif
    uint32_t slot = self.addr + 0x50u;
    for (uint32_t index = 0; index < kSlots; ++index, slot += 8u)
    {
        const uint32_t object = at<uint32_t>(slot);
        if (object == 0u)
            continue;
        if (static_cast<int64_t>(field<int32_t>(gptr<void>(object), 8)) != key)
            continue;
        const uint32_t child = field<uint32_t>(gptr<void>(object), 0x10);
        if (child != 0u)
            Game_SetBit4OfWord0AndTimer(gptr<void>(child), on, fast);
        return;
    }
}
GA2_END_DISC_NS
