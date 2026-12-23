// Wave t211, game: draw callbacks of screen sprites. A callback gets (a0, a1, a2, sprite, object) and, when its
// condition holds, hands the sprite to the sprite painter C00527. Names descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x0016c898, mugen-1 0x00177340, mugen-2 0x0016e338, eigou-1 0x0017b008, eigou-2 0x00177e60; cluster C01885
// Draws the sprite when the object's word +0x170 is set.
void Game_DrawSpriteIfWord170_C01885(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (::ga2::load<uint32_t>(object.addr + 0x170u) != 0u)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001bb950, mugen-1 0x001bd440, mugen-2 0x001bd3f0, eigou-1 0x001c2f68, eigou-2 0x001bdfd8; cluster C02769
// Draws the sprite while the game word "first" is zero and the one before it is not.
void Game_DrawSpriteByGameFlags_C02769(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, gptr<void> sprite)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHide = 0xb98u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kHide = 0xa8cu;
#else
    constexpr uint32_t kHide = 0x600u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t game = ::ga2::load<uint32_t>(kData_Ptr_Game_t211);
    if (::ga2::load<uint32_t>(game + kHide) == 0u && ::ga2::load<uint32_t>(game + kHide - 4u) != 0u)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x0018bbf0, mugen-1 0x00199148, mugen-2 0x0018d690, eigou-1 0x0019e8a8, eigou-2 0x00199cd0; cluster C02316
// a2 selects the picture: 11 while the unit's kind word is 3, else 10. The 64-bit register is compared.
void Game_DrawSpriteForUnitKind_C02316(uint32_t unused_a0, uint32_t unused_a1, int64_t which, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kKind = 0x168u;
#else
    constexpr uint32_t kKind = 0x170u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t unit = ::ga2::load<uint32_t>(object.addr + 0xa0u);
    const uint32_t kind = ::ga2::load<uint32_t>(unit + kKind);
    if (which == (kind == 3u ? 11 : 10))
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x0018be50, mugen-1 0x001993a8, mugen-2 0x0018d8f0, eigou-1 0x0019eb08, eigou-2 0x00199f30; cluster C02319
// Draws the sprite whose number (a2) the table gives for the unit's word +0x2F4 (10 without a unit).
void Game_DrawSpriteForUnitMode_C02319(uint32_t unused_a0, uint32_t unused_a1, int64_t which, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t unit = ::ga2::load<uint32_t>(object.addr + 0xa0u);
    uint32_t mode = 10u;
    if (unit != 0u)
        mode = Game_GetWord2F4(gptr<void>(unit));
    if (::ga2::load<int32_t>(kData_Tab_ValueByMode_t211 + mode * 4u) == which)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x0018beb8, mugen-1 0x00199410, mugen-2 0x0018d958, eigou-1 0x0019eb70, eigou-2 0x00199f98; cluster C02320
// With a unit, a2 = 0x1A / 0x1B / 0x1C draws only while the unit's matching word is set; any other a2 draws.
void Game_DrawSpriteForUnitGauge_C02320(uint32_t unused_a0, uint32_t unused_a1, int64_t which, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirst = 0x214u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFirst = 0x208u;
#else
    constexpr uint32_t kFirst = 0x1d4u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t unit = ::ga2::load<uint32_t>(object.addr + 0xa0u);
    if (unit == 0u)
        return;
    if (which >= 0x1a && which <= 0x1c &&
        ::ga2::load<uint32_t>(unit + kFirst + static_cast<uint32_t>(which - 0x1a) * 0xcu) == 0u)
        return;
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x0018bf50, mugen-1 0x001994a8, mugen-2 0x0018d9f0, eigou-1 0x0019ec08, eigou-2 0x0019a030; cluster C02321
// While the object's state (+0x8C) is 5, draws the sprite whose number (a2) the table gives for word +0x9C.
void Game_DrawSpriteForIndex_C02321(uint32_t unused_a0, uint32_t unused_a1, int64_t which, gptr<void> sprite, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t part = object.addr + 0x60u;
    if (::ga2::load<uint32_t>(part + 0x2cu) != 5u)
        return;
    const uint32_t index = ::ga2::load<uint32_t>(part + 0x3cu);
    if (::ga2::load<int32_t>(kData_Tab_ValueByIndex_t211 + (index << 2)) == which)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001d1110, mugen-1 0x001e8c20, mugen-2 0x001d2bb0, eigou-1 0x001f2bd8, eigou-2 0x001e9800; cluster C03302
void Game_DrawPortraitWindowCallback_C03302(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, uint32_t unused_a3,
                                            gptr<void> object)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2, (void)unused_a3;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Game_DrawPortraitWindow_C03290(object);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001f02d8, eigou-1 0x001fa468, eigou-2 0x001f0eb8; cluster C03432 (no zettai, mugen-2)
void Game_DrawCrossfadeCallback_C03432(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, uint32_t unused_a3, gptr<void> object)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2, (void)unused_a3;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Game_DrawCrossfadePortrait_C03408(object, gptr<void>(0u));
}

// orig mugen-1 0x001f02f8, eigou-1 0x001fa488, eigou-2 0x001f0ed8; cluster C03433 (no zettai, mugen-2)
// As C03432, with the sprite (a3) as the window record.
void Game_DrawCrossfadeWindowCallback_C03433(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, gptr<void> sprite,
                                             gptr<void> object)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Game_DrawCrossfadePortrait_C03408(object, sprite);
}
#endif

GA2_END_DISC_NS
