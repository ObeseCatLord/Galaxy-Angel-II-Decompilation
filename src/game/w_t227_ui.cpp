// t227: two drawing routines of the event screens: the scroll list with its scroll bar, and the choice overlay with its
// title label and message text. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/fpu.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00154c40, mugen-1 0x00158b58, mugen-2 0x00155538, eigou-1 0x0015ab20, eigou-2 0x001599c8; cluster C01403
// Draws the list {+0 sprite list, +4 movie object, +0xc texts, +0x10 count, +0x14 movie index, +0x18 selection, +0x1c top
// row, +0x24 movie title flag}: the sprites, then either the title of the playing movie (its time in frames) or a scroll
// bar with the 24 visible rows and the help. The row and title drawing is the empty routine C00300 and the discarded
// C01402. Frame 0x40: s0..s5 +0..0x28, ra +0x30.
void Game_DrawScrollList_C01403(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t s = self.addr;
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(s)));
    const int32_t movie = static_cast<int32_t>(load<uint32_t>(s + 0x14u));
    if (movie >= 0 &&
        Cg_TestVisible(gptr<void>(load<uint32_t>(s)), gptr<void>(load<uint32_t>(s + 4u))) != 0u)
    {
        if (load<uint32_t>(s + 0x24u) == 0u)
            return;
        const float time = Cg_GetTime(gptr<void>(load<uint32_t>(s)), gptr<void>(load<uint32_t>(s + 4u)));
        const float frames = ::ga2::fdivS(time, ::ga2::floatFromBits(0x3c888888u)) + 0.5f;
        const uint32_t tick = static_cast<uint32_t>(::ga2::cvtWS(frames));
        Common_FillRect_C00301(0x3c, 0x1c, 0x140, 0x18, 0x50000000u);
        const uint32_t slot = (load<uint32_t>(s + 0x14u) << 2) + load<uint32_t>(s + 0xcu);
        const auto wide = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
        (void)Game_FormatDiscarded_C01402(0x40u, 0x20u, gptr<const char>(kData_Str_ScrollListTitle_t227), wide(tick),
                                          wide(load<uint32_t>(slot)), 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f);
        return;
    }
    const uint32_t list = s + 8u;
    const uint32_t count = load<uint32_t>(list + 8u);
    if (count == 0u)
        return;
    const uint32_t top = load<uint32_t>(s + 0x1cu);
    const uint32_t bottom = top + 0x18u;
    const uint32_t end = static_cast<int32_t>(bottom) < static_cast<int32_t>(count) ? bottom : count;
    const int32_t divisor = static_cast<int32_t>(count);
    const uint32_t barTop = static_cast<uint32_t>(
        trap::divLo(static_cast<int32_t>(top * 0x180u), divisor));
    const uint32_t barHeight = static_cast<uint32_t>(
        trap::divLo(static_cast<int32_t>((end - top) * 0x180u), divisor));
    Common_FillRect_C00301(0x20, 0x20, 8, 0x180, 0x80303030u);
    Common_FillRect_C00301(0x20, static_cast<int32_t>(barTop + 0x20u), 8, static_cast<int32_t>(barHeight), 0x80606060u);
    uint32_t row = load<uint32_t>(s + 0x1cu);
    if (static_cast<int32_t>(row) < static_cast<int32_t>(count))
    {
        for (;;)
        {
            (void)load<uint32_t>((row << 2) + load<uint32_t>(list + 4u));
            ReturnImmediately_C00300();
            if (load<uint32_t>(s + 0x18u) == row)
                ReturnImmediately_C00300();
            ++row;
            if (!(static_cast<int32_t>(row) < static_cast<int32_t>(count)))
                break;
            if (!(static_cast<int32_t>(row) < static_cast<int32_t>(load<uint32_t>(s + 0x1cu) + 0x18u)))
                break;
        }
    }
    Game_DrawSaveLoadHelp_C01412();
}

// orig zettai 0x001de498, mugen-1 0x001f6958, mugen-2 0x001dff40, eigou-1 0x00200da8, eigou-2 0x001f7538; cluster C03589
// When the overlay is active (C03610, not C03613) and the object of interface handle 4 is ready (C03295): with bit 3 of
// +0x48 the choice list (C03588), else the title label at +0xa0 (+0xa4 mugen-1 / eigou-2, +0xcc eigou-1) when not empty
// and the message object +0x67c (+0x680, +0x6a8) below it. The colour and position follow the handle's state (C03297)
// and mode (C03298). Frame 0x60: s0..s7 +0..0x38, fp +0x40, ra +0x48, f20 +0x50.
void Game_DrawEventOverlay_C03589(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTitle = 0xccu;
    constexpr uint32_t kMessage = 0x6a8u;
    constexpr uint32_t kStates = 0x13u;
    constexpr uint32_t kGreyBelow = 7u, kTopState = 0xcu, kGreyFrom = 0xdu;
#else
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kTitle = 0xa4u;
    constexpr uint32_t kMessage = 0x680u;
#else
    constexpr uint32_t kTitle = 0xa0u;
    constexpr uint32_t kMessage = 0x67cu;
#endif
    constexpr uint32_t kStates = 0xfu;
    constexpr uint32_t kGreyBelow = 5u, kTopState = 0xau, kGreyFrom = 0xbu;
#endif
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x50u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if (Game_GetBit4OfWord48(self) == 0u)
        return;
    if (Game_GetBit6OfWord48(self) != 0u)
        return;
    const auto handleObject = []
    {
        const gptr<void> table = t104::handleTable();
        const gptr<void> mgr = t104::interfaceMgr();
        return gptr<void>(HandleTable_GetValue(table, Game_GetTableWord4OrDefault(mgr, 4u)));
    };
    if (Game_IsWord1A8SetAndFloat1A4Negative(handleObject()) == 0u)
        return;
    if ((load<uint32_t>(self.addr + 0x48u) & 8u) != 0u)
    {
        Game_DrawChoiceList_C03588(self);
        return;
    }
    int32_t line = 0x178;
    uint32_t color = 0x80000000u;
    const uint32_t state = Game_GetWord1AC(handleObject());
    const uint32_t mode = Game_GetWord1B0(handleObject());
    if (state < kStates)
    {
        if (state < kGreyBelow)
        {
            if (mode == 1u)
                color = 0x80808080u;
        }
        else if (state == kTopState)
            line = 0x18;
        else if (state >= kGreyFrom)
            color = 0x80808080u;
    }
    const float x = static_cast<float>(0x7a);
    if (load<uint8_t>(self.addr + kTitle) != 0u)
    {
        const gptr<void> object = handleObject();
        Game_DrawIconLabel_C03303(object, color, gptr<const uint8_t>(self.addr + kTitle), x, static_cast<float>(line));
        line += 0x16;
    }
    Game_DrawObjectText_C03282(gptr<const uint8_t>(load<uint32_t>(self.addr + kMessage)), 0x00ffffffu, x,
                               static_cast<float>(line));
}
GA2_END_DISC_NS
