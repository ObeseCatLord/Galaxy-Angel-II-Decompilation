// t200: two small wrappers around the clone-sprite and text-run functions.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a5248, eigou-1 0x1aa7d8, eigou-2 0x1a5dd0; cluster C02404
// Game_NewCloneSprite_C02401 on the descriptor at `index` of the table the game object keeps (a tail call).
gptr<void> Game_NewIndexedCloneSprite_C02404(int32_t index, uint64_t matrix, uint32_t word, uint32_t tag, float a,
                                             float b, float c)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTableOffset = 0x728u;
#else
    constexpr uint32_t kTableOffset = 0x664u;
#endif
    const uint32_t game = ::ga2::load<uint32_t>(kData_Ptr_Game_t200);
    const uint32_t table = ::ga2::load<uint32_t>(game + kTableOffset);
    const uint32_t desc = ::ga2::load<uint32_t>(table + (static_cast<uint32_t>(index) << 2));
    return Game_NewCloneSprite_C02401(gptr<void>(desc), matrix, word, tag, a, b, c);
}
#endif

// orig zettai 0x1cea28, mugen-1 0x1e6530, mugen-2 0x1d04c8, eigou-1 0x1f0480, eigou-2 0x1e7110; cluster C03282
// Draws the first +0x1C0C text records of the object (+0x1C08) at (x, y), line gap 4, when that count is above zero.
// The two low bits of +0x1C00 give the alignment: 1 and 2 are passed on, anything else is 0.
void Game_DrawObjectText_C03282(gptr<const uint8_t> self, uint32_t target, float x, float y)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t base = self.addr;
    const int32_t shown = ::ga2::load<int32_t>(base + 0x1c0cu);
    if (shown <= 0)
        return;
    const uint32_t mode = ::ga2::load<uint32_t>(base + 0x1c00u) & 3u;
    const uint32_t align = mode == 1u ? 1u : mode == 2u ? 2u : 0u;
    Common_DrawTextRun_C00282(target, self, ::ga2::load<int32_t>(base + 0x1c08u), shown, align, x, y, 4.0f);
}

GA2_END_DISC_NS
