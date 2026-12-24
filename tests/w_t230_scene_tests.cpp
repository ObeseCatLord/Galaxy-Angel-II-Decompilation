// t230: the draws, task steps and destructors. Each native runs as a guest entry on a seeded world and the whole memory
// image is compared with the one the written-out callee sequence leaves (t213 harness); stored words are also checked.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/data_addr_wave_t38.h"
#include "w_t157_support.h"
#include "w_t213_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t213test;

    namespace
    {
        constexpr uint32_t kObj230 = 0x00700000u, kRect230 = 0x00701000u, kNames230 = 0x00702000u, kText230 = 0x00703000u,
                           kList230 = 0x00704000u, kTables230 = 0x00710000u, kMode230 = 0x00720000u, kMgr230 = 0x00721000u,
                           kPanels230 = 0x00722000u, kDb230 = 0x00730000u, kEntries230 = 0x00733000u,
                           kClumpPool230 = 0x00740000u, kMatrixSource230 = 0x00750000u, kCgObj230 = 0x00751000u,
                           kQueue230 = 0x00752000u, kManagerWords230 = 0x00753000u;
        constexpr uint32_t kHandle230 = 0x00070001u, kBlockSlot230 = 0x00754000u, kParam230 = 0x00755000u;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kView230 = 0x4f0u, kCg230 = 0x500u, kOwner230 = 0xe68u, kBusy230 = 0x3ecu, kModel230 = 0x764u,
                           kClumps230 = 0x734u, kGuard230 = 0xd94u, kCurrent230 = 0xd90u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kView230 = 0x448u, kGuard230 = 0x704u, kCurrent230 = 0x700u;
#else
        constexpr uint32_t kView230 = 0x450u, kCg230 = 0x460u, kOwner230 = 0xc7cu, kBusy230 = 0x3bcu, kModel230 = 0x684u,
                           kClumps230 = 0x670u, kGuard230 = 0xba8u, kCurrent230 = 0xba4u;
#endif

        inline uint64_t sx230(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // a handle table whose slot 1 (generation 7) holds `value`
        void handles230(uint32_t value)
        {
            std::memset(mem(kTables230), 0, 0x400u);
            put32(kTables230 + 4u, kTables230 + 0x100u);
            put32(kTables230 + 8u, kTables230 + 0x108u);
            put32(kTables230 + 0x14u, kTables230 + 0x120u);
            put32(kTables230 + 0x18u, kTables230 + 0x128u);
            put32(kTables230 + 0x104u, value);
            put32(kTables230 + 0x124u, 7u);
            put32(kTables230 + 0x20u, kTables230 + 0x200u);
            put32(kTables230 + 0x24u, kTables230 + 0x200u);
            put32(kTables230 + 0x28u, kTables230 + 0x210u);
            put32(kTables230 + 0x2cu, kTables230 + 0x220u);
            put32(kData_Ptr_HandleTables_t230, kTables230);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu); // the task objects hold no handle
        }

        // the glyph tables and textures the text draws read
        void font230()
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
        void string230(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        // ---------------------------------------------------------------------------------- the model set draws
        template <auto Fn>
        void modelDraw(uint32_t entry, uint32_t testEnable, bool preset)
        {
            for (const uint32_t view : {0u, 5u})
                for (const int32_t count : {2, 1, 0, -3})
                {
                    uint64_t result = 99u;
                    same(
                        [&] {
                            put32(kGame + kView230, view);
                            put32(kObj230 + 0x64u, kModel);
                            put32(kClump + 0x1cu, static_cast<uint32_t>(count));
                            put32(kData_Ptr_RenderParam_t230, kParam230);
                            for (uint32_t i = 0; i < 16u; ++i)
                                put32(kParam230 + 4u * i, 0x80fedc01u + i);
                        },
                        [&](Env &env) { result = invoke<Fn>(env, true, entry, gptr<void>(kObj230)); },
                        [&] {
                            if (view == 0u)
                                return;
                            (void)Gs_SetZStateContext(0u, testEnable, 2u, 0u);
                            if (preset)
                                (void)Gs_SetAlphaPreset(0u, 1u);
                            AxlPlgSetPlugInID(1u);
                            (void)Gs_SetZState(6u, 0u);
                            (void)Gs_SetZState(5u, 0u);
                            (void)Gs_SetZState(4u, 1u);
                            (void)Axl_SetRenderParam7_C04746(kParam230);
                            Axl_SetFlag(4);
                            (void)EffectModelClumpUpdateFrame(sx230(kClump), gptr<float>(kModel + 0x10u));
                            for (int32_t i = 0; i < count; ++i)
                                (void)AxlAtomicRender(sx230(get32(kList + 0x20u * static_cast<uint32_t>(i))));
                            if (preset)
                                (void)Gs_SetAlphaPreset(0u, 0u);
                            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                        });
                    GA2T_CHECK(result == 1u);
                }
        }

        // ---------------------------------------------------------------------------------- C00572
        void bufferedPoints()
        {
            for (const uint32_t type : {2u, 1u, 3u})
                for (const uint8_t previous : {uint8_t{0}, uint8_t{1}, uint8_t{0xff}, uint8_t{0x7f}})
                    for (const int32_t count : {3, 1})
                    {
                        const uint32_t which = static_cast<uint32_t>(static_cast<int8_t>(previous) + 1) & 1u;
                        uint64_t result = 99u;
                        same(
                            [&] {
                                put32(kData_Obj_PointTables_t190 + 0x10u + 4u, 1u);
                                put32(kData_Obj_PointTables_t190 + 0x30u + 4u, 2u);
                                put32(kData_AxlState_t160, get32(kData_AxlState_t160) & ~1u); // no packet is open
                                put32(kObj230 + 8u, type);
                                put32(kObj230 + 0x28u, kData);
                                put32(kData + 4u, 1u);
                                put32(kData + 8u, static_cast<uint32_t>(count));
                                put32(kData + 0x10u, kDrawBuffer);
                                put32(kData + 0x14u, kDrawBuffer + 0x4000u);
                                mem(kData + 0x18u)[0] = 0x55u;
                                mem(kData + 0x19u)[0] = previous;
                                for (uint32_t i = 0; i < 4u; ++i)
                                {
                                    putF(kData + 0x1cu + 12u * i, 1.5f + static_cast<float>(i));
                                    putF(kData + 0x20u + 12u * i, -2.0f * static_cast<float>(i));
                                    put32(kData + 0x24u + 12u * i, 0xff804020u + i);
                                }
                            },
                            [&](Env &env) {
                                result = invoke<&Common_DrawBufferedColorPoints_C00572>(
                                    env, true, kAddr_Common_DrawBufferedColorPoints_C00572, gptr<void>(kObj230));
                            },
                            [&] {
                                if (type != 2u)
                                    return;
                                mem(kData + 0x18u)[0] = static_cast<uint8_t>(which);
                                (void)Common_DrawColorPoints_C00523(gptr<void>(kDrawBuffer + 0x4000u * which), 1,
                                                                    gptr<void>(kData + 0x1cu), count);
                            });
                        GA2T_CHECK(result == (type == 2u && count >= 2 ? 1u : 0u));
                    }
        }

        // ---------------------------------------------------------------------------------- C06755
#if !GA2_DISC_IS(EIGOU_1)
        void numberedName()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kNumber = 0x90u, kNamesAt = 0x9cu;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kNumber = 0x8cu, kNamesAt = 0x98u;
#else
            constexpr uint32_t kNumber = 0x90u, kNamesAt = 0xa0u;
#endif
            struct Case
            {
                uint8_t alpha;
                uint32_t colour, number;
            };
            for (const Case c : {Case{0x40u, 0x20808080u, 0u}, Case{0xffu, 0x80808080u, 2u}, Case{0x01u, 0x00808080u, 1u}})
            {
                same(
                    [&] {
                        t157test::seedStdio();
                        font230();
                        std::memset(mem(kObj230), 0, 0x200u);
                        put32(kObj230 + kNumber, c.number);
                        put32(kObj230 + kNamesAt, kNames230);
                        mem(kRect230 + 0x13u)[0] = c.alpha;
                        putF(kRect230 + 0x14u, 100.25f);
                        putF(kRect230 + 0x18u, 60.5f);
                        for (uint32_t i = 0; i < 3u; ++i)
                        {
                            char name[4] = {'n', static_cast<char>('A' + i), 'z', 0};
                            string230(kNames230 + 0x44u * i + 4u, name);
                        }
                        string230(kData_Str_PanelNumber_t230, "%d:%d:%d");
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawNumberedName_C06755>(env, true, kAddr_Game_DrawNumberedName_C06755,
                                                                    gptr<void>(kObj230), uint64_t{11u}, uint64_t{22u},
                                                                    uint64_t{33u}, gptr<void>(kRect230));
                    },
                    [&] {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        (void)Libc_sprintf_C05663(gptr<char>(kScratch), gptr<const char>(kData_Str_PanelNumber_t230),
                                                  sx230(c.number + 1u), 33u, sx230(kRect230), 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x14, c.colour, gptr<const uint8_t>(kScratch), 108.25f,
                                                                  62.5f);
#else
                        (void)Common_DrawNumber_C00281(0u, 0x14, c.colour, 5u, 0, static_cast<int32_t>(c.number + 1u),
                                                       130.25f, 62.5f);
#endif
                        (void)Common_DrawSjisTextNoOutline_C00288(
                            0u, 0x14, c.colour, gptr<const uint8_t>(kNames230 + 0x44u * c.number + 4u), 144.25f, 62.5f);
                    });
            }
        }
#endif

        // ---------------------------------------------------------------------------------- C03604
        void fadedTexture()
        {
            struct Case
            {
                float opacity;
                int32_t level;
            };
            for (const Case c : {Case{1.0f, 128}, Case{0.5f, 64}, Case{0.0078125f, 1}, Case{0.0077f, 0}, Case{0.0f, 0},
                                 Case{-1.0f, -128}, Case{0.79f, 101}})
            {
                same(
                    [] {},
                    [&](Env &env) {
                        (void)invoke<&Game_DrawTextureFaded_C03604>(env, true, kAddr_Game_DrawTextureFaded_C03604,
                                                                    gptr<void>(kTexA), 3u, 10.25f, 20.5f, c.opacity);
                    },
                    [&] {
                        if (c.level <= 0)
                            return;
                        (void)Axl_SetRasterTextureState_C04711(sx230(kTexA), 0);
                        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(c.level));
                        Axl_SetRect(0, 0, 64, 32);
                        Axl_SetRecordCorners4_2cf4a0(3u, 10.25f, 20.5f, 74.25f, 52.5f);
                        (void)Axl_CopyRecordTail_C04798();
                    });
            }
        }

        // ---------------------------------------------------------------------------------- C02651
        void centredName()
        {
            struct Case
            {
                const char *text;
                float column, row;
            };
            // x = 320.75 + 100 - 50 = 370.75, y = 200.5 + 40 - 10 = 230.5, both truncated; half width is 4 per byte
            for (const Case c : {Case{"abcd", 354.0f, 230.0f}, Case{"", 370.0f, 230.0f}, Case{"abcdefghi", 334.0f, 230.0f}})
            {
                same(
                    [&] {
                        font230();
                        put32(kObj230 + 0x120u, kMgr230);
                        put32(kMgr230 + 0x164u, kText230);
                        string230(kText230, c.text);
                        putF(kRect230 + 0x14u, 320.75f);
                        putF(kRect230 + 0x18u, 200.5f);
                        putF(kRect230 + 0x24u, 100.0f);
                        putF(kRect230 + 0x28u, 40.0f);
                        putF(kRect230 + 0x38u, 0.5f);
                        putF(kRect230 + 0x3cu, 0.25f);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawCentredName_C02651>(env, true, kAddr_Game_DrawCentredName_C02651, 1u, 2u, 3u,
                                                                   gptr<void>(kRect230), gptr<void>(kObj230));
                    },
                    [&] {
                        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(kText230),
                                                                  c.column, c.row);
                    });
            }
        }

        // ---------------------------------------------------------------------------------- C03660
        void resourceLabel()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kIcon = 0xdcu, kSize = 0x4cu;
#else
            constexpr uint32_t kIcon = 0xc4u, kSize = 0x48u;
#endif
            for (const int32_t key : {5, 6})
                for (const bool lazy : {false, true})
                {
                    const auto seed = [&] {
                        t181test::seedDefaultHeap();
                        font230();
                        handles230(kObj230);
                        std::memset(mem(kObj230), 0, 0x200u);
                        put32(kObj230 + kIcon, kTexA);
                        std::memset(mem(kMgr230), 0, 0x80u);
                        put32(kMgr230 + 4u + 16u, kHandle230);
                        put32(kData_Ptr_InterfaceMgr_t230, lazy ? 0u : kMgr230);
                        put32(kData_Ptr_2d4820, kDb230);
                        put32(kDb230 + 8u, kDb230 + 0x1000u);
                        put32(kDb230 + 0x1004u, kDb230 + 0x1100u);
                        put32(kDb230 + 0x1108u, 0u);
                        put32(kDb230 + 0x110cu, 0u);
                        put32(kDb230 + 0x1110u, 5u);
                        put32(kDb230 + 0x1114u, kEntries230);
                        std::memset(mem(kEntries230), 0, 0x200u);
                        string230(kEntries230 + 40u * 2u, "Label");
                    };
                    same(
                        seed,
                        [&](Env &env) {
                            (void)invoke<&Game_DrawResourceLabel_C03660>(env, true, kAddr_Game_DrawResourceLabel_C03660,
                                                                         0x80123456u, key, 2u, 40.25f, 50.5f);
                            if (key == 5 && lazy)
                            {
                                const uint32_t made = get32(kData_Ptr_InterfaceMgr_t230);
                                GA2T_CHECK(made != 0u && get32(made + 4u + 16u) == 0u);
                            }
                            else
                                GA2T_CHECK(get32(kData_Ptr_InterfaceMgr_t230) == (lazy ? 0u : kMgr230));
                        },
                        [&] {
                            if (Game_CopyAdvResourceText_C03587(gptr<char>(kScratch), key, 2u) == 0)
                                return;
                            uint32_t mgr = kMgr230;
                            if (lazy)
                            {
                                mgr = C00059(kSize).addr;
                                AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(mgr));
                                put32(kData_Ptr_InterfaceMgr_t230, mgr);
                            }
                            const uint32_t entry = Game_GetTableWord4OrDefault(gptr<void>(mgr), 4u);
                            const uint32_t icon = HandleTable_GetValue(gptr<void>(kTables230), entry);
                            Game_DrawIconLabel_C03303(gptr<void>(icon), 0x80123456u, gptr<const uint8_t>(kScratch), 40.25f,
                                                      50.5f);
                        });
                }
            // no handle table yet: it is made before the manager is used
            {
                const auto seed = [] {
                    put32(kData_Ptr_HandleTables_t230, 0u);
                    put32(kData_Ptr_InterfaceMgr_t230, kMgr230);
                    std::memset(mem(kMgr230), 0, 0x80u);
                    put32(kData_Ptr_2d4820, kDb230);
                    put32(kDb230 + 8u, kDb230 + 0x1000u);
                    put32(kDb230 + 0x1004u, kDb230 + 0x1100u);
                    put32(kDb230 + 0x1108u, 0u);
                    put32(kDb230 + 0x110cu, 0u);
                    put32(kDb230 + 0x1110u, 5u);
                    put32(kDb230 + 0x1114u, kEntries230);
                    std::memset(mem(kEntries230), 0, 0x200u);
                    font230();
                };
                same(
                    seed,
                    [](Env &env) {
                        (void)invoke<&Game_DrawResourceLabel_C03660>(env, true, kAddr_Game_DrawResourceLabel_C03660,
                                                                     0x80808080u, 5, 0u, 0.0f, 0.0f);
                        GA2T_CHECK(get32(kData_Ptr_HandleTables_t230) != 0u);
                    },
                    [] {
                        (void)Game_CopyAdvResourceText_C03587(gptr<char>(kScratch), 5, 0u);
                        const uint32_t tables = C00059(0x144cu).addr;
                        Common_InitRaHandleTables_C00077(gptr<void>(tables));
                        put32(kData_Ptr_HandleTables_t230, tables);
                        const uint32_t icon = HandleTable_GetValue(gptr<void>(tables), 0u);
                        Game_DrawIconLabel_C03303(gptr<void>(icon), 0x80808080u, gptr<const uint8_t>(kScratch), 0.0f, 0.0f);
                    });
            }
        }

        // ---------------------------------------------------------------------------------- C03391
        void advancePanel()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint64_t kModeSize = 0x138u;
#elif GA2_FAMILY_IS(A)
            constexpr uint64_t kModeSize = 0xf8u;
#else
            constexpr uint64_t kModeSize = 0x100u;
#endif
            constexpr uint32_t kHead = kList230, kFirst = kList230 + 0x100u, kSecond = kList230 + 0x200u;
            struct Case
            {
                uint32_t word9c;
                uint64_t flag;
                int moved; // which of the two panels goes to key 0x64
                bool lazyMode, lazyTables;
            };
            for (const Case c : {Case{0u, 0u, 1, false, false}, Case{1u, 0u, 0, false, false}, Case{5u, 1u, 0, false, false},
                                 Case{0xffffffffu, 0x100000000ull, 0, false, false}, Case{2u, 0u, 1, true, false},
                                 Case{0u, 0u, 1, false, true}, Case{0u, 2u, 1, true, true}})
            {
                const auto seed = [&] {
                    t181test::seedDefaultHeap();
                    handles230(kPanels230);
                    if (c.lazyTables)
                        put32(kData_Ptr_HandleTables_t230, 0u);
                    std::memset(mem(kList230), 0, 0x300u);
                    put32(kHead, kFirst);
                    put32(kHead + 4u, kSecond);
                    put32(kFirst, kSecond);
                    put32(kFirst + 4u, kHead);
                    put32(kFirst + 0xcu, 0x10u);
                    put32(kSecond, kHead);
                    put32(kSecond + 4u, kFirst);
                    put32(kSecond + 0xcu, 0x200u);
                    std::memset(mem(kObj230), 0, 0x200u);
                    put32(kObj230 + 0x48u, 0x40u);
                    put32(kObj230 + 0x4cu, kHead);
                    put32(kObj230 + 0x50u, kFirst);
                    put32(kObj230 + 0x54u, kSecond);
                    put32(kObj230 + 0x9cu, c.word9c);
                    std::memset(mem(kPanels230), 0, 0x200u);
                    put32(kPanels230 + 0x50u, kPanels230 + 0x180u); // one panel waiting to be promoted
                    std::memset(mem(kMode230), 0, 0x200u);
                    put32(kMode230 + 0x18u, kHandle230);
                    put32(kData_Ptr_EventMode_t230, c.lazyMode ? 0u : kMode230);
                };
                same(
                    seed,
                    [&](Env &env) {
                        (void)invoke<&Game_AdvancePanel_C03391>(env, true, kAddr_Game_AdvancePanel_C03391, gptr<void>(kObj230),
                                                                c.flag);
                        GA2T_CHECK((get32(kObj230 + 0x48u) & 1u) == 1u);
                        GA2T_CHECK(get32(kFirst + 0xcu) == (c.moved == 0 ? 0x64u : 0x10u));
                        GA2T_CHECK(get32(kSecond + 0xcu) == (c.moved == 1 ? 0x64u : 0x200u));
                        const bool promoted = c.flag == 0u && !c.lazyMode && !c.lazyTables;
                        GA2T_CHECK((get32(kPanels230 + 0x50u) == 0u) == promoted);
                        if (c.flag == 0u && c.lazyMode)
                            GA2T_CHECK(get32(kData_Ptr_EventMode_t230) != 0u);
                        if (c.flag != 0u)
                            GA2T_CHECK(get32(kData_Ptr_HandleTables_t230) == (c.lazyTables ? 0u : kTables230));
                    },
                    [&] {
                        Game_SetBit0OfWord48(gptr<void>(kObj230), 1);
                        (void)Common_ReinsertSortedNodeIfAny(gptr<void>(kHead), gptr<void>(c.moved == 0 ? kFirst : kSecond),
                                                             0x64u, 0u);
                        if (c.flag != 0u)
                            return;
                        uint32_t tables = kTables230;
                        if (c.lazyTables)
                        {
                            tables = C00059(0x144cu).addr;
                            Common_InitRaHandleTables_C00077(gptr<void>(tables));
                            put32(kData_Ptr_HandleTables_t230, tables);
                        }
                        uint32_t mode = kMode230;
                        if (c.lazyMode)
                        {
                            mode = C00059(kModeSize).addr;
                            AdvMode_CEventMode_CEventMode(gptr<void>(mode));
                            put32(kData_Ptr_EventMode_t230, mode);
                        }
                        const uint32_t entry = Game_GetTableWord14(gptr<void>(mode), 1u);
                        Game_PromoteWaitingPanels_C03422(gptr<void>(HandleTable_GetValue(gptr<void>(tables), entry)));
                    });
            }
        }

        // ---------------------------------------------------------------------------------- the destructors
        uint32_t task230()
        {
            const uint32_t self = t181test::heapTake(0x200u);
            std::memset(mem(self), 0, 0x200u);
            put32(self + 0x30u, 0x0badc0deu);
            put32(kBlockSlot230, self);
            return self;
        }

        void balloonDtor()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kNodes = 6u, kPoolAt = 0x68u, kPool = 30u;
#else
            constexpr uint32_t kNodes = 4u, kPoolAt = 0x60u, kPool = 26u;
#endif
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
            {
                uint64_t got = 0u, want = 0u;
                same(
                    [] {
                        t181test::seedDefaultHeap();
                        handles230(0u);
                        const uint32_t self = task230();
                        put32(self + 0x48u, kData_Pool_CgNodes_t173);
                        put32(self + 0x4cu, t181test::cgNode(0));
                        for (uint32_t i = 0; i < kNodes; ++i)
                            put32(self + 0x50u + 4u * i, t181test::cgNode(1u + i));
                        for (uint32_t i = 0; i < kPool; ++i)
                            put32(self + kPoolAt + 4u * i, i == 1u ? 0u : 0x80000100u + 0x10u * i);
                    },
                    [&](Env &env) {
                        const uint32_t self = get32(kBlockSlot230);
                        got = invoke<&AdvMode_CBalloonWin_vfn_1>(env, true, kAddr_AdvMode_CBalloonWin_vfn_1, gptr<void>(self),
                                                                 flags);
                        const std::vector<uint32_t> freed = t181test::freedCg(), pooled = t181test::released();
                        GA2T_CHECK(freed.size() == 1u + kNodes);
                        for (uint32_t i = 0; i < freed.size(); ++i)
                            GA2T_CHECK(freed[i] == t181test::kCgNodes + 0x40u * i);
                        GA2T_CHECK(pooled.size() == kPool - 1u && pooled[0] == 0x80000100u && pooled[1] == 0x80000120u);
                        if ((flags & 1u) == 0u)
                        {
                            GA2T_CHECK(get32(self + 0x4cu) == 0u && get32(self + 0x50u) == 0u);
                            for (uint32_t i = 0; i < kPool; ++i)
                                GA2T_CHECK(get32(self + kPoolAt + 4u * i) == 0u);
                        }
                    },
                    [&] {
                        const uint32_t self = get32(kBlockSlot230);
                        put32(self + 8u, kData_Vt_BalloonA_t230);
                        put32(self + 0x24u, kData_Vt_BalloonB_t230);
                        put32(self + 0x2cu, kData_Vt_BalloonC_t230);
                        for (uint32_t i = 0; i <= kNodes; ++i)
                        {
                            const uint32_t slot = self + 0x4cu + 4u * i;
                            Common_ReleaseCgNode_C00549(gptr<void>(kData_Pool_CgNodes_t173), gptr<void>(get32(slot)));
                            put32(slot, 0u);
                        }
                        for (uint32_t i = 0; i < kPool; ++i)
                        {
                            const uint32_t slot = self + kPoolAt + 4u * i;
                            Common_ReleasePoolNode_C00195(sx230(get32(slot)));
                            put32(slot, 0u);
                        }
                        want = 0u;
                        (void)CTaskBase_vfn_1(gptr<void>(self), 0u);
                        if ((flags & 1u) != 0u)
                            want = C00060(gptr<void>(self));
                    });
                GA2T_CHECK(got == want);
            }
        }

        void effectMgrDtor()
        {
            for (const uint32_t flags : {0u, 1u})
                for (const bool arrays : {false, true})
                {
                    uint64_t got = 0u, want = 0u;
                    same(
                        [&] {
                            t181test::seedDefaultHeap();
                            handles230(0u);
                            put32(kCameraTable + 4u, 0u);
                            const uint32_t self = task230();
                            put32(self + 0x48u, kData_Pool_CgNodes_t173);
                            const uint32_t a = arrays ? t181test::heapTake(0x100u) : 0u;
                            const uint32_t b = arrays ? t181test::heapTake(0x40u) : 0u;
                            put32(self + 0x1a0u, a);
                            put32(self + 0x1a4u, a);
                            put32(self + 0x190u, b);
                            put32(self + 0x194u, b);
                        },
                        [&](Env &env) {
                            const uint32_t self = get32(kBlockSlot230), used = t181test::heapUsed();
                            got = invoke<&AdvMode_CAdvEffectMgr_vfn_1>(env, true, kAddr_AdvMode_CAdvEffectMgr_vfn_1,
                                                                       gptr<void>(self), flags);
                            if (arrays || (flags & 1u) != 0u)
                                GA2T_CHECK(t181test::heapUsed() != used);
                            else
                                GA2T_CHECK(t181test::heapUsed() == used);
                        },
                        [&] {
                            const uint32_t self = get32(kBlockSlot230);
                            put32(self + 8u, kData_Vt_EffectMgrA_t230);
                            put32(self + 0x24u, kData_Vt_EffectMgrB_t230);
                            put32(self + 0x2cu, kData_Vt_EffectMgrC_t230);
                            Game_ClearAdvEffects_C03485(gptr<void>(self));
                            for (const uint32_t at : {0x1a0u, 0x190u})
                                if (get32(self + at) != 0u)
                                    (void)C00024(gptr<void>(kData_Heap_Default_t230), gptr<void>(get32(self + at)),
                                                 kData_Str_EffectMgrFile_t230, 0x86u);
                            want = 0u;
                            (void)CTaskBase_vfn_1(gptr<void>(self), 0u);
                            if ((flags & 1u) != 0u)
                                want = C00060(gptr<void>(self));
                        });
                    GA2T_CHECK(got == want);
                }
        }

        void varMenuDtor()
        {
            for (const uint32_t flags : {0u, 1u})
                for (const bool array : {false, true})
                {
                    uint64_t got = 0u, want = 0u;
                    same(
                        [&] {
                            t181test::seedDefaultHeap();
                            handles230(0u);
                            const uint32_t self = task230();
                            const uint32_t a = array ? t181test::heapTake(0x80u) : 0u;
                            put32(self + 0x58u, a);
                            put32(self + 0x5cu, a);
                            put32(self + 0x64u, kData_Pool_CgNodes_t173);
                        },
                        [&](Env &env) {
                            const uint32_t self = get32(kBlockSlot230), used = t181test::heapUsed();
                            got = invoke<&AdvMode_CVarMenu_vfn_1>(env, true, kAddr_AdvMode_CVarMenu_vfn_1, gptr<void>(self),
                                                                  flags);
                            if (array || (flags & 1u) != 0u)
                                GA2T_CHECK(t181test::heapUsed() != used);
                            else
                                GA2T_CHECK(t181test::heapUsed() == used);
                        },
                        [&] {
                            const uint32_t self = get32(kBlockSlot230);
                            put32(self + 8u, kData_Vt_VarMenuA_t230);
                            put32(self + 0x24u, kData_Vt_VarMenuB_t230);
                            put32(self + 0x2cu, kData_Vt_VarMenuC_t230);
                            Game_ReleaseRecordList_C04087(gptr<void>(self));
                            if (get32(self + 0x58u) != 0u)
                                (void)C00024(gptr<void>(kData_Heap_Default_t230), gptr<void>(get32(self + 0x58u)),
                                             kData_Str_VarMenuFile_t230, 0x86u);
                            put32(self + 8u, kData_Vt_VarMenuBaseA_t230);
                            put32(self + 0x24u, kData_Vt_VarMenuBaseB_t230);
                            put32(self + 0x2cu, kData_Vt_VarMenuBaseC_t230);
                            want = 0u;
                            (void)CTaskBase_vfn_1(gptr<void>(self), 0u);
                            if ((flags & 1u) != 0u)
                                want = C00060(gptr<void>(self));
                        });
                    GA2T_CHECK(got == want);
                }
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // ---------------------------------------------------------------------------------- C02949
        void partOverlay()
        {
            struct Case
            {
                bool stopped;
                uint32_t view;
                float time, end, dt;
                int owner; // 0 none, 1 busy, 2 free
                bool drops;
            };
            for (const Case c : {Case{true, 5u, 1.0f, 0.0f, 1.0f, 2, false}, Case{false, 5u, 0.25f, 9.0f, 0.5f, 0, false},
                                 Case{false, 4u, 0.25f, 9.0f, 0.5f, 1, false}, Case{false, 6u, 0.25f, 9.0f, 0.5f, 2, true},
                                 Case{false, 5u, 0.25f, 0.75f, 0.5f, 0, true}, Case{false, 5u, 0.25f, 0.5f, 0.5f, 1, true},
                                 Case{false, 5u, 0.25f, 0.76f, 0.5f, 0, false}})
            {
                const auto seed = [&] {
                    std::memset(mem(kObj230), 0, 0x200u);
                    std::memset(mem(kCgObj230), 0, 0x200u);
                    put32(kCgObj230 + 8u, 4u);
                    put32(kCgObj230 + 0x10u, 0x00000040u);
                    put32(kCgObj230 + 0x28u, kCgObj230 + 0x100u);
                    put16(kCgObj230 + 0x10eu, 6000u);
                    put32(kObj230 + 0x60u, kCgObj230);
                    putF(kObj230 + 0x64u, c.time);
                    putF(kObj230 + 0x68u, c.end);
                    put32(kObj230 + 0x6cu, c.owner == 0 ? 0u : kManagerWords230);
                    put32(kObj230 + 0x78u, c.stopped ? 1u : 0u);
                    put32(kManagerWords230 + kBusy230, c.owner == 1 ? 1u : 0u);
                    put32(kGame + kView230, c.view);
                    put32(kGame + kCg230, kMgr230);
                    put32(kGame + kOwner230, kQueue230);
                    put32(kGame + kGuard230, 0x20u);
                    put32(kGame + kCurrent230, 0x20u);
                    put32(kQueue230 + 4u, kList230);
                    std::memset(mem(kList230), 0, 0x100u);
                    put32(kList230 + 0x30u, 0x1234u);
                    handles230(0u);
                    put32(kSystem + 0xcu, kEntries230);
                    std::memset(mem(kEntries230), 0, 0x40u);
                };
                same(
                    seed,
                    [&](Env &env) {
                        (void)invoke<&Game_StepPartOverlay_C02949>(env, true, kAddr_Game_StepPartOverlay_C02949,
                                                                   gptr<void>(kObj230), c.dt);
                        GA2T_CHECK(getF(kObj230 + 0x64u) == (c.stopped ? c.time : c.time + c.dt));
                        GA2T_CHECK((get32(kQueue230 + 4u) == 0u) == c.drops);
                        const bool shown = (get32(kCgObj230 + 0x10u) & 0x20000000u) != 0u;
                        GA2T_CHECK(shown == (!c.stopped && c.view == 5u));
                        GA2T_CHECK(getF(kCgObj230 + 0x30u) == (c.stopped ? 0.0f : c.time));
                    },
                    [&] {
                        if (c.stopped)
                            return;
                        (void)Cg_SetVisible(gptr<void>(kMgr230), gptr<void>(kCgObj230), c.view == 5u ? 1 : 0);
                        (void)Cg_SetTime(c.time, gptr<void>(kMgr230), gptr<void>(kCgObj230));
                        putF(kObj230 + 0x64u, c.time + c.dt);
                        if (c.drops)
                            Game_DropQueueAndSetBankSource_C02959(gptr<void>(kQueue230));
                    });
            }
        }

        // ---------------------------------------------------------------------------------- C03207
        void modelObject()
        {
            for (const bool done : {false, true})
                for (const int16_t adjust : {int16_t{0}, int16_t{-8}, int16_t{0x30}})
                {
                    constexpr uint32_t kBody = kMgr230, kVtable = kMgr230 + 0x100u, kInfo = kMgr230 + 0x200u,
                                       kChunk = kMgr230 + 0x400u, kTarget = kMgr230 + 0x600u;
                    const auto seed = [&] {
                        t181test::seedDefaultHeap();
                        std::memset(mem(kObj230), 0, 0x200u);
                        std::memset(mem(kMgr230), 0, 0x800u);
                        put32(kObj230 + 0x64u, kTarget);
                        put32(kObj230 + 0x68u, kManagerWords230);
                        put32(kManagerWords230 + kModel230, kBody);
                        vtableSlot(kBody, kVtable, 0x78u, adjust, stubAddress(0));
                        stubs().results[0] = {kMatrixSource230};
                        for (uint32_t i = 0; i < 16u; ++i)
                            putF(kMatrixSource230 + 4u * i, 100.0f + static_cast<float>(i));
                        put32(kTarget + 4u, kInfo);
                        put32(kTarget + 8u, kList230);
                        put32(kInfo, done ? 1u : 2u);
                        putF(kInfo + 4u, 0.25f);
                        put32(kInfo + 0x1cu, kChunk);
                        put16(kChunk + 0x20u, 1000u);
                        put32(kData_Word_C00090_HandleTable_t131, 0u);
                        stubs().effect = nullptr;
                        stubs().peekAddress = kTarget + 0x10u;
                    };
                    same(
                        seed,
                        [&](Env &env) {
                            (void)invoke<&Game_StepModelObject_C03207>(env, true, kAddr_Game_StepModelObject_C03207,
                                                                       gptr<void>(kObj230), 0.5f);
                            GA2T_CHECK(stubs().seen.size() == 1u);
                            if (stubs().seen.size() != 1u)
                                return;
                            const uint32_t self = kBody + static_cast<uint32_t>(static_cast<int32_t>(adjust));
                            GA2T_CHECK(stubs().seen[0].a0 == sx230(self) && stubs().seen[0].a1 == sx230(kBody));
                            GA2T_CHECK(stubs().seen[0].peek == 0x3f800000u); // the identity is there before the call
                            GA2T_CHECK(getF(kInfo + 4u) == 0.75f);
                            for (uint32_t i = 0; i < 16u; ++i)
                                GA2T_CHECK(getF(kTarget + 0x10u + 4u * i) ==
                                           100.0f + static_cast<float>(i) - (i == 13u ? 50.0f : 0.0f));
                            GA2T_CHECK((get32(kData_Word_C00090_HandleTable_t131) != 0u) == !done);
                        },
                        [&] {
                            sceVu0UnitMatrix(gptr<float>(kTarget + 0x10u));
                            (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(
                                stubAddress(0), sx230(kBody + static_cast<uint32_t>(static_cast<int32_t>(adjust))),
                                sx230(kBody));
                            std::memcpy(mem(kTarget + 0x10u), mem(kMatrixSource230), 0x40u);
                            EffectModelAnimUpdate(gptr<void>(kTarget), 0.5f);
                            putF(kTarget + 0x44u, getF(kTarget + 0x44u) - 50.0f);
                            Common_UpdateObjectFrames(gptr<void>(kTarget));
                            if (!done)
                                Common_QueueTreeOfWord30_C00090(gptr<void>(kObj230));
                        });
                }
        }

        // ---------------------------------------------------------------------------------- C03133
        void releaseEffect()
        {
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t kKinds[] = {0u, 1u, 9u, 15u, 16u, 0xffffffffu};
#else
            const uint32_t kKinds[] = {1u};
#endif
            constexpr uint32_t kBody = kMgr230, kVtable = kMgr230 + 0x100u, kInfo = kMgr230 + 0x200u,
                               kHeaderAt = kMgr230 + 0x300u, kTree = kMgr230 + 0x400u, kKindObj = kMgr230 + 0x500u;
            for (const uint32_t kind : kKinds)
                for (const bool present : {false, true})
                    for (const bool flag : {false, true})
                    {
                        uint32_t node = 0u;
                        const auto seed = [&] {
                            t181test::seedDefaultHeap();
                            handles230(0u);
                            std::memset(mem(kObj230), 0, 0x200u);
                            std::memset(mem(kMgr230), 0, 0x800u);
                            node = t181test::heapTake(0x10u);
                            const uint32_t sentinel = kList230 + 0x100u;
                            put32(kSystem + 4u, kList230);
                            put32(kList230 + 0x2cu, sentinel);
                            put32(sentinel, node);
                            put32(sentinel + 4u, node);
                            put32(node, sentinel);
                            put32(node + 4u, sentinel);
                            put32(node + 8u, present ? kBody : 0u);
                            vtableSlot(kBody + 0x1cu, kVtable, 8u, int16_t{-4}, stubAddress(0));
                            put32(kObj230 + 0x60u, present ? kBody : 0u);
                            put32(kObj230 + 0x74u, present ? kTree : 0u);
                            put32(kTree + 0x30u, 0x1234u);
                            AxlFixedMemPool_Init(gptr<void>(kGame + kClumps230), kClumpPool230, 0x200, 0x40);
                            std::memset(mem(kClumpPool230), 0, 0x200u);
                            for (uint32_t i = 0; i < 4u; ++i)
                            {
                                const uint32_t clump = kClumpPool230 + 0x40u * i;
                                put32(clump, kHeaderAt);
                                put32(kObj230 + 0x64u + 4u * i, i == 2u ? 0u : clump);
                            }
                            put32(kObj230 + 0x114u, flag ? 1u : 0u);
                            put32(kObj230 + 0x78u, kKindObj);
                            put32(kKindObj + 0x170u, kind);
                            put32(kGame + 0xb80u, 0xffffffffu);
                            (void)kInfo;
                            stubs().effect = nullptr;
                        };
                        same(
                            seed,
                            [&](Env &env) {
                                (void)invoke<&Game_ReleaseModelSetEffect_C03133>(
                                    env, true, kAddr_Game_ReleaseModelSetEffect_C03133, gptr<void>(kObj230));
                                GA2T_CHECK(stubs().seen.size() == (present ? 1u : 0u));
                                if (present && stubs().seen.size() == 1u)
                                    GA2T_CHECK(stubs().seen[0].a0 == sx230(kBody - 4u) && stubs().seen[0].a1 == 3u &&
                                               stubs().seen[0].a2 == sx230(kBody));
                                if (present)
                                    GA2T_CHECK(get32(kList230 + 0x100u) == kList230 + 0x100u);
#if GA2_DISC_IS(EIGOU_1)
                                const bool clears = flag && kind >= 1u && kind <= 15u;
                                GA2T_CHECK(get32(kGame + 0xb80u) == (clears ? ~(1u << kind) : 0xffffffffu));
#else
                                GA2T_CHECK(get32(kGame + 0xb80u) == 0xffffffffu);
#endif
                            },
                            [&] {
                                Common_RemoveWordFromList28_C00429(gptr<void>(kList230), present ? kBody : 0u);
                                if (present)
                                    (void)::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(stubAddress(0), sx230(kBody - 4u),
                                                                                              3u, sx230(kBody));
                                if (present)
                                    Common_QueueTreeOfWord30_C00090(gptr<void>(kTree));
                                for (uint32_t i = 0; i < 4u; ++i)
                                    Common_ReleaseClumpParts_C00646(gptr<void>(kGame + kClumps230),
                                                                    gptr<void>(get32(kObj230 + 0x64u + 4u * i)));
#if GA2_DISC_IS(EIGOU_1)
                                if (flag && kind >= 1u && kind <= 15u)
                                    put32(kGame + 0xb80u, ~(1u << kind));
#endif
                            });
                    }
        }
#endif
    }

    int runW230Draws()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        modelDraw<&Game_DrawModelAtomics_C07037>(kAddr_Game_DrawModelAtomics_C07037, 0u, true);
        modelDraw<&Game_DrawModelAtomics_C07049>(kAddr_Game_DrawModelAtomics_C07049, 1u, true);
        modelDraw<&Game_DrawModelAtomics_C07109>(kAddr_Game_DrawModelAtomics_C07109, 1u, true);
        modelDraw<&Game_DrawModelAtomics_C07115>(kAddr_Game_DrawModelAtomics_C07115, 1u, true);
#else
        modelDraw<&Game_DrawModelAtomics_C03111>(kAddr_Game_DrawModelAtomics_C03111, 1u, false);
#endif
        bufferedPoints();
#if !GA2_DISC_IS(EIGOU_1)
        numberedName();
#endif
        fadedTexture();
        centredName();
        resourceLabel();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW230Draws);

    int runW230Tasks()
    {
        const int before = counters().failures;
        advancePanel();
        balloonDtor();
        effectMgrDtor();
        varMenuDtor();
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        partOverlay();
        modelObject();
        releaseEffect();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW230Tasks);
}
GA2_END_DISC_NS
