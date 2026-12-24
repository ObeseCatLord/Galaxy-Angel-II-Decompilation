// Wave t262: sprite wrappers pass the incoming a3 to the common sprite drawer;
// the cursor wrapper passes t0 to the cross-fade routine.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    void drawSprite262(uint64_t sprite)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        Common_DrawSpriteObject_C00527(::ga2::gptr<void>(static_cast<uint32_t>(sprite)));
    }
}

// orig zettai 0x001a69f8, mugen-1 0x001b4348, mugen-2 0x001a8498, eigou-1 0x001b9e00, eigou-2 0x001b4ee0; cluster C02649
// daddu a0, a3, zero in the call delay slot.
void Game_DrawSpriteFromA3_C02649(uint64_t, uint64_t, uint64_t, uint64_t sprite) { drawSprite262(sprite); }

// orig zettai 0x001aa550, mugen-1 0x001b8588, mugen-2 0x001abff0, eigou-1 0x001bdff0, eigou-2 0x001b9120; cluster C02689
// daddu a0, a3, zero in the call delay slot.
void Game_DrawSpriteFromA3_C02689(uint64_t, uint64_t, uint64_t, uint64_t sprite) { drawSprite262(sprite); }

#if !GA2_FAMILY_IS(A)

// orig mugen-1 0x001bb970, eigou-1 0x001c13d8, eigou-2 0x001bc508; cluster C02740
// daddu a0, a3, zero in the call delay slot.
void Game_DrawSpriteFromA3_C02740(uint64_t, uint64_t, uint64_t, uint64_t sprite) { drawSprite262(sprite); }
#endif

// orig zettai 0x001ac298, mugen-1 0x001bb990, mugen-2 0x001add38, eigou-1 0x001c13f8, eigou-2 0x001bc528; cluster C02741
// daddu a0, a3, zero in the call delay slot.
void Game_DrawSpriteFromA3_C02741(uint64_t, uint64_t, uint64_t, uint64_t sprite) { drawSprite262(sprite); }

#if !GA2_FAMILY_IS(A)

// orig mugen-1 0x001bda28, eigou-1 0x001c3550, eigou-2 0x001be5c0; cluster C02778
// daddu a0, a3, zero in the call delay slot.
void Game_DrawSpriteFromA3_C02778(uint64_t, uint64_t, uint64_t, uint64_t sprite) { drawSprite262(sprite); }
#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x001d7ca0, mugen-2 0x001d9748; cluster C07201
// daddu a0, t0, zero in the call delay slot.
void Game_DrawCursorCrossFadeFromT0_C07201(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t cursor)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Game_DrawCursorCrossFade_C07195(::ga2::gptr<void>(static_cast<uint32_t>(cursor)));
}
#endif
GA2_END_DISC_NS
