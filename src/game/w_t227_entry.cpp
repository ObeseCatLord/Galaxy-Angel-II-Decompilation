// t227: draws one entry of the event log screen. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001e2d78, mugen-1 0x001fb340, mugen-2 0x001e4820, eigou-1 0x00205b78, eigou-2 0x001fbf20; cluster C03647
// Draws `entry` at (x, y) in `color` and returns its height, 22 per line plus 22. By its kind (C04011): 0 a message
// (C04012: the speaker's title through the interface object when it has one, then the parsed text lines below it), 1 a
// choice (C04013: an icon and the text of the chosen answer, else a fixed line), 2 a numbered item (C04014: an icon and
// its number as text); any other kind draws nothing. Frame 0x2d0: the text buffer +0 (0x200 bytes), the title +0x200,
// the number +0x240, s0..s5 +0x280, ra +0x2b0, f20 +0x2b8, f21 +0x2c0.
float Game_DrawLogEntry_C03647(gptr<void> self, uint32_t color, gptr<void> entry, float x, float y)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSpeaker = 0x4cu, kFace = 0x52u, kText = 0x80u;
    constexpr uint32_t kChoices = 0x52u, kAnswer = 0x5au;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kSpeaker = 0x3cu, kFace = 0x42u, kText = 0x4cu;
    constexpr uint32_t kChoices = 0x42u, kAnswer = 0x4au;
#else
    constexpr uint32_t kSpeaker = 0x2cu, kFace = 0x34u, kText = 0x40u;
    constexpr uint32_t kChoices = 0x36u, kAnswer = 0x3eu;
#endif
    ::ga2::GuestFrame frame(0x2d0u);
    w114::save(frame, 0x280u, w114::kS0);
    w114::save(frame, 0x298u, w114::kS3);
    w114::save(frame, 0x290u, w114::kS2);
    w114::save(frame, 0x2a0u, w114::kS4);
    store<uint32_t>(frame.addr() + 0x2c0u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(frame.addr() + 0x2b8u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    w114::save(frame, 0x288u, w114::kS1);
    w114::save(frame, 0x2a8u, w114::kS5);
    w114::save(frame, 0x2b0u, w114::kRa);
    const gptr<void> text(frame.addr());
    const uint32_t title = frame.addr() + 0x200u;
    const uint32_t number = frame.addr() + 0x240u;
    const float indent = ::ga2::floatFromBits(0x41900000u); // 18.0
    int32_t lines = 0;
    const uint32_t kind = ShortB3_C04011(entry);
    if (kind == 0u)
    {
        const uint32_t message = static_cast<uint32_t>(Game_GetAddressWhenHalfwordOne_C04012(entry));
        const int32_t speaker = load<int16_t>(message + kSpeaker);
        const gptr<const uint8_t> source(message + kText);
        if (speaker >= 0)
        {
            const uint32_t face = static_cast<uint32_t>(static_cast<int32_t>(load<int8_t>(message + kFace)));
            if (Game_CopyAdvResourceText_C03587(gptr<char>(title), speaker, face) != 0)
            {
                const gptr<void> table = t104::handleTable();
                const gptr<void> mgr = t104::interfaceMgr();
                const gptr<void> object(HandleTable_GetValue(table, Game_GetTableWord4OrDefault(mgr, 4u)));
                Game_DrawIconLabel_C03303(object, color, gptr<const uint8_t>(title), x, y);
            }
            (void)Game_ParseTextToBytes_C03283(text, 0x200, source);
            const float below = (y + indent) + ::ga2::floatFromBits(0x40800000u); // then 4.0
            lines = Game_DrawTextLines_C03586(color, 0x13, gptr<const uint8_t>(text.addr), x, below) + 1;
        }
        else
        {
            (void)Game_ParseTextToBytes_C03283(text, 0x200, source);
            lines = Game_DrawTextLines_C03586(color, 0x14, gptr<const uint8_t>(text.addr), x, y);
        }
    }
    else if (kind == 1u)
    {
        const uint32_t choice = static_cast<uint32_t>(C04013(entry));
        const int32_t count = load<int8_t>(choice + kChoices);
        int32_t chosen = -1;
        for (int32_t i = 0; i < count; ++i)
        {
            if (load<int8_t>(choice + kChoices + 1u) ==
                load<int8_t>(choice + kChoices + 2u + static_cast<uint32_t>(i)))
            {
                chosen = i;
                break;
            }
        }
        Game_DrawIndexedTexture_C03662(self, 0, x, y, 1.0f);
        const float textX = x + indent;
        const uint32_t line = chosen >= 0 ? choice + static_cast<uint32_t>(chosen) * 65u + kAnswer
                                          : kData_Str_LogNoAnswer_t227;
        (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, color, gptr<const uint8_t>(line), textX, y);
        lines = 1;
    }
    else if (kind == 2u)
    {
        const uint32_t item = Game_FindListEntryOfKind4_C04014(entry).addr;
        Game_DrawIndexedTexture_C03662(self, 1, x, y, 1.0f);
        const uint64_t value = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(item + 4u))));
        (void)Libc_sprintf_C05663(gptr<char>(number), gptr<const char>(kData_Str_LogItemFormat_t227), value, 0u, 0u, 0u,
                                  0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        (void)Common_DrawSjisTextNoOutline_C00288(0x00ffffffu, 0x12, color, gptr<const uint8_t>(number), x + indent, y);
        lines = 1;
    }
    return static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(lines) * 22u + 22u));
}
GA2_END_DISC_NS
