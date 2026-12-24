// t233 tests of the text, counter, camera, emitter and string helpers. Draws and state changes are compared over the
// whole image with the listing's calls written out here; results and stored words are also checked.
#include "w_t233_support.h"

#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t158.h"

#include <cstdio>
#include <initializer_list>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2test::counters;
    namespace s233
    {
        using namespace t233test;

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kGameAt = 0x002cca6cu, kListFmt = 0x002e4608u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kGameAt = 0x002e8fbcu, kListFmt = 0x00301cd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGameAt = 0x002ce58cu, kListFmt = 0x002e62a8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGameAt = 0x002f7070u, kListFmt = 0x00310348u;
#else
        constexpr uint32_t kGameAt = 0x002ea06cu, kListFmt = 0x00303108u;
#endif
        void string233(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        // the glyph tables and textures the text draws read
        void font233()
        {
            for (uint32_t c = 0x20u; c < 0x7fu; ++c)
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (c - 0x20u) * 12u;
                put32(slot, (c & 15u) * 8u);
                put32(slot + 4u, c);
                put32(slot + 8u, 3u + c % 13u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kTexA);
            put32(kData_Word_AsciiTexture_t196, kTexB);
            put32(kData_Word_AsciiTextureSeen_t196, 0u);
        }

        void printLists()
        {
            constexpr uint32_t kEntries = kVectors233, kRecords = kVectors233 + 0x800u;
            for (const uint32_t count : {0u, 1u, 3u})
            {
                t181test::Fixture f;
                GA2T_CHECK(f.env.ok);
                begin();
                t157test::seedStdio();
                string233(kListFmt, "L%d;");
                string233(kData_Str_EyeHdr_C03257_t158, "E%d;");
                std::memset(mem(kObj233), 0, 0x40u);
                std::memset(mem(kEntries), 0, 0x1000u);
                put32(kObj233 + 4u, kEntries);
                put32(kObj233 + 8u, kEntries + 0x38u * count);
                // list k has k + 1 records of type 2 in its first vector: one header each, nothing else
                for (uint32_t k = 0; k < count; ++k)
                {
                    const uint32_t entry = kEntries + 0x38u * k, records = kRecords + 0x100u * k;
                    put32(entry + 0x8u + 4u, records);
                    put32(entry + 0x8u + 8u, records + 0x24u * (k + 1u));
                    for (uint32_t i = 0; i <= k; ++i)
                        put32(records + 0x24u * i, 2u);
                }
                f.env.prepare();
                (void)invoke<&Game_PrintAllScriptLists_C03263>(f.env, true, kAddr_Game_PrintAllScriptLists_C03263,
                                                               gptr<void>(kObj233));
                GA2T_CHECK(f.env.preserved());
                std::string want;
                for (uint32_t k = 0; k < count; ++k)
                {
                    want += "L" + std::to_string(k) + ";";
                    for (uint32_t i = 0; i <= k; ++i)
                        want += "E" + std::to_string(i) + ";";
                }
                GA2T_CHECK(t157test::printed() == want);
            }
        }

        void duplicate()
        {
            constexpr uint32_t kText = kVectors233;
            for (const char *s : {"", "a", "abc", "a somewhat longer string, over sixteen bytes"})
            {
                uint64_t got = 0u, want = 0u;
                const uint32_t length = static_cast<uint32_t>(std::strlen(s));
                same(
                    [&] {
                        begin();
                        std::memset(mem(kText), 0x77, 0x100u);
                        string233(kText, s);
                    },
                    [&](Env &env) {
                        got = invoke<&Game_DuplicateString_C04095>(env, true, kAddr_Game_DuplicateString_C04095,
                                                                   gptr<const char>(kText));
                        GA2T_CHECK(got != 0u && std::memcmp(mem(static_cast<uint32_t>(got)), s, length + 1u) == 0);
                    },
                    [&] {
                        const gptr<void> copy = C00061(length + 1u);
                        (void)Libc_memcpy(copy, gptr<const void>(kText), length + 1u);
                        want = sx(copy.addr);
                    });
                GA2T_CHECK(got == want);
            }
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        void slotCounter()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kLast = 0x15cu, kLastDigits = 0x160u, kAlpha = 0x144u, kNumbers = 0x148u;
#else
            constexpr uint32_t kLast = 0x124u, kLastDigits = 0x128u, kAlpha = 0x10cu, kNumbers = 0x110u;
#endif
            constexpr uint32_t kSprite = kVectors233, kTextures = kVectors233 + 0x1000u;
            struct Case
            {
                int32_t last, lastDigits, slot;
                int32_t digits; // 0: nothing is drawn
            };
            const Case cases[]{{2, 3, 6, 1},  {2, 3, 7, 1},  {2, 3, 8, 3},   {2, 0, 8, 0},  {2, -1, 8, 0},
                               {2, 3, 9, 0},  {0, 2, 6, 2},  {2, 3, 100, 0}, {-1, 3, 6, 0}, {2, 3, 5, 1}};
            for (const Case &c : cases)
            {
                const int32_t index = c.slot - 6;
                same(
                    [&] {
                        begin();
                        std::memset(mem(kObj233), 0, 0x200u);
                        std::memset(mem(kSprite), 0, 0x40u);
                        for (uint32_t i = 0; i < 12u; ++i)
                        {
                            texture(kTextures + 0x80u * i, 8u + 4u * i, 12u + 2u * i);
                            put32(kObj233 + 0x14u + 4u * i, kTextures + 0x80u * i);
                        }
                        put32(kObj233 + kLast, static_cast<uint32_t>(c.last));
                        put32(kObj233 + kLastDigits, static_cast<uint32_t>(c.lastDigits));
                        putF(kObj233 + kAlpha, 0.75f);
                        for (uint32_t i = 0; i < 4u; ++i)
                            put32(kObj233 + kNumbers + 4u * i, 41u + i);
                        putF(kSprite + 0x18u, 70.5f);
                        putF(kSprite + 0x1cu, 300.25f);
                        const float coefficients[4]{1.0f / 362880.0f, -1.0f / 5040.0f, 1.0f / 120.0f, -1.0f / 6.0f};
                        for (uint32_t i = 0; i < 4u; ++i)
                            putF(kData_AxlSinCoefs + 4u * i, coefficients[i]);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawSlotCounter_C01331>(env, true, kAddr_Game_DrawSlotCounter_C01331,
                                                                   gptr<void>(kObj233), 1u, 2u, c.slot,
                                                                   gptr<void>(kSprite));
                    },
                    [&] {
                        if (c.digits != 0)
                        {
                            const float wave = Axl_Sin(0.75f * floatOf(0x3fc90fdau));
                            const int32_t number =
                                static_cast<int32_t>(get32(kObj233 + kNumbers + static_cast<uint32_t>(index * 4)));
                            Game_DrawNumber_C01315(gptr<void>(kObj233 + 0x14u), c.digits, number, -1, 0, 300.25f, 70.5f, 15.0f,
                                                   wave, 0.75f);
                        }
                    });
            }
        }
#endif

        void labelTable()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kTable = 0x002e65d8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kTable = 0x00303d68u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTable = 0x002e8278u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTable = 0x003125c8u;
#else
            constexpr uint32_t kTable = 0x003051f8u;
#endif
            const uint32_t kinds[14]{0u, 1u, 2u, 3u, 1u, 2u, 0u, 0xffu, 2u, 1u, 0x81u, 0x82u, 2u, 1u};
            const auto xOf = [](uint32_t i) { return static_cast<int32_t>(i * 37u) - 40; };
            const auto yOf = [](uint32_t i) { return 200 - static_cast<int32_t>(i * 23u); };
            same(
                [&] {
                    begin();
                    font233();
                    std::memset(mem(kTable), 0, 14u * 0x2au + 0x10u);
                    for (uint32_t i = 0; i < 14u; ++i)
                    {
                        const uint32_t record = kTable + 0x2au * i;
                        const char text[3]{static_cast<char>('A' + i), static_cast<char>('a' + i), 0};
                        std::memcpy(mem(record), text, 3u);
                        *mem(record + 0x24u) = static_cast<uint8_t>(16u + i);
                        *mem(record + 0x25u) = static_cast<uint8_t>(kinds[i]);
                        put16(record + 0x26u, static_cast<uint16_t>(xOf(i)));
                        put16(record + 0x28u, static_cast<uint16_t>(yOf(i)));
                    }
                },
                [&](Env &env) {
                    (void)invoke<&Game_DrawLabelTable_C04200>(env, true, kAddr_Game_DrawLabelTable_C04200);
                },
                [&] {
                    for (uint32_t i = 0; i < 14u; ++i)
                    {
                        const uint32_t flags = kinds[i] == 2u ? 9u : kinds[i] == 1u ? 10u : 8u;
                        (void)Common_DrawAlignedSjisText_C00277(0u, static_cast<int32_t>(16u + i), 0x80707070u, 0x80000000u,
                                                                flags, gptr<const uint8_t>(kTable + 0x2au * i),
                                                                static_cast<float>(xOf(i)), static_cast<float>(yOf(i)));
                    }
                });
        }

        void ramblingCamera()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kFmt = 0x002e58d8u, kWindow = 0x002b6590u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kFmt = 0x00302fd8u, kWindow = 0x002d2a90u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kFmt = 0x002e7578u, kWindow = 0x002b8090u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFmt = 0x00311818u, kWindow = 0x002e0b10u;
#else
            constexpr uint32_t kFmt = 0x00304458u, kWindow = 0x002d3b10u;
#endif
            constexpr uint32_t kNode = kVectors233, kRows = kBuffer233;
            for (const bool equal : {false, true})
                for (const bool follow : {false, true})
                    same(
                        [&] {
                            begin();
                            t157test::seedStdio();
                            string233(kFmt, "%x/%x/%x ");
                            handles(follow ? kNode : 0u);
                            put32(kData_Word_2b64c0_t103, kTables233);
                            std::memset(mem(kObj233), 0, 0x200u);
                            put32(kObj233 + 0x120u, 0x00070001u);
                            std::memset(mem(kNode), 0, 0x100u);
                            putF(kNode + 0x50u, 4.4f);
                            putF(kNode + 0x54u, 5.5f);
                            putF(kNode + 0x58u, 6.6f);
                            putF(kObj233 + 0x110u, 1.1f);
                            putF(kObj233 + 0x114u, 2.2f);
                            putF(kObj233 + 0x118u, 3.3f);
                            std::memset(mem(kWindow), 0, 0x90u);
                            std::memset(mem(kRows), 0x20, 0x400u);
                            put32(kWindow + 0x0cu, 40u);
                            put32(kWindow + 0x10u, 4u);
                            put32(kWindow + 0x14u, kRows);
                            put32(kWindow + 0x1cu, 4u);
                            put32(kWindow + 0x80u, 7u);
                            put32(kWindow + 0x84u, equal ? 7u : 8u);
                        },
                        [&](Env &env) {
                            (void)invoke<&AdvMode_CRamblingCamera_vfn_2_C03871>(
                                env, true, kAddr_AdvMode_CRamblingCamera_vfn_2_C03871, gptr<void>(kObj233));
                            GA2T_CHECK((*mem(kRows) != 0x20u) == equal);
                        },
                        [&] {
                            Game_FollowRaHandleNode_C03866(gptr<void>(kObj233), 0u);
                            if (equal)
                                Common_AppendFormattedText_C00291(
                                    gptr<void>(kWindow), gptr<const char>(kFmt),
                                    Libgcc_extendsfdf2(floatOf(get32(kObj233 + 0x110u))),
                                    Libgcc_extendsfdf2(floatOf(get32(kObj233 + 0x114u))),
                                    Libgcc_extendsfdf2(floatOf(get32(kObj233 + 0x118u))), 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                    0.0f, 0.0f, 0.0f, 0.0f);
                        });
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void spriteCallback()
        {
            constexpr uint32_t kSprite = kVectors233, kMask = kVectors233 + 0x100u;
            struct Case
            {
                int32_t index;
                uint32_t mask;
                bool cleared;
            };
            const Case cases[]{{10, 1u, false},          {10, 0xfffffffeu, true}, {13, 8u, false},
                               {13, 0xfffffff7u, true},  {41, 0x80000000u, false}, {41, 0x7fffffffu, true},
                               {42, 1u, false},          {9, 0x80000000u, false}};
            for (const Case &c : cases)
                same(
                    [&] {
                        begin();
                        std::memset(mem(kSprite), 0, 0x80u);
                        put32(kSprite + 0xcu, kTexA);
                        *mem(kSprite + 0x10u) = 0x11u;
                        *mem(kSprite + 0x11u) = 0x22u;
                        *mem(kSprite + 0x12u) = 0x33u;
                        *mem(kSprite + 0x13u) = 0x44u;
                        put32(kMask, c.mask);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawSpriteUnlockedBit_C06776>(env, true,
                                                                         kAddr_Game_DrawSpriteUnlockedBit_C06776, 1u, 2u,
                                                                         c.index, gptr<void>(kSprite), gptr<uint32_t>(kMask));
                        GA2T_CHECK(*mem(kSprite + 0x10u) == (c.cleared ? 0u : 0x11u));
                        GA2T_CHECK(*mem(kSprite + 0x11u) == (c.cleared ? 0u : 0x22u));
                        GA2T_CHECK(*mem(kSprite + 0x12u) == (c.cleared ? 0u : 0x33u));
                        GA2T_CHECK(*mem(kSprite + 0x13u) == 0x44u);
                    },
                    [&] {
                        if (c.cleared)
                            std::memset(mem(kSprite + 0x10u), 0, 3u);
                        Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                    });
        }
#endif

        void rearViewCamera()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kIndex = 0x544u, kPart = 0x624u, kFlag = 0xad0u, kView = 0x448u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kIndex = 0x5fcu, kPart = 0x764u, kFlag = 0xda0u, kView = 0x4f0u;
#else
            constexpr uint32_t kIndex = 0x554u, kPart = 0x684u, kFlag = 0xca0u, kView = 0x450u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kUnits = 0x174u; // zettai 1651c8
#else
            constexpr uint32_t kUnits = 0x178u; // mugen-1 16f458, eigou-1 173110, eigou-2 16ff78
#endif
            constexpr uint32_t kHolderAt = kVectors233, kUnit = kBody233, kPartObj = kBody233 + 0x2000u,
                               kNode = kBody233 + 0x2100u, kInfo = kBody233 + 0x2200u, kTable = kBody233 + 0x2400u;
            const float scaled = 10.0f * floatOf(0x3fe66666u);
            for (const uint32_t flag : {0u, 1u})
                for (const uint32_t view : {0u, 1u, 2u})
                    same(
                        [&] {
                            begin();
                            std::memset(mem(kObj233), 0, 0x200u);
                            put32(kObj233 + 0x164u, 0x5a5a5a5au);
                            put32(kObj233 + 0x168u, 0x5a5a5a5au);
                            std::memset(mem(kHolderAt), 0, 0x800u);
                            std::memset(mem(kBody233), 0, 0x3000u);
                            put32(kGameAt, kHolderAt);
                            put32(kHolderAt + kIndex, 2u);
                            put32(kHolderAt + kUnits + 8u, kUnit);
                            put32(kHolderAt + kView, view);
                            put32(kUnit + kPart, kPartObj);
                            put32(kUnit + kFlag, flag);
                            put32(kPartObj, kTable);
                            put16(kTable + 0xa8u, static_cast<uint16_t>(-8));
                            put32(kTable + 0xacu, stubAddress(0));
                            put32(kNode + 0x20u, kInfo);
                            putF(kInfo + 0x24u, 10.0f);
                            vtableSlot(kObj233 + 0xc8u, kVtable233, 0x18u, int16_t{4}, stubAddress(1));
                            stubs().results[0] = {kNode};
                        },
                        [&](Env &env) {
                            (void)invoke<&CRearViewCamera_vfn_2>(env, true, kAddr_CRearViewCamera_vfn_2,
                                                                 gptr<void>(kObj233));
                            GA2T_CHECK(argsAre(0u, sx(kPartObj - 8u), sx(kPartObj)));
                            GA2T_CHECK(get32(kObj233 + 0x160u) == floatBitsOf(scaled));
                            GA2T_CHECK(get32(kObj233 + 0x164u) == (flag == 0u ? 0u : 0x5a5a5a5au));
                            GA2T_CHECK(get32(kObj233 + 0x168u) == (flag == 0u ? 0x41200000u : 0x5a5a5a5au));
                            GA2T_CHECK(stubs().seen.size() >= (view == 1u ? 2u : 1u));
                        },
                        [&] {
                            stubs().results[0] = {kNode};
                            stubs().served.fill(0u);
                            (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(stubAddress(0), sx(kPartObj - 8u), sx(kPartObj));
                            putF(kObj233 + 0x160u, scaled);
                            if (flag == 0u)
                            {
                                put32(kObj233 + 0x164u, 0u);
                                put32(kObj233 + 0x168u, 0x41200000u);
                            }
                            if (view == 1u)
                                Common_ApplyViewObject_C00448(gptr<void>(kObj233));
                        });
        }

        void depthSelect()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kSelect = 0x002cdb10u, kPlanesOn = 0x002cdb14u, kOn = 0x002cdb18u, kOff = 0x002cdb1cu;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kSelect = 0x002ea140u, kPlanesOn = 0x002ea144u, kOn = 0x002ea148u, kOff = 0x002ea14cu;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kSelect = 0x002cf630u, kPlanesOn = 0x002cf634u, kOn = 0x002cf638u, kOff = 0x002cf63cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSelect = 0x002f8240u, kPlanesOn = 0x002f8244u, kOn = 0x002f8248u, kOff = 0x002f824cu;
#else
            constexpr uint32_t kSelect = 0x002eb1f0u, kPlanesOn = 0x002eb1f4u, kOn = 0x002eb1f8u, kOff = 0x002eb1fcu;
#endif
            constexpr uint32_t kSelfAt = kVectors233, kSphere = kVectors233 + 0x100u, kNode = kVectors233 + 0x200u,
                               kPlanes = kVectors233 + 0x400u, kState = kVectors233 + 0x600u;
            // every plane is (0, 0, 0, d) with radius 1: d = 5 is outside (0), 0 crosses (1), -5 is inside (2)
            const struct
            {
                float d;
                int32_t answer;
            } kinds[]{{5.0f, 0}, {0.0f, 1}, {-5.0f, 2}};
            for (const uint32_t planesOn : {0u, 1u})
                for (const auto &k : kinds)
                    for (const uint32_t select : {0u, 1u})
                        for (const uint32_t state : {0u, 1u, 7u})
                        {
                            const bool culled = planesOn != 0u && k.answer == 0;
                            const uint32_t after = planesOn == 0u ? state : culled ? state
                                                   : (select != 0u && k.answer == 1 ? 1u : 0u);
                            uint64_t got = 0u;
                            same(
                                [&] {
                                    begin();
                                    std::memset(mem(kSelfAt), 0, 0x800u);
                                    put32(kSelfAt + 0x10u, kNode);
                                    put32(kSelfAt + 0x18u, kSphere);
                                    putF(kSphere + 0x24u, 1.0f);
                                    identity(kNode + 0x70u);
                                    for (uint32_t i = 0; i < 6u; ++i)
                                        putF(kPlanes + 0x10u * i + 0xcu, k.d);
                                    put32(kState, state);
                                    put32(kPlanesOn, planesOn);
                                    put32(kSelect, select);
                                    put32(kOn, 10u);
                                    put32(kOff, 20u);
                                },
                                [&](Env &env) {
                                    got = invoke<&Game_SelectDepthAndCount_C03694>(
                                        env, true, kAddr_Game_SelectDepthAndCount_C03694, uint64_t{kSelfAt},
                                        uint64_t{kPlanes}, gptr<uint32_t>(kState));
                                    GA2T_CHECK(got == (culled ? 0u : 1u));
                                    GA2T_CHECK(get32(kState) == after);
                                    GA2T_CHECK(get32(kOn) == 10u + (!culled && after != 0u ? 1u : 0u));
                                    GA2T_CHECK(get32(kOff) == 20u + (!culled && after == 0u ? 1u : 0u));
                                },
                                [&] {
                                    if (planesOn != 0u)
                                        (void)Game_ClassifyWorldSphere_C03686(kSelfAt, kPlanes);
                                    if (culled)
                                        return;
                                    if (after != state)
                                    {
                                        put32(kState, after);
                                        (void)Gs_SetZState(4u, after);
                                    }
                                    const uint32_t counter = after != 0u ? kOn : kOff;
                                    put32(counter, get32(counter) + 1u);
                                });
                        }
        }

        void particleStep()
        {
            constexpr uint32_t kEmitter = kVectors233, kDef = kVectors233 + 0x200u, kParticles = kVectors233 + 0x400u;
            struct Case
            {
                float limit, time, dt, timeAfter;
                bool reached;
            };
            const Case cases[]{{0.0f, 1.0f, 0.25f, 1.0f, false},  {-1.0f, 1.0f, 0.25f, 1.0f, false},
                               {2.0f, 1.0f, 0.25f, 1.25f, false}, {2.0f, 1.75f, 0.25f, 2.0f, true},
                               {2.0f, 1.9f, 0.25f, 2.0f, true}};
            // the emitter is finished when its age (dt here) has passed a lifetime that is not negative and nothing is alive
            for (const Case &c : cases)
                for (const float lifetime : {-1.0f, 0.125f, 0.25f, 5.0f})
                for (const uint32_t alive : {0u, 3u})
                    for (const bool present : {false, true})
                    {
                        const bool finished = lifetime >= 0.0f && lifetime <= c.dt && alive == 0u;
                        const uint32_t result = !present || finished || c.reached ? 0u : 1u;
                        same(
                            [&] {
                                begin();
                                std::memset(mem(kEmitter), 0, 0x800u);
                                std::memset(mem(kObj233), 0, 0x40u);
                                put32(kEmitter + 0x10u, kDef);
                                put32(kEmitter + 0x14u, kParticles);
                                put32(kEmitter + 0x1cu, alive);
                                putF(kEmitter + 0x28u, 100.0f); // not yet time to emit
                                putF(kEmitter + 0x24u, lifetime);
                                put32(kObj233 + 0x20u, present ? kEmitter : 0u);
                                putF(kObj233 + 0x24u, c.time);
                                putF(kObj233 + 0x28u, c.limit);
                            },
                            [&](Env &env) {
                                const uint64_t got = invoke<&AdvMode_CParticleEffect_vfn_4_C03513>(
                                    env, true, kAddr_AdvMode_CParticleEffect_vfn_4_C03513, gptr<void>(kObj233), c.dt);
                                GA2T_CHECK(got == result);
                                GA2T_CHECK(get32(kObj233 + 0x24u) == floatBitsOf(present ? c.timeAfter : c.time));
                                GA2T_CHECK(getF(kEmitter + 0x20u) == (present ? c.dt : 0.0f));
                            },
                            [&] {
                                if (!present)
                                    return;
                                Game_UpdateEmitter_C03519(gptr<void>(kEmitter), c.dt);
                                putF(kObj233 + 0x24u, c.timeAfter);
                            });
                    }
        }
    }

    int runW233Misc()
    {
        const int before = counters().failures;
        s233::printLists();
        s233::duplicate();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        s233::spriteCallback();
#else
        s233::slotCounter();
#endif
        s233::labelTable();
        s233::ramblingCamera();
        s233::rearViewCamera();
        s233::depthSelect();
        s233::particleStep();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW233Misc);
}
GA2_END_DISC_NS
