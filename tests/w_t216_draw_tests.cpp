// t216 tests: the sprite list scenes (C01384, C01017), the event rectangles (C03734, C03741), the battle map's direction
// line step (C02615), the saved-game list (C01352) and the tension ring (C01283). Each native is compared with a model that
// calls the same callees with values worked out from the listings.
#include "w_t216_support.h"

#include "ga2/data_addr_wave_t182.h"

#include <cmath>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace ring216
    {
        using namespace draw216;

        constexpr uint32_t kObj = 0x00700000u, kSprite = 0x00712000u, kRecords = 0x00780000u, kStrings = 0x00730000u,
                           kTables = 0x00740000u, kOther = 0x00750000u, kUnit = 0x00751000u, kCell = 0x00752000u,
                           kGrid = 0x00753000u, kMarker = 0x00754000u, kNames = 0x00755000u, kPics = 0x00760000u,
                           kBack = 0x00770000u;

        void outline(int32_t size, uint32_t color, uint32_t text, float x, float y)
        {
            (void)Common_DrawSjisTextNoOutline_C00288(0u, size, color, gptr<const uint8_t>(text), x, y);
        }
        uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // ---------------------------------------------------------------- C01384, C01017
        void seedSpriteList()
        {
            std::memset(mem(kMarker), 0, 0x80u);
            put32(kMarker + 0x10u, 0x60000000u);
            put32(kMarker + 0x78u, stubAddress(1));
            put32(kRing, kMarker);
            put32(kMarker, kRing);
        }

        // the background object of C01002 (as in w_t205_draw_tests.cpp): four clumps, two of them drawn
        void seedBackground()
        {
            constexpr uint32_t kManager = kBack + 0x400u, kViewHolder = kBack + 0x500u, kView = kBack + 0x600u,
                               kHolders = kBack + 0x800u, kClumps = kBack + 0x900u, kNode = kBack + 0xc00u,
                               kAtomics = kBack + 0xe00u;
            std::memset(mem(kBack), 0, 0x1000u);
            for (uint32_t i = 0; i < 8u; ++i)
                putF(kBack + 4u * i, 1.5f * static_cast<float>(i) - 4.0f);
            putF(kBack + 0x20u, 0.75f);
            putF(kBack + 0x34u, 0.4f);
            putF(kBack + 0x38u, -1.1f);
            put32(kData_Ptr_Scene_t205, kManager);
            put32(kManager + 0xcu, kViewHolder);
            put32(kViewHolder, kView);
            put32(kData_Word_AtomicStride_t159, 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                const uint32_t holder = kHolders + 0x10u * i, clump = kClumps + 0x40u * i,
                               node = kNode + 0x100u * (i & 1u);
                put32(kBack + 0x24u + 4u * i, holder);
                put32(holder + 4u, clump);
                put32(clump + 0xcu, node);
                put32(clump + 0x18u, kAtomics);
                put32(clump + 0x1cu, i >> 1 == 0u ? 1u : 0u);
            }
            put32(kAtomics + 4u, stubAddress(1));
            for (uint32_t n = 0; n < 2u; ++n)
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(kNode + 0x100u * n + 0x30u + 4u * i, static_cast<float>(i + n) * 0.5f);
        }

        void sceneCases()
        {
            (void)compare([](World &) { seedSpriteList(); put32(kData_Ptr_SaveLoadList_t216, kRing); },
                          [](World &) { CScene_SaveLoad_vfn_3(gptr<void>(kObj)); },
                          [](World &) {
                              Common_DrawSpriteList_C00557(gptr<void>(kRing));
                              (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
                          },
                          __LINE__);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kState = 0x68u, kClumps = 0x98u, kShown = 4u; // 13c510 block
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kState = 0x68u, kClumps = 0x98u, kShown = 5u; // 13d0b0 block: li 5
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0x88u, kClumps = 0xbcu, kShown = 4u; // 13d280 block
#else
            constexpr uint32_t kState = 0xa0u, kClumps = 0xd4u, kShown = 4u; // 13d600 block
#endif
            for (const uint32_t set : {0u, 1u})
                for (const uint32_t state : {3u, 4u, 5u})
                {
                    const auto seed = [&](World &) {
                        seedSpriteList();
                        seedBackground();
                        std::memset(mem(kObj), 0, 0x200u);
                        put32(kObj + 8u, set);
                        put32(kObj + kState, state);
                        put32(kObj + kClumps, kBack);
                        put32(kObj + 0xcu, kRing);
                    };
                    (void)compare(seed, [](World &) { CScene_Title_vfn_3(gptr<void>(kObj)); },
                                  [&](World &) {
                                      if (set == 0u)
                                          return;
                                      if (state == kShown)
                                          Game_DrawBackgroundClumps_C01002(gptr<void>(kBack));
                                      Common_DrawSpriteList_C00557(gptr<void>(kRing));
                                  },
                                  __LINE__);
                }
        }

        // ---------------------------------------------------------------- C03734, C03741
        void rectCases()
        {
            const auto seed = [](World &) {
                seedLists();
                std::memset(mem(kObj), 0xc3, 0x40u);
            };
            const auto add = [](uint32_t priority) {
                const gptr<void> rect = Common_AddDisplayRect_C00582(gptr<void>(kRing), 0x80ffffffu, priority, 0.0f,
                                                                     0.0f, 640.0f, 480.0f);
                put32(kObj + 4u, rect.addr);
                (void)Cg_SetVisible(gptr<void>(kRing), rect, 0);
            };
            (void)compare(seed,
                          [](World &) { Game_InitEventFlashRect_C03734(gptr<void>(kObj), gptr<void>(kRing)); },
                          [&](World &) {
                              put32(kObj, kRing);
                              add(0x708u);
                              put32(kObj + 8u, 0u);
                              put32(kObj + 0xcu, 0x42c80000u);
                          },
                          __LINE__);
            (void)compare(seed, [](World &) { Game_InitEventFadeRect_C03741(gptr<void>(kObj), gptr<void>(kRing)); },
                          [&](World &) {
                              put32(kObj + 8u, 0xff000000u);
                              put32(kObj + 0x18u, 0x42c80000u);
                              put32(kObj + 0x14u, 0x42c80000u);
                              put32(kObj, kRing);
                              put32(kObj + 0x10u, 0x76cu);
                              put32(kObj + 0xcu, 0u);
                              add(0x76cu);
                          },
                          __LINE__);
        }

        // ---------------------------------------------------------------- C02615
        void mapLineCases()
        {
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBusy = 0x4f0u, kMarkerMgr = 0x500u, kStateOwner = 0x5c4u, kReady = 0x3ecu,
                               kPoints = 0x208u, kGridAt = 0x5c0u; // 1b78b8 block
#else
            constexpr uint32_t kBusy = 0x450u, kMarkerMgr = 0x460u, kStateOwner = 0x524u, kReady = 0x3bcu,
                               kPoints = 0x204u, kGridAt = 0x520u; // 1b1df0 block
#endif
            constexpr uint32_t kOwner = kOther, kConfig = kOther + 0x100u, kSecondUnit = kOther + 0x800u,
                               kColumns = kGrid + 0x100u, kList = kGrid + 0x200u, kNode = kGrid + 0x300u,
                               kTriangle = kGrid + 0x400u, kScene = kGrid + 0x500u, kCells = kGrid + 0x600u,
                               kWords = kObj + 0x60u;
            struct Case
            {
                uint32_t busy, mode, unit, ready;
                int32_t points;
                bool hit;
                float x, y;
                // eigou-1: the other unit's ready word, points, +0x168 and +0x16c, this unit's +0x354 and +0x16c
                uint32_t other, otherReady;
                int32_t otherPoints;
                uint32_t side, otherPhase, task, phase;
                bool drawn; // eigou-1's own test
            };
            const Case cases[] = {
                {1u, 2u, kUnit, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 11u, kUnit, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 0xffffffffu, kUnit, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 0u, kUnit, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 10u, kUnit, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 2u, 0u, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 2u, kUnit, 0u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 2u, kUnit, 1u, 0, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 2u, kUnit, 1u, -1, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 1u, false},
                {0u, 2u, kUnit, 1u, 5, false, 100.0f, -50.0f, 0u, 0u, 0, 0u, 0u, 0u, 1u, true},
                {0u, 2u, kUnit, 1u, 5, true, -5000.0f, -5000.0f, 0u, 0u, 0, 0u, 0u, 0u, 1u, true},
                {0u, 2u, kUnit, 1u, 5, true, -1727.5f, -1806.5f, kSecondUnit, 1u, 3, 0u, 1u, 0u, 0u, true},
                {0u, 2u, kUnit, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 0u, 0u, false},
                {0u, 2u, kUnit, 1u, 5, false, 0, 0, kSecondUnit, 0u, 3, 0u, 1u, 0u, 0u, false},
                {0u, 2u, kUnit, 1u, 5, false, 0, 0, kSecondUnit, 1u, 0, 0u, 1u, 0u, 0u, false},
                {0u, 2u, kUnit, 1u, 5, false, 0, 0, kSecondUnit, 1u, 3, 0u, 2u, 0u, 0u, false},
                {0u, 1u, kUnit, 1u, 5, false, 0, 0, kSecondUnit, 1u, 3, 9u, 0u, 6u, 0u, true},
                {0u, 1u, kUnit, 1u, 5, false, 0, 0, kSecondUnit, 1u, 3, 9u, 0u, 7u, 0u, false},
                {0u, 1u, kUnit, 1u, 5, false, 0, 0, kSecondUnit, 1u, 3, 8u, 0u, 6u, 0u, false},
                {0u, 1u, kUnit, 1u, 5, false, 0, 0, kSecondUnit, 1u, -3, 9u, 0u, 6u, 0u, false},
                {0u, 1u, kUnit, 1u, 5, false, 0, 0, 0u, 0u, 0, 0u, 0u, 6u, 1u, false},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&](World &) {
                    std::memset(mem(kObj), 0, 0x200u);
                    std::memset(mem(kTables), 0, 0x800u);
                    std::memset(mem(kUnit), 0, 0x400u);
                    std::memset(mem(kOther), 0, 0xc00u);
                    std::memset(mem(kGrid), 0, 0x700u);
                    std::memset(mem(kMarker), 0, 0x80u);
                    put32(kData_Ptr_GameTables_t216, kTables);
                    put32(kData_Ptr_Root_t206, kTables);
                    put32(kData_Ptr_PointSprites_t203, kTables);
                    put32(kTables + kBusy, k.busy);
                    put32(kTables + kMarkerMgr, kRing);
                    put32(kTables + kStateOwner, kOwner);
                    put32(kOwner + 8u, k.mode);
                    put32(kOwner + 0x28u, kConfig);
                    put32(kConfig + 0x168u, 9u);
                    put32(kTables + kGridAt, kGrid);
                    put32(kTables + 0x178u + 4u * 2u, k.unit);
                    put32(kWords, kMarker);
                    put32(kWords + 0x18u, 0x11aabbccu);
                    put32(kWords + 0x1cu, 0x22334455u);
                    put32(kWords + 0x20u, 2u);
                    put32(kWords + 4u, 1u); // the line object is there: its length shows the clamped point
                    put32(kMarker + 8u, 1u);
                    put32(kMarker + 0x10u, 0xffffffffu);
                    put32(kUnit + kReady, k.ready);
                    put32(kUnit + kPoints, static_cast<uint32_t>(k.points));
                    putF(kUnit + 0x1b0u, k.x);
                    putF(kUnit + 0x1b4u, k.y);
                    put32(kUnit + 0x368u, k.other);
                    put32(kUnit + 0x354u, k.task);
                    put32(kUnit + 0x16cu, k.phase);
                    put32(kSecondUnit + 0x3ecu, k.otherReady);
                    put32(kSecondUnit + 0x208u, static_cast<uint32_t>(k.otherPoints));
                    put32(kSecondUnit + 0x168u, k.side);
                    put32(kSecondUnit + 0x16cu, k.otherPhase);
                    // the cursor cell at the middle of a 16 x 16 grid; a triangle around it makes a hit
                    put32(kData_Ptr_SceneRoot_t216, kScene);
                    put32(kScene + 0xcu, kCells);
                    put32(kCells, kCell);
                    put32(kCells + 4u * k.busy, kCell);
                    std::memset(mem(kCell), 0, 0x10u);
                    put32(kGrid + 4u, 16u);
                    put32(kGrid + 8u, 16u);
                    put32(kGrid + 0x1cu, kColumns);
                    put32(kColumns + 4u, kList);
                    put32(kList + 8u + 4u, kList + 0x80u);
                    put32(kList + 0x80u, k.hit ? kNode : kList + 0x80u);
                    put32(kNode, kList + 0x80u);
                    put32(kNode + 8u, kTriangle);
                    const float corners[6]{-10000.0f, -10000.0f, 10000.0f, -10000.0f, 0.0f, 10000.0f};
                    for (uint32_t i = 0; i < 6u; ++i)
                        putF(kTriangle + 8u * i, corners[i]);
                    put32(kTriangle + 0xcu, 0x55u);
                };
                (void)compare(
                    seed, [](World &) { Game_UpdateMapDirectionLine_C02615(gptr<void>(kObj)); },
                    [&](World &) {
                        const auto hide = [] {
                            (void)Cg_SetVisible(gptr<void>(kRing), gptr<void>(kMarker), 0);
                        };
                        if (k.busy != 0u)
                            return hide();
                        if (k.mode >= 11u)
                            return;
#if GA2_DISC_IS(EIGOU_1)
                        if (k.mode != 1u && k.mode != 2u)
                            return hide();
#else
                        if (k.mode != 2u)
                            return hide();
#endif
                        if (k.unit == 0u || k.ready == 0u || k.points <= 0)
                            return hide();
#if GA2_DISC_IS(EIGOU_1)
                        if (!k.drawn)
                            return hide();
#endif
                        Game_SetMapCgColor_C02613(gptr<void>(kObj), k.hit ? 0x11aabbccu : 0x22334455u);
                        Game_UpdateDirectionLineB_C02614(gptr<void>(kObj), 320.0f, 240.0f,
                                                         k.x < -1727.0f ? -1727.0f : k.x,
                                                         k.y < -1807.0f ? -1807.0f : k.y, -32.0f);
                    },
                    __LINE__);
            }
#endif
        }

        // ---------------------------------------------------------------- C01352
        void saveListCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kState = 0xa98u, kRecord = 0xa8cu, kSelected = 0xcfcu, kCounter = 0xd00u,
                               kConfirm = 0xd08u, kIcons = 0x130u, kNameBase = 0x14cu, kStride = 0xc0u,
                               kNameRecord = 0x5b20u, kChapter = 0x5c40u, kColumn = 0x44u, kArg = 0x14u;
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kList = 0x44u; // 152b88 block
            constexpr int32_t kFirst = 1;
#else
            constexpr uint32_t kList = 0x60u; // 153470 block
            constexpr int32_t kFirst = 8;
#endif
            constexpr int32_t kLast = 10, kSize = 0x14;
            constexpr float kRise = 6.0f;
#elif GA2_DISC_IS(EIGOU_1)
            // 158950 block
            constexpr uint32_t kState = 0xe40u, kRecord = 0xe34u, kSelected = 0x10a4u, kCounter = 0x10a8u,
                               kConfirm = 0x10b4u, kIcons = 0x180u, kNameBase = 0x1b4u, kStride = 0xe0u,
                               kNameRecord = 0x5b60u, kChapter = 0x5c80u, kColumn = 0x30u, kArg = 0x18u, kList = 0x68u,
                               kMarks = 0x154u, kImages = 0x194u;
            constexpr int32_t kFirst = 1, kLast = 11, kSize = 0x12;
            constexpr float kRise = 5.0f;
#else
#if GA2_DISC_IS(MUGEN_1)
            // 156968 block
            constexpr uint32_t kState = 0xbd4u, kRecord = 0xbc8u, kSelected = 0xe38u, kCounter = 0xe3cu,
                               kConfirm = 0xe44u, kNameBase = 0x1e8u;
            constexpr int32_t kFirst = 1;
#else
            // 157800 block
            constexpr uint32_t kState = 0xbd8u, kRecord = 0xbccu, kSelected = 0xe3cu, kCounter = 0xe40u,
                               kConfirm = 0xe48u, kNameBase = 0x1ecu;
            constexpr int32_t kFirst = 8;
#endif
            constexpr uint32_t kIcons = 0x1b8u, kStride = 0xe0u, kNameRecord = 0x5b20u, kChapter = 0x5c40u,
                               kColumn = 0x30u, kArg = 0x18u, kList = 0xc8u, kMarks = 0x18cu, kImages = 0x1ccu;
            constexpr int32_t kLast = 9, kSize = 0x14;
            constexpr float kRise = 8.0f;
#endif
            struct Case
            {
                uint32_t states[6];
                uint32_t selected, confirm;
                int32_t counter;
                int16_t chapter, act;
                uint32_t flags, index, icon;
            };
            const Case cases[] = {
                {{0, 1, 2, 4, 5, 7}, 9u, 0u, 0, 1, 1, 0u, 1u, 0u},
                {{3, 1, 0, 0, 0, 0}, 1u, 0u, 0, 1, 2, 0u, 2u, kTexA},
                {{3, 3, 0, 0, 0, 0}, 0u, 0u, 0, 3, 2, 2u, 6u, kTexA},
                {{0, 3, 3, 0, 0, 0}, 1u, 0u, 0, 9, 4, 2u, 7u, 0u},
                {{3, 0, 0, 0, 0, 3}, 5u, 1u, 0, 1, 4, 2u, 2u, kTexA},
                {{3, 3, 0, 0, 0, 0}, 0u, 1u, 6, 12, 3, 2u, 3u, kTexA},
                {{3, 0, 0, 0, 0, 0}, 0u, 1u, 1, 8, 1, 0u, 1u, 0u},
                {{3, 0, 0, 0, 0, 0}, 0u, 0u, 0, 0, 1, 0u, 1u, 0u},
                {{3, 0, 0, 0, 0, 0}, 0u, 0u, 0, -1, 1, 0u, 1u, 0u},
            };
            constexpr uint32_t kNoData = kData_Str_SlotNoData_t216, kBroken = kData_Str_SlotBroken_t216;
            for (const Case &k : cases)
            {
                const auto record = [](uint32_t i) { return kRecords + 0x7000u * i; };
                const auto seed = [&](World &) {
                    seedGlyphs();
                    str(kNoData, "none");
                    str(kBroken, "broke");
                    str(kData_Str_SlotAct_t216, "%d %s %d");
                    str(kData_Str_SlotFinal_t216, "F%d %s");
                    str(kData_Str_SlotActStar_t216, "*%d %s %d");
                    str(kData_Str_SlotNumber_t216, "<%d>");
                    str(kData_Str_SlotNumber2_t216, "(%d)");
                    str(kData_Str_SlotNumber02_t216, "[%02d]");
                    str(kData_Str_SlotExtra_t216, "x%d");
                    std::memset(mem(kObj), 0, 0x2000u);
                    std::memset(mem(kSprite), 0, 0x80u);
                    put32(kSprite, 1u); // a kind that draws nothing
                    put32(kObj, kOther);
                    put32(kObj + kSelected, k.selected);
                    put32(kObj + kCounter, static_cast<uint32_t>(k.counter));
                    put32(kObj + kConfirm, k.confirm);
                    for (uint32_t i = 0; i < 6u; ++i)
                    {
                        put32(kObj + kState + 0x30u * i, k.states[i]);
                        put32(kObj + kRecord + 0x30u * i, record(i));
                        put32(kObj + kIcons + 4u * i, k.icon);
                        std::memset(mem(record(i)), 0, 0x7000u);
                        put32(record(i), k.flags);
                        for (uint32_t n = 0; n < 5u; ++n)
                            mem(record(i) + 4u + n)[0] = static_cast<uint8_t>(200u + 11u * n);
                        put16(record(i) + kChapter, static_cast<uint16_t>(k.chapter));
                        put16(record(i) + kChapter + 2u, static_cast<uint16_t>(k.act));
                        put32(record(i) + kNameRecord + 4u * kArg, k.index);
                        put32(record(i) + 0x124u * static_cast<uint32_t>(k.counter) + kNameRecord + 4u * kArg, k.index);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
                        // the entry's clear mark: an object that takes no new reference
                        put32(kObj + kMarks + 4u * i, kMarker + 0x100u * i);
                        std::memset(mem(kMarker + 0x100u * i), 0, 0x80u);
                        put32(kMarker + 0x100u * i + 8u, 1u);
#endif
                    }
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
                    for (uint32_t n = 1; n <= 6u; ++n)
                        put32(kObj + kImages + 4u * n, kPics + 0x80u * n);
#endif
                    // the items of the chapter list: rectangles 30 pixels apart
                    for (uint32_t i = 0; i < 12u; ++i)
                    {
                        const uint32_t item = kNames + 0x80u * i;
                        std::memset(mem(item), 0, 0x80u);
                        putF(item + 0x40u, 100.0f + 30.0f * static_cast<float>(i));
                        put32(kObj + kList + 4u * i, item);
                    }
                    // the names of chapters 0 .. 10: short texts, inside the name block
                    for (int32_t c = 0; c <= 10; ++c)
                        for (uint32_t n = 0; n < 6u; ++n)
                        {
                            const uint32_t at = kObj + kNameBase + static_cast<uint32_t>(c) * kStride + (n << 5);
                            char text[8];
                            std::snprintf(text, sizeof text, "n%d.%u", c, n);
                            str(at, text);
                        }
                };
                (void)compare(
                    seed,
                    [](World &) {
                        Game_DrawSaveList_C01352(gptr<void>(kObj), 1u, 2u, 3u, gptr<void>(kSprite));
                    },
                    [&](World &) {
                        const auto print = [](int32_t size, uint32_t format, uint64_t a, uint64_t b, uint64_t c,
                                              float x, float y) {
                            (void)Common_PrintAlignedText_C00279(0u, size, 0x80808080u, gptr<const char>(format), a, b, c,
                                                                 0u, x, y, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                        };
                        Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                        bool shown = false;
                        for (uint32_t i = 0; i < 6u; ++i)
                        {
                            const float x = static_cast<float>(kColumn), y = static_cast<float>(77u + 40u * i);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
                            const uint32_t mark = kMarker + 0x100u * i;
                            (void)Cg_SetBit30(gptr<void>(kOther), gptr<void>(mark), 0);
#endif
                            const uint32_t state = k.states[i];
                            if (state == 1u || state == 2u)
                                outline(0x14, 0x80808080u, kNoData, x, y);
                            if (state == 4u)
                                outline(0x14, 0x80808080u, kBroken, x, y);
                            if (state != 3u)
                                continue;
                            const bool animated = k.selected == i && k.confirm != 0u;
                            int32_t chapter = k.chapter, act = k.act;
                            uint32_t index = k.index;
                            if (animated)
                            {
                                chapter = k.counter / 4 + 1;
                                act = k.counter % 4 + 1;
#if !GA2_DISC_IS(EIGOU_1)
                                if (k.counter / 4 == 0 && act == chapter)
                                    index = 0u;
#endif
                            }
                            const uint32_t name = static_cast<uint32_t>(chapter) * kStride + (index << 5) + kObj + kNameBase;
                            const bool marked = (k.flags & 2u) != 0u && !animated;
                            const uint32_t format = !marked ? kData_Str_SlotAct_t216
                                                    : act == 4 ? kData_Str_SlotFinal_t216
                                                               : kData_Str_SlotActStar_t216;
                            print(0x14, format, sext(static_cast<uint32_t>(chapter)), sext(name),
                                  sext(static_cast<uint32_t>(act)), x, y);
                            if (k.selected == i)
                            {
                                print(0x12, kData_Str_SlotNumber_t216, 2000u + 200u, 0u, 0u, 64.0f, 327.0f);
                                print(0x12, kData_Str_SlotNumber_t216, 211u, 0u, 0u, 127.0f, 327.0f);
                                print(0x12, kData_Str_SlotNumber_t216, 222u, 0u, 0u, 164.0f, 327.0f);
                                print(0x12, kData_Str_SlotNumber2_t216, 233u, 0u, 0u, 206.0f, 327.0f);
                                print(0x12, kData_Str_SlotNumber02_t216, 244u, 0u, 0u, 239.0f, 327.0f);
                                if (k.icon != 0u && k.confirm == 0u)
                                {
                                    (void)Axl_SetRasterTextureState_C04711(k.icon, 0);
                                    Common_DrawTexturedSprite_C00198(1u, 301.0f, 312.0f, 461.0f, 432.0f, 0.5f, 0.5f,
                                                                     160.5f, 120.5f, 1.0f);
                                }
                                shown = true;
                            }
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
                            if (index >= 1u && index <= 6u)
                            {
                                (void)Common_ReplaceReference_C00617(kOther, mark, kPics + 0x80u * index);
                                (void)Cg_SetBit30(gptr<void>(kOther), gptr<void>(mark), 1);
                            }
#endif
                        }
                        if (!shown)
                            return;
                        const int32_t chapters = k.chapter > kLast ? kLast : k.chapter;
#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
                        if (chapters < kFirst)
                            return;
#else
                        if (chapters <= 0)
                            return;
#endif
                        int32_t n = kFirst;
                        uint32_t item = 0u;
                        do
                        {
                            print(kSize, kData_Str_SlotExtra_t216, sext(static_cast<uint32_t>(n)), 0u, 0u,
                                  n < 10 ? 502.0f : 498.0f, 100.0f + 30.0f * static_cast<float>(item) + kRise);
                            ++n;
                            ++item;
                        } while (n <= chapters);
                    },
                    __LINE__);
            }
        }

        // ---------------------------------------------------------------- C01283
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // 14be38 block
        constexpr uint32_t kCount = 0x15cu, kTurn = 0x160u, kFirstState = 0xe0u, kSecondState = 0xf8u, kKind = 0x110u,
                           kChosen = 0x174u, kTime = 0x17cu, kPictures = 0x190u, kModel = 0xe38u;
#elif GA2_DISC_IS(EIGOU_1)
        // 150bf8 block
        constexpr uint32_t kCount = 0x194u, kTurn = 0x198u, kFirstState = 0x100u, kSecondState = 0x118u,
                           kKind = 0x130u, kChosen = 0x1acu, kMode = 0x1b0u, kTime = 0x1b4u, kSwing = 0x1c8u,
                           kPictures = 0x1d4u, kModel = 0x970u;
#else
        // 14f370 block
        constexpr uint32_t kCount = 0x184u, kTurn = 0x188u, kFirstState = 0xf0u, kSecondState = 0x108u, kKind = 0x120u,
                           kChosen = 0x19cu, kTime = 0x1a4u, kSwing = 0x1b8u, kPictures = 0x1c0u, kModel = 0xe6cu;
#endif

        uint32_t pictureWidth(uint32_t n) { return 16u + n; }
        uint32_t pictureHeight(uint32_t n) { return 40u + n; }

        struct Ring
        {
            int32_t count;
            float turn, time;
            uint32_t chosen, mode;
            bool text;
        };

        void seedRing(const Ring &k)
        {
            seedGlyphs();
            std::memset(mem(kObj), 0, 0x1000u);
            put32(kObj + kCount, static_cast<uint32_t>(k.count));
            putF(kObj + kTurn, k.turn);
            put32(kObj + kChosen, k.chosen);
            putF(kObj + kTime, k.time);
#if GA2_DISC_IS(EIGOU_1)
            put32(kObj + kMode, k.mode);
#endif
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            putF(kObj + kSwing, 0.5f);
#endif
            put32(kObj + kModel, 0u); // no model to draw
            for (uint32_t i = 0; i < 6u; ++i)
            {
                put32(kObj + kFirstState + 4u * i, 1u + (i & 1u));
                put32(kObj + kSecondState + 4u * i, (i >> 1) & 1u);
                put32(kObj + kKind + 4u * i, i == 0u ? 0u : i == 1u ? 1u : i == 2u ? 4u : i == 3u ? 5u : i == 4u ? 6u : 3u);
            }
            // a different picture in every place an index can reach
            for (uint32_t n = 0; n < 36u; ++n)
            {
                texture(kPics + 0x100u * n, pictureWidth(n), pictureHeight(n));
                put32(kObj + kPictures + 4u * n, kPics + 0x100u * n);
            }
            // the curve: 0.25 at its start rising by 1/256 a step
            for (uint32_t i = 0; i < 100u; ++i)
                put16(kData_CurveTable + 2u * (200u + i), static_cast<uint16_t>(1024u + 16u * i));
            putF(kData_Table_RippleStart_t216, 0.0f);
            putF(kData_Table_RippleStart_t216 + 4u, 0.125f);
            putF(kData_Table_RippleStart_t216 + 8u, 0.25f);
            put32(kData_Word_TensionShown_t216, 7u);
            put32(kData_Word_TensionShown_t216 + 4u, k.text ? 7u : 8u);
            str(kData_Str_Tension_t216, "TENSION = %d\n");
            const uint32_t ring = kData_Obj_TensionText_t216;
            std::memset(mem(ring), 0, 0x40u);
            std::memset(mem(kStrings), 0, 0x800u);
            put32(ring + 0xcu, 64u);
            put32(ring + 0x10u, 64u);
            put32(ring + 0x14u, kStrings);
            put32(ring + 0x1cu, 4u);
        }

        void picture(float x, float y, uint32_t n, uint32_t alpha, float scaleX, float scaleY)
        {
            const float halfWidth = static_cast<float>(pictureWidth(n)) * 0.5f * scaleX;
            const float halfHeight = static_cast<float>(pictureHeight(n)) * 0.5f * scaleY;
            (void)Axl_SetRasterTextureState_C04711(kPics + 0x100u * n, 0);
            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alpha);
            Axl_SetRect(0, 0, static_cast<int32_t>(pictureWidth(n)), static_cast<int32_t>(pictureHeight(n)));
            Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, x - halfWidth, y - halfHeight, x + halfWidth, y + halfHeight);
            (void)Axl_CopyRecordTail_C04798();
        }

        void ripples(float x, float y, uint32_t n, float time)
        {
            const float starts[3]{0.0f, 0.125f, 0.25f};
            for (const float start : starts)
            {
                if (time < start || !(time < start + 0.25f))
                    continue;
                const float curve = Cg_SampleCurve((time - start) * 4.0f, 2);
                const uint64_t one = 0x3ff0000000000000ull, quarter = 0x3fd0000000000000ull;
                const uint64_t product = Libgcc_muldf3(Libgcc_subdf3(one, Libgcc_extendsfdf2(curve)), quarter);
#if GA2_DISC_IS(EIGOU_1)
                const float grow = Libgcc_truncdfsf2(Libgcc_adddf3(one, product));
#else
                const float grow = Libgcc_truncdfsf2(Libgcc_adddf3(product, one));
#endif
                const int32_t alpha = ::ga2::cvtWS((curve * 0.75f) * 128.0f);
                if (alpha > 0)
                    picture(x, y, n, static_cast<uint32_t>(alpha), grow, grow);
            }
        }

        void ringModel(const Ring &k)
        {
            const uint32_t kinds[6]{0u, 1u, 4u, 5u, 6u, 3u};
            for (int32_t i = 0; i < k.count; ++i)
            {
                const uint32_t u = static_cast<uint32_t>(i);
#if GA2_DISC_IS(EIGOU_1)
                if (u != k.chosen && ((k.mode == 1u && k.time < 0.0f) || (k.mode >= 2u && k.mode <= 4u)))
                    continue;
#endif
                const float full = ::ga2::floatFromBits(0x40c90fdau), half = ::ga2::floatFromBits(0x40490fdau),
                            third = ::ga2::floatFromBits(0x3f860a91u);
                float angle = full / static_cast<float>(k.count) * static_cast<float>(i);
                angle = angle + k.turn;
                const float cosine = Axl_Cos(angle);
                const float sine = Axl_Sin(angle);
                const float x = sine * 156.0f + 432.0f, y = (-cosine) * 156.0f + 240.0f;
                const uint32_t column = kinds[u] == 0u ? 2u : (kinds[u] == 4u || kinds[u] == 5u) ? 1u : 0u;
                while (half <= angle)
                    angle = angle - full;
                while (angle < -half)
                    angle = angle + full;
                const float away = std::fabs(angle);
                const uint32_t first = get32(kObj + kFirstState + 4u * u), second = get32(kObj + kSecondState + 4u * u);
                const uint32_t entry = 3u * second + 6u * (first - 1u) + column;
#if GA2_DISC_IS(EIGOU_1)
                const float oneThird = ::ga2::floatFromBits(0x3eaaaaaau);
                float scale = oneThird;
                if (away < third)
                    scale = (1.0f - ::ga2::fdivS(away, third)) * oneThird + oneThird;
                if (k.mode == 1u && !(k.time < 0.0f))
                {
                    const float fifth = ::ga2::floatFromBits(0x3e999999u);
                    if (u == k.chosen)
                        scale = scale + ::ga2::fdivS(k.time * ::ga2::floatFromBits(0x3eaaaaacu), fifth);
                    else
                        scale = scale * (1.0f - ::ga2::fdivS(k.time, fifth));
                }
                if ((k.mode == 1u && k.time < 0.0f) || (k.mode >= 2u && k.mode <= 4u))
                    scale = 1.0f;
                const float upright = u == k.chosen ? scale * Libc_cosf(0.5f) : scale;
                picture(x, y, entry, 0x80u, scale, upright);
                if (k.mode == 3u && u == k.chosen && !(k.time < 0.0f))
                    ripples(x, y, entry, k.time);
#else
                float scale = 1.0f;
                if (away < third)
                    scale = 2.0f - ::ga2::fdivS(away, third);
                float fade = 1.0f;
                if (scale < 1.5f)
                    fade = (scale - 1.0f) + (scale - 1.0f);
                if (fade < 1.0f)
                    picture(x, y, 2u * entry, 0x80u, scale, scale);
                scale = scale * 0.5f;
#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(ZETTAI)
                const float upright = scale;
#else
                const float upright = scale * Libc_cosf(0.5f);
#endif
                const int32_t alpha = ::ga2::cvtWS(fade * 128.0f);
                if (alpha > 0)
                    picture(x, y, 2u * entry + 1u, static_cast<uint32_t>(alpha), scale, upright);
                if (u == k.chosen && !(k.time < 0.0f))
                    ripples(x, y, 2u * entry + 1u, k.time);
#endif
            }
#if GA2_DISC_IS(EIGOU_1)
            if (k.mode == 0u)
                Common_DrawOwnRippleModel_C01299(gptr<void>(kObj));
#else
            Common_DrawOwnRippleModel_C01299(gptr<void>(kObj));
#endif
            if (k.text)
                Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_TensionText_t216),
                                                  gptr<const char>(kData_Str_Tension_t216), sext(kinds[k.chosen]), 0u, 0u,
                                                  0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }

        void ringCases()
        {
            const Ring cases[] = {
                {0, 0.0f, -1.0f, 0u, 0u, false},  {0, 0.0f, -1.0f, 4u, 0u, true},   {-3, 0.0f, 0.1f, 2u, 0u, true},
                {1, 0.0f, -1.0f, 0u, 0u, false},  {4, 0.0f, -1.0f, 1u, 0u, true},   {6, 0.9f, 0.05f, 0u, 0u, false},
                {6, 0.6f, 0.2f, 1u, 0u, false},   {6, -0.9f, 0.3f, 5u, 0u, true},   {5, 7.0f, 0.45f, 2u, 0u, false},
                {5, -7.0f, 0.6f, 3u, 0u, false},  {4, 0.3f, 0.0f, 0u, 3u, false},   {4, 0.3f, 0.2f, 2u, 3u, false},
                {4, 0.3f, -0.5f, 2u, 3u, false},  {6, 0.2f, 0.1f, 1u, 1u, false},   {6, 0.2f, -0.1f, 1u, 1u, false},
                {4, 0.2f, 0.1f, 3u, 2u, false},   {4, 0.2f, 0.1f, 3u, 4u, false},   {4, 0.2f, 0.1f, 3u, 5u, false},
            };
            for (const Ring &k : cases)
                (void)compare([&](World &) { seedRing(k); },
                              [](World &) { Game_DrawTensionRing_C01283(gptr<void>(kObj)); },
                              [&](World &) { ringModel(k); }, __LINE__);
        }
    }

    int runW216Draw()
    {
        const int before = ::ga2test::counters().failures;
        ring216::sceneCases();
        ring216::rectCases();
        ring216::mapLineCases();
        ring216::saveListCases();
        ring216::ringCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW216Draw);
} // namespace tests
GA2_END_DISC_NS
