// t216: the list of saved games of the save/load scene. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
    // state: entry words from self, 0x30 apart; record: the entry's saved data; names: chapter titles, `nameStride` per chapter
    constexpr uint32_t kState = 0xa98u, kRecord = 0xa8cu, kSelected = 0xcfcu, kCounter = 0xd00u, kConfirm = 0xd08u,
                       kIcons = 0x130u, kNames = 0x14cu, kNameStride = 0xc0u, kNameRecord = 0x5b20u, kChapter = 0x5c40u,
                       kList = 0x44u, kColumn = 0x44u;
    constexpr int32_t kNameIndexArg = 0x14, kLastChapter = 0xa, kFirst = 1, kSize = 0x14;
    constexpr float kRise = 6.0f;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kState = 0xa98u, kRecord = 0xa8cu, kSelected = 0xcfcu, kCounter = 0xd00u, kConfirm = 0xd08u,
                       kIcons = 0x130u, kNames = 0x14cu, kNameStride = 0xc0u, kNameRecord = 0x5b20u, kChapter = 0x5c40u,
                       kList = 0x60u, kColumn = 0x44u;
    constexpr int32_t kNameIndexArg = 0x14, kLastChapter = 0xa, kFirst = 8, kSize = 0x14;
    constexpr float kRise = 6.0f;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kState = 0xbd4u, kRecord = 0xbc8u, kSelected = 0xe38u, kCounter = 0xe3cu, kConfirm = 0xe44u,
                       kIcons = 0x1b8u, kNames = 0x1e8u, kNameStride = 0xe0u, kNameRecord = 0x5b20u, kChapter = 0x5c40u,
                       kList = 0xc8u, kColumn = 0x30u, kMarks = 0x18cu, kMarkImages = 0x1ccu;
    constexpr int32_t kNameIndexArg = 0x18, kLastChapter = 9, kFirst = 1, kSize = 0x14;
    constexpr float kRise = 8.0f;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kState = 0xbd8u, kRecord = 0xbccu, kSelected = 0xe3cu, kCounter = 0xe40u, kConfirm = 0xe48u,
                       kIcons = 0x1b8u, kNames = 0x1ecu, kNameStride = 0xe0u, kNameRecord = 0x5b20u, kChapter = 0x5c40u,
                       kList = 0xc8u, kColumn = 0x30u, kMarks = 0x18cu, kMarkImages = 0x1ccu;
    constexpr int32_t kNameIndexArg = 0x18, kLastChapter = 9, kFirst = 8, kSize = 0x14;
    constexpr float kRise = 8.0f;
#else
    constexpr uint32_t kState = 0xe40u, kRecord = 0xe34u, kSelected = 0x10a4u, kCounter = 0x10a8u, kConfirm = 0x10b4u,
                       kIcons = 0x180u, kNames = 0x1b4u, kNameStride = 0xe0u, kNameRecord = 0x5b60u, kChapter = 0x5c80u,
                       kList = 0x68u, kColumn = 0x30u, kMarks = 0x154u, kMarkImages = 0x194u;
    constexpr int32_t kNameIndexArg = 0x18, kLastChapter = 0xb, kFirst = 1, kSize = 0x12;
    constexpr float kRise = 5.0f;
#endif
    constexpr uint32_t kColor = 0x80808080u;

    uint64_t sx216(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void printT216(int32_t size, uint32_t format, uint64_t a4, uint64_t a5, uint64_t a6, float x, float y)
    {
        const float *f = ::ga2::g_env.ctx->f;
        (void)Common_PrintAlignedText_C00279(0u, size, kColor, gptr<const char>(format), a4, a5, a6, w114::reg(11u), x, y,
                                             f[14], f[15], f[16], f[17], f[18], f[19]);
    }
    void textT216(int32_t size, uint32_t text, float x, float y)
    {
        (void)Common_DrawSjisTextNoOutline_C00288(0u, size, kColor, gptr<const uint8_t>(text), x, y);
    }
}

// orig zettai 0x00152b88, mugen-1 0x00156968, mugen-2 0x00153470, eigou-1 0x00158950, eigou-2 0x00157800; cluster C01352
// Draws the six entries of the saved-game list (40 pixels apart): nothing (state 0), "unused" (1, 2), the chapter line of
// the saved data (3) or "damaged" (4). Under the selected entry the data's five number fields, its picture, and then the
// list of chapter entries of the selected data. The chapter line is animated while it is selected and not yet confirmed.
// mugen-1 and eigou also update each entry's clear mark. The fifth argument is the sprite drawn first. Frame 0x80 (0x90):
// the alpha argument at +0, the rectangle at +0x10, (flag word +0x20 and pointers from +0x24 on mugen-1 and eigou), saves.
void Game_DrawSaveList_C01352(gptr<void> self, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3, gptr<void> sprite)
{
    (void)unk_a1;
    (void)unk_a2;
    (void)unk_a3;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFrame = 0x80u, kSave = 0x20u;
#else
    constexpr uint32_t kFrame = 0x90u, kSave = 0x30u;
#endif
    ::ga2::GuestFrame frame(kFrame);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, kSave + 8u * i, w114::kS0 + i);
    w114::save(frame, kSave + 0x40u, 30u);
    w114::save(frame, kSave + 0x48u, w114::kRa);
    store<float>(sp + kSave + 0x50u, ::ga2::g_env.ctx->f[20]);
    Common_DrawSpriteObject_C00527(sprite);

    const uint32_t object = self.addr;
    bool shown = false;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(sp + 0x20u, 0u);
#if GA2_DISC_IS(MUGEN_1)
    store<uint32_t>(sp + 0x28u, object + 0xcu);
    store<uint32_t>(sp + 0x2cu, object + 0x14u);
#elif GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(sp + 0x24u, object + 0xcu);
    store<uint32_t>(sp + 0x28u, object + 0x18u);
#else
    store<uint32_t>(sp + 0x24u, object + 4u);
    store<uint32_t>(sp + 0x28u, object + 0x10u);
#endif
#endif
    for (uint32_t i = 0; i < 6u; ++i)
    {
        const float x = static_cast<float>(static_cast<int32_t>(kColumn));
        const float y = static_cast<float>(static_cast<int32_t>(0x4du + 0x28u * i));
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        const uint32_t mark = object + kMarks + 4u * i;
        (void)Cg_SetBit30(gptr<void>(load<uint32_t>(object)), gptr<void>(load<uint32_t>(mark)), 0);
#endif
        const uint32_t state = load<uint32_t>(object + kState + 0x30u * i);
        if (state == 1u || state == 2u)
        {
            textT216(0x14, kData_Str_SlotNoData_t216, x, y);
            continue;
        }
        if (state == 4u)
        {
            textT216(0x14, kData_Str_SlotBroken_t216, x, y);
            continue;
        }
        if (state != 3u)
            continue;

#if GA2_DISC_IS(MUGEN_1)
        store<uint32_t>(sp + 0x24u, object + 8u);
#endif
        const uint32_t selected = load<uint32_t>(object + kSelected);
        const uint32_t record = load<uint32_t>(object + kRecord + 0x30u * i);
        int32_t chapter = 0, act = 0;
        uint32_t nameIndex = 0u;
        if (selected == i && load<uint32_t>(object + kConfirm) != 0u)
        {
            const int32_t counter = load<int32_t>(object + kCounter);
            const int32_t quotient = counter / 4;
            chapter = quotient + 1;
            act = counter % 4 + 1;
            bool look = true;
#if !GA2_DISC_IS(EIGOU_1)
            // the first name is not looked up: index 0 is taken as it is
            look = quotient != 0 || act != chapter;
#endif
            if (look)
                nameIndex = Game_GetIndexedWord(
                    gptr<void>(record + 0x124u * static_cast<uint32_t>(counter) + kNameRecord), kNameIndexArg);
        }
        else
        {
            chapter = load<int16_t>(record + kChapter);
            act = load<int16_t>(record + kChapter + 2u);
            nameIndex = Game_GetIndexedWord(gptr<void>(record + kNameRecord), kNameIndexArg);
        }
        const uint32_t name = static_cast<uint32_t>(chapter) * kNameStride + (nameIndex << 5) + object + kNames;

        const uint64_t number = sx216(static_cast<uint32_t>(chapter));
        const uint64_t part = sx216(static_cast<uint32_t>(act));
        uint32_t format = kData_Str_SlotAct_t216;
        uint64_t third = part;
        if ((load<uint32_t>(record) & 2u) != 0u && !(load<uint32_t>(object + kSelected) == i &&
                                                      load<uint32_t>(object + kConfirm) != 0u))
        {
            if (act == 4)
            {
                format = kData_Str_SlotFinal_t216;
                third = w114::reg(10u);
            }
            else
                format = kData_Str_SlotActStar_t216;
        }
        printT216(0x14, format, number, sx216(name), third, x, y);

        if (load<uint32_t>(object + kSelected) == i)
        {
            const uint32_t digits = record + 4u;
            const float row = 327.0f;
            const uint32_t first = load<uint8_t>(digits) + 0x7d0u;
            printT216(0x12, kData_Str_SlotNumber_t216, first, w114::reg(9u), w114::reg(10u), 64.0f, row);
            printT216(0x12, kData_Str_SlotNumber_t216, load<uint8_t>(digits + 1u), w114::reg(9u), w114::reg(10u), 127.0f, row);
            printT216(0x12, kData_Str_SlotNumber_t216, load<uint8_t>(digits + 2u), w114::reg(9u), w114::reg(10u), 164.0f, row);
            printT216(0x12, kData_Str_SlotNumber2_t216, load<uint8_t>(digits + 3u), w114::reg(9u), w114::reg(10u), 206.0f, row);
            printT216(0x12, kData_Str_SlotNumber02_t216, load<uint8_t>(digits + 4u), w114::reg(9u), w114::reg(10u), 239.0f, row);
            const uint32_t icon = load<uint32_t>(object + kIcons + 4u * i);
            if (icon != 0u && load<uint32_t>(object + kConfirm) == 0u)
            {
                (void)Axl_SetRasterTextureState_C04711(sx216(icon), 0);
                store<float>(sp, 1.0f);
                Common_DrawTexturedSprite_C00198(1u, 301.0f, 312.0f, 461.0f, 432.0f, 0.5f, 0.5f, 160.5f, 120.5f, 1.0f);
            }
            shown = true;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            store<uint32_t>(sp + 0x20u, 1u);
#endif
        }
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        if (nameIndex - 1u < 6u)
        {
            const uint64_t manager = sx216(load<uint32_t>(object));
            const uint64_t target = sx216(load<uint32_t>(mark));
            const uint64_t image = sx216(load<uint32_t>(object + kMarkImages + 4u * nameIndex));
            (void)Common_ReplaceReference_C00617(manager, target, image);
            (void)Cg_SetBit30(gptr<void>(load<uint32_t>(object)), gptr<void>(load<uint32_t>(mark)), 1);
        }
#endif
    }
    if (!shown)
        return;

    int32_t chapters = load<int16_t>(
        load<uint32_t>(object + kRecord + 0x30u * load<uint32_t>(object + kSelected)) + kChapter);
    if (chapters > kLastChapter)
        chapters = kLastChapter;
#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
    if (chapters < kFirst)
        return;
#else
    if (chapters <= 0)
        return;
#endif
    uint32_t item = object + kList;
    int32_t n = kFirst;
    do
    {
        (void)Cg_GetRect(gptr<void>(load<uint32_t>(object)), gptr<void>(load<uint32_t>(item)), gptr<float>(sp + 0x10u));
        const float y = load<float>(sp + 0x14u) + kRise;
        printT216(kSize, kData_Str_SlotExtra_t216, sx216(static_cast<uint32_t>(n)), w114::reg(9u), w114::reg(10u),
                  n < 10 ? 502.0f : 498.0f, y);
        ++n;
        item += 4u;
    } while (n <= chapters);
}
GA2_END_DISC_NS
