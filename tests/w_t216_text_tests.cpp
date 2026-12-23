// t216 tests: the menu row text (C01300), the unit labels (C02317, C02318), the text lines (C03586), the choice window
// (C03588) and the unit status value (C02309). Each native is compared with a model that calls the drawing callees with
// texts and positions worked out by hand from the listings. The Shift-JIS lead byte step of C03586 is shown by a
// malformed pair (a lead byte followed by a newline).
#include "w_t216_support.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace draw216
    {
        constexpr uint32_t kObj = 0x00700000u, kRect = 0x00710000u, kUnit = 0x00720000u, kStrings = 0x00730000u,
                           kTables = 0x00740000u, kConfig = 0x00750000u;

        void outline(uint32_t width, int32_t size, uint32_t color, uint32_t text, float x, float y)
        {
            (void)Common_DrawSjisTextNoOutline_C00288(width, size, color, gptr<const uint8_t>(text), x, y);
        }

        // ---------------------------------------------------------------- C01300
        void menuRowCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kCurrent = 0x174u, kRow = 0xe0u, kLine = 0xf8u, kText = 0x2e0u; // 14d890 block
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCurrent = 0x1acu, kRow = 0x100u, kLine = 0x118u, kText = 0x294u; // 152628 block
#else
            constexpr uint32_t kCurrent = 0x19cu, kRow = 0xf0u, kLine = 0x108u, kText = 0x310u; // 150db8 block
#endif
            for (const uint32_t row : {0u, 1u, 3u, 6u, 7u, 0x80000001u})
                for (const uint32_t index : {0u, 2u})
                {
                    const uint32_t line = 1u;
                    const auto seed = [&](World &) {
                        seedGlyphs();
                        std::memset(mem(kObj), 0, 0x800u);
                        put32(kObj + kCurrent, index);
                        put32(kObj + kRow + 4u * index, row);
                        put32(kObj + kLine + 4u * index, line);
                        for (uint32_t r = 0; r < 7u; ++r)
                            str(kObj + kText + (r << 6) + (line << 5), r == 2u ? "Menu" : "Row text");
                        putF(kRect + 0x14u, 320.75f);
                        putF(kRect + 0x18u, 100.9f);
                    };
                    const bool drawn = row >= 1u && row <= 6u;
                    (void)compare(
                        seed,
                        [](World &) { Game_DrawMenuRowText_C01300(gptr<void>(kObj), 1u, 2u, 3u, gptr<void>(kRect)); },
                        [&](World &) {
                            if (!drawn)
                                return;
                            // "Row text": 8 * 18 = 144, a quarter 36, 284.75; "Menu": 4 * 18 / 4 = 18, 302.75
                            const float x = row == 3u ? 302.0f : 284.0f;
                            outline(0x00ffffffu, 0x12, 0xffffffffu, kObj + kText + ((row - 1u) << 6) + (line << 5), x,
                                    100.0f);
                        },
                        __LINE__);
                }
        }

        // ---------------------------------------------------------------- C02317, C02318
        void labelCases()
        {
            // right = 200 + 100.25 = 300.25 -> 300; scaled 100.25 * 0.507 = 50.8 -> 50: x = 250 (249 if subtracted first)
            // bottom = 120 + 40.75 = 160.75 -> 160; scaled 40.75 * 0.5 = 20.4 -> 20: y = 140
            const auto seedRect = [] {
                putF(kRect + 0x14u, 200.0f);
                putF(kRect + 0x24u, 100.25f);
                putF(kRect + 0x38u, 0.507f);
                putF(kRect + 0x18u, 120.0f);
                putF(kRect + 0x28u, 40.75f);
                putF(kRect + 0x3cu, 0.5f);
            };
            const auto seed = [&](World &) {
                seedGlyphs();
                seedRect();
                std::memset(mem(kObj), 0, 0x100u);
                std::memset(mem(kUnit), 0, 0x400u);
                put32(kObj + 0xa0u, kUnit);
                put32(kUnit + 0x164u, kStrings);
                str(kStrings, "Lucky"); // 5 * 16 / 4 = 20
                // the unit's kind: Game_GetWord2F4 reads it at another offset on the later discs
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                put32(kUnit + 0x334u, 3u);
#elif GA2_DISC_IS(EIGOU_1)
                put32(kUnit + 0x354u, 3u);
#else
                put32(kUnit + 0x2f4u, 3u);
#endif
                str(kStrings + 0x20u, "Sharpshooter"); // 12 * 16 / 4 = 48
                str(kStrings + 0x40u, "None");         // 16
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                put32(kData_Table_SlgNames_t216 + 4u * 3u, kStrings + 0x20u);
                put32(kData_Table_SlgNames_t216 + 4u * 10u, kStrings + 0x40u);
#else
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kNames = 0xed0u; // 19ea00 block
#else
                constexpr uint32_t kNames = 0xce4u; // 1992a0 block
#endif
                put32(kData_Ptr_GameTables_t216, kTables);
                put32(kTables + kNames + 4u * 3u, kStrings + 0x20u);
                put32(kTables + kNames + 4u * 10u, kStrings + 0x40u);
#endif
            };
            (void)compare(
                seed,
                [](World &) { Game_DrawUnitNameLabel_C02317(1u, 2u, 3u, gptr<void>(kRect), gptr<void>(kObj)); },
                [](World &) { outline(0u, 0x10, 0xffffffffu, kStrings, 230.0f, 140.0f); }, __LINE__);
            (void)compare(
                seed, [](World &) { Game_DrawUnitKindLabel_C02318(1u, 2u, 3u, gptr<void>(kRect), gptr<void>(kObj)); },
                [](World &) { outline(0u, 0x10, 0xffffffffu, kStrings + 0x20u, 202.0f, 140.0f); }, __LINE__);
            // without a unit: kind 10
            (void)compare(
                [&](World &w) {
                    seed(w);
                    put32(kObj + 0xa0u, 0u);
                },
                [](World &) { Game_DrawUnitKindLabel_C02318(1u, 2u, 3u, gptr<void>(kRect), gptr<void>(kObj)); },
                [](World &) { outline(0u, 0x10, 0xffffffffu, kStrings + 0x40u, 234.0f, 140.0f); }, __LINE__);
        }

        // ---------------------------------------------------------------- C03586
        void lineCases()
        {
            struct Case
            {
                const char *text;
                int64_t lines;
                std::vector<std::string> drawn;
            };
            const std::string wide(50u, 'w');
            const std::vector<Case> cases{
                {"ab\ncd\n\nlast", 10, {"ab", "cd", "", "last"}},
                {"ab\ncd\n\nlast", 2, {"ab", "cd"}},
                {"ab\ncd", 0, {}},
                {"ab\ncd", -1, {}},
                {"ab", static_cast<int64_t>(0x100000000ll), {"ab"}},
                {wide.c_str(), 5, {std::string(44u, 'w'), std::string(6u, 'w')}},
                {"\x81\x40z\nq", 5, {"\x81\x40z", "q"}},
                {"", 3, {""}},
                // a lead byte followed by a newline: the pair is stepped over, so the newline does not end the line
                {"ab\x81\ncd\nq", 5, {"ab\x81\ncd", "q"}},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&](World &) {
                    seedGlyphs();
                    std::memset(mem(kStrings), 0, 0x100u);
                    str(kStrings, k.text);
                };
                int32_t got = 99;
                (void)compare(
                    seed,
                    [&](World &) {
                        got = Game_DrawTextLines_C03586(0x80445566u, k.lines, gptr<const uint8_t>(kStrings), 30.75f,
                                                        40.25f);
                    },
                    [&](World &) {
                        float top = 40.25f;
                        for (size_t i = 0; i < k.drawn.size(); ++i)
                        {
                            str(kScratch, k.drawn[i].c_str());
                            outline(0x00ffffffu, 0x12, 0x80445566u, kScratch, 30.0f,
                                    static_cast<float>(static_cast<int32_t>(top)));
                            top += 22.0f;
                        }
                    },
                    __LINE__);
                GA2T_CHECK(got == static_cast<int32_t>(k.drawn.size()));
            }
        }

        // ---------------------------------------------------------------- C03588
        void choiceCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kSelected = 0x98u, kCount = 0x9cu, kHeight = 0x668u, kLines = 0x4d4u; // 1de2f0 block
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSelected = 0xc4u, kCount = 0xc8u, kHeight = 0x694u, kLines = 0x500u; // 200bf8 block
#else
            constexpr uint32_t kSelected = 0x9cu, kCount = 0xa0u, kHeight = 0x66cu, kLines = 0x4d8u; // 1f67a8 block
#endif
            for (const int32_t selected : {-1, 0, 1})
                for (const int32_t count : {0, 3})
                {
                    const auto seed = [&](World &) {
                        seedGlyphs();
                        std::memset(mem(kObj), 0, 0x800u);
                        put32(kObj + kSelected, static_cast<uint32_t>(selected));
                        put32(kObj + kCount, static_cast<uint32_t>(count));
                        put32(kObj + 0x68u, kTexA);
                        putF(kObj + kHeight, 200.5f);
                        for (uint32_t i = 0; i < 3u; ++i)
                            str(kObj + kLines + 0x41u * i, i == 1u ? "second" : "choice");
                        str(kData_Str_AdvLine_t216, "*");
                        put32(kData_Table_AdvLineTop_t216 + 4u * static_cast<uint32_t>(count), 250u);
                    };
                    (void)compare(
                        seed, [](World &) { Game_DrawChoiceList_C03588(gptr<void>(kObj)); },
                        [&](World &) {
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
                            (void)Gs_SetAlphaPreset(0u, 0u);
#endif
                            if (selected >= 0)
                            {
                                (void)Axl_SetRasterTextureState_C04711(kTexA, 0);
                                Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
                                Axl_SetRect(0, 0, 64, 32);
                                Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, 113.0f, 200.5f, 177.0f, 232.5f);
                                (void)Axl_CopyRecordTail_C04798();
                            }
                            for (int32_t i = 0; i < count; ++i)
                            {
                                const uint32_t color = selected == i ? 0x80808080u : 0x80000000u;
                                const float y = static_cast<float>(250 + 32 * i);
                                outline(0x00ffffffu, 0x12, color, kData_Str_AdvLine_t216, 129.0f, y);
                                outline(0x00ffffffu, 0x12, color, kObj + kLines + 0x41u * static_cast<uint32_t>(i),
                                        155.0f, y);
                            }
                        },
                        __LINE__);
                }
        }

        // ---------------------------------------------------------------- C02309
        void statusCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // 18a878 block
            constexpr uint32_t kYes = 0x1f4u, kNo = 0x1f8u, kFlag = 0x1f0u, kRate = 0x998u, kMode = 0x168u,
                               kModeRate = 0x990u;
#elif GA2_DISC_IS(EIGOU_1)
            // 19d4e8 block
            constexpr uint32_t kYes = 0x238u, kNo = 0x23cu, kFlag = 0x230u, kRate = 0xb78u, kMode = 0x170u,
                               kModeRate = 0xb70u, kLabels = 0xf00u, kBits = 0x17cu;
#else
            // 197e28 block
            constexpr uint32_t kYes = 0x22cu, kNo = 0x230u, kFlag = 0x224u, kRate = 0xa78u, kMode = 0x170u,
                               kModeRate = 0xa70u, kLabels = 0xd14u;
#endif
            struct Case
            {
                int32_t line;
                uint32_t state, unit; // the object's state word, its unit
                uint32_t value;       // the word the line reads
                uint32_t mode, scene, bits;
            };
            const Case cases[] = {
                {0x28, 5u, kUnit, 1u, 0u, 0u, 0u},  {0x2e, 5u, kUnit, 1u, 0u, 0u, 0u},
                {0x29, 4u, kUnit, 1u, 0u, 0u, 0u},  {0x29, 5u, 0u, 1u, 0u, 0u, 0u},
                {0x29, 5u, kUnit, 0u, 0u, 0u, 0u},  {0x29, 5u, kUnit, 2u, 0u, 0u, 0u},
                {0x2a, 5u, kUnit, 0u, 0u, 0u, 0u},  {0x2a, 5u, kUnit, 1u, 0u, 0u, 0u},
                {0x2b, 5u, kUnit, 0u, 0u, 0u, 0u},  {0x2b, 5u, kUnit, 1u, 0u, 0u, 0u},
                {0x2c, 5u, kUnit, 75u, 0u, 0u, 0u}, {0x2c, 5u, kUnit, 8u, 3u, 0u, 0x7fu},
                {0x2d, 5u, kUnit, 75u, 0u, 0u, 0u}, {0x2d, 5u, kUnit, 40u, 3u, 0u, 0u},
                {0x2d, 5u, kUnit, 40u, 3u, 1u, 0u}, {0x2c, 5u, kUnit, 75u, 0u, 0u, 0x80u},
                {0x2d, 5u, kUnit, 75u, 0u, 0u, 0x80u}, {0x2d, 5u, kUnit, 75u, 3u, 0u, 0x80u},
            };
            // label pairs: two yes/no words, the flag's two, the scene's two
            const char *const labels[6]{"no", "yes!", "off", "on flag", "moved", "stay here"};
            static const char *const digits[10]{"0a", "1b", "2c", "3d", "4e", "5f", "6g", "7h", "8i", "9j"};
            constexpr uint32_t kDash = kScratch; // the model's copy of a frame string, outside the compared memory
            for (const Case &k : cases)
            {
                const auto seed = [&](World &) {
                    seedGlyphs();
                    std::memset(mem(kObj), 0, 0x100u);
                    std::memset(mem(kUnit), 0, 0xc00u);
                    put32(kObj + 0x60u + 0x2cu, k.state);
                    put32(kObj + 0xa0u, k.unit);
                    putF(kRect + 0x24u, 100.0f);
                    putF(kRect + 0x28u, 40.0f);
                    putF(kRect + 0x3cu, 0.25f);
                    putF(kRect + 0x14u, 200.5f);
                    putF(kRect + 0x18u, 120.25f);
                    putF(kRect + 0x38u, 0.5f); // x = 250.5 -> 250, y = 150.25 -> 150
                    if (k.line == 0x29 || k.line == 0x28 || k.line == 0x2e)
                        put32(kUnit + kYes, k.value);
                    else if (k.line == 0x2a)
                        put32(kUnit + kNo, k.value);
                    else if (k.line == 0x2b)
                        put32(kUnit + kFlag, k.value);
                    else if (k.line == 0x2c)
                        put32(kUnit + kRate, k.value);
                    else
                        put32(kUnit + kModeRate, k.value);
                    put32(kUnit + kMode, k.mode);
                    put32(kData_SceneSaveLoadGlobalWord_t30, k.scene);
                    for (uint32_t i = 0; i < 6u; ++i)
                    {
                        str(kStrings + 0x20u * i, labels[i]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        put32(kData_Table_SlgLabels_t216 + 4u * i, kStrings + 0x20u * i);
#else
                        put32(kData_Ptr_GameTables_t216, kTables);
                        put32(kTables + kLabels + 4u * i, kStrings + 0x20u * i);
#endif
                    }
                    for (uint32_t i = 0; i < 10u; ++i)
                    {
                        str(kStrings + 0x200u + 4u * i, digits[i]);
                        put32(kData_Table_SlgDigits_t216 + 4u * i, kStrings + 0x200u + 4u * i);
                    }
                    // a one character template with a percent sign further on; on eigou-1 the dash at +8, on the other
                    // discs the function's jump table starts there
#if GA2_DISC_IS(EIGOU_1)
                    const uint8_t text[11]{'q', 0, 0, 0, 0, '%', 0, 0, '-', '-', 0};
#else
                    const uint8_t text[7]{'q', 0, 0, 0, 0, '%', 0};
#endif
                    std::memcpy(mem(kData_Str_SlgPercent_t216), text, sizeof text);
#if GA2_DISC_IS(EIGOU_1)
                    put32(kUnit + kBits, k.bits);
#endif
                };
                (void)compare(
                    seed,
                    [&](World &) {
                        Game_DrawUnitStatusValue_C02309(1u, 2u, k.line, gptr<void>(kRect), gptr<void>(kObj));
                    },
                    [&](World &) {
                        if (k.state != 5u || k.unit == 0u || k.line < 0x29 || k.line > 0x2d)
                            return;
                        const auto wide = [&](uint32_t text, int32_t x) { outline(0u, 0x10, 0xffffffffu, text,
                                                                                  static_cast<float>(x), 150.0f); };
                        const auto narrow = [&](uint32_t text, int32_t x) {
                            (void)Common_DrawSjisTextNarrow_C00289(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(text),
                                                                   static_cast<float>(x), 150.0f);
                        };
                        const auto label = [](uint32_t i) { return kStrings + 0x20u * i; };
#if GA2_DISC_IS(EIGOU_1)
                        if ((k.bits & 0x80u) != 0u && (k.line == 0x2c || (k.line == 0x2d && k.mode != 3u)))
                        {
                            str(kDash, "--");
                            wide(kDash, 250 - 8);
                            return;
                        }
#endif
                        if (k.line == 0x29 || k.line == 0x2a)
                        {
                            // "no" 2 * 4, "yes!" 4 * 4
                            wide(label(k.value != 0u ? 1u : 0u), k.value != 0u ? 250 - 16 : 250 - 8);
                        }
                        else if (k.line == 0x2b)
                        {
                            if (k.value == 0u)
                                wide(label(2u), 250 - 12); // "off"
                            else
                                narrow(label(3u), 250 - 21); // "on flag" 7 * 3
                        }
                        else if (k.line == 0x2d && k.mode == 3u)
                        {
                            (void)Game_GetSceneSaveLoadGlobalWord();
                            if (k.scene == 0u)
                                narrow(label(5u), 250 - 27); // "stay here" 9 * 3
                            else
                                narrow(label(4u), 250 - 15); // "moved" 5 * 3
                        }
                        else
                        {
                            // the digits of the value, then the rest of the template; the length taken before is 1
                            char out[7]{'q', 0, 0, 0, 0, '%', 0};
                            std::memcpy(out, digits[k.value / 10u], 2u);
                            std::memcpy(out + 2, digits[k.value % 10u], 2u);
                            const uint32_t at = k.line == 0x2c ? kDash : kData_Str_SlgPercent_t216;
                            std::memcpy(mem(at), out, 7u);
                            wide(at, 250 - 4);
                        }
                    },
                    __LINE__);
            }
        }
    }

    int runW216Text()
    {
        const int before = ::ga2test::counters().failures;
        draw216::menuRowCases();
        draw216::labelCases();
        draw216::lineCases();
        draw216::choiceCases();
        draw216::statusCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW216Text);
} // namespace tests
GA2_END_DISC_NS
