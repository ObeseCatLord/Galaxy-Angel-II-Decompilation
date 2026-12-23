// t212 drawing tests (C07134, C01881, C07015, C06982). The memory below the stacks after the native is compared with that
// after a model that calls the same callees with arguments written out here by hand from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t212.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t212_support.h"

#include <cstring>
#include <limits>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t212test;

    namespace
    {
        // ------------------------------------------------------------------------------------------------ C01881
        constexpr uint32_t kText212 = 0x00610000u, kGlyphA = 0x00605000u, kGlyphB = 0x00605100u;

        void glyphTexture212(uint32_t at, uint32_t width, uint32_t height)
        {
            std::memset(mem(at), 0, 0x60u);
            put32(at, 0x76543210u);
            put32(at + 4u, 2u);
            put32(at + 8u, 0x21u);
            *mem(at + 0x5au) = 0x10u;
            putHalf(at + 0x54u, width);
            putHalf(at + 0x56u, height);
        }

        // Three text records that C03282 can draw.
        void seedText212()
        {
            constexpr uint32_t kDrawBuffer = 0x00a80000u;
            put32(kData_StateBlock_7f8d20, 1u);
            put32(kData_AxlBss - 0x2dd0u, 1u);
            put32(kData_StateBlock_7f8d20 + 0x64u, kDrawBuffer);
            put32(kData_PacketState_t171 + 4u, kDrawBuffer);
            for (uint32_t i = 0; i < 0xc0u; ++i)
                *mem(Axl_AddrOf_7f8e10().addr + i) = static_cast<uint8_t>(i * 5u + 3u);
            put32(Axl_GetStateMember().addr + 8u, 640u);
            put32(Axl_GetStateMember().addr + 0xcu, 448u);
            put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
            constexpr uint32_t table = kData_BlockTable_7f96e8;
            putHalf(table + 0x2004u, 0u);
            putHalf(table + 0x2008u, 2u);
            putHalf(table + 0x200au, 0x100u);
            putHalf(table + 0x200cu, 2u);
            put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool), 0x00a90000u, 0x60 * 4, 0x60);
            put32(kData_TexList, kData_TexList);
            put32(kData_TexList + 4u, kData_TexList);
            glyphTexture212(kGlyphA, 64u, 32u);
            glyphTexture212(kGlyphB, 16u, 8u);
            for (const uint32_t code : {uint32_t{'A'}, uint32_t{'B'}})
            {
                const uint32_t slot = kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u;
                put32(slot, code);
                put32(slot + 4u, 20u);
                put32(slot + 8u, code == 'A' ? 7u : 17u);
            }
            put32(kData_Word_GlyphUploadDbp_t196, 0x1234u);
            put32(kData_Word_GlyphTexture_t196, kGlyphA);
            put32(kData_Word_AsciiTexture_t196, kGlyphB);
            put32(kData_Word_AsciiTextureSeen_t196, 0x5555u);
            const uint32_t records[] = {'A', 'B', 'A'};
            for (uint32_t i = 0; i < 3u; ++i)
            {
                *mem(kText212 + 8u * i) = 0u;
                *mem(kText212 + 8u * i + 1u) = 36u;
                putHalf(kText212 + 8u * i + 2u, records[i]);
                put32(kText212 + 8u * i + 4u, 0x80402010u);
            }
            put32(kText212 + 0x1c00u, 0u);
            put32(kText212 + 0x1c08u, 3u);
            put32(kText212 + 0x1c0cu, 3u);
        }

        void selection212(Env &env)
        {
            struct Case
            {
                uint32_t shown, row;
                float old, eased; // eased: the float left in +0x180
                uint32_t y;       // the bar's top
            };
            const float blend = 50.0f * floatOf(0x3e99999au) + 90.0f * floatOf(0x3f333333u);
            const float minus = -7.0f * floatOf(0x3e99999au) + 2.0f * floatOf(0x3f333333u);
            // the row's top is (20 + 8) - 8 * 0.5 = 24, plus 22 per row
            const Case cases[] = {
                {1u, 3u, 0.0f, 90.0f, 90u},
                {1u, 3u, -0.0f, 90.0f, 90u},
                {1u, 3u, 50.0f, blend, static_cast<uint32_t>(static_cast<int32_t>(blend))},
                {0x100u, 0xffffffffu, -7.0f, minus, static_cast<uint32_t>(static_cast<int32_t>(minus))},
                {0u, 3u, 50.0f, 50.0f, 0u},
            };
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    const auto seed = [&] {
                        seedTextures212();
                        seedText212();
                        seedSprite212(kTexA);
                        std::memset(mem(kObject), 0, 0x200u);
                        put32(kObject + 0x164u, kText212);
                        put32(kObject + 0x174u, c.shown);
                        put32(kObject + 0x17cu, c.row);
                        putF(kObject + 0x180u, c.old);
                    };
                    same(env, seed,
                         [&] {
                             invoke<&Game_DrawSelectionBarText_C01881>(
                                 env, guest, kAddr_Game_DrawSelectionBarText_C01881, uint64_t{1}, uint64_t{2}, uint64_t{3},
                                 gptr<void>(kSprite), gptr<void>(kObject));
                         },
                         [&] {
                             if (c.shown != 0u)
                             {
                                 putF(kObject + 0x180u, c.eased);
                                 Axl_SetRecordBytes_2cf4e0(0x80u, 0xfeu, 0xffu, 0x80u);
                                 // the left edge is (10 + 4) - 4 * 2 = 6
                                 Axl_SetRecordCentered4_2cf4e0(6u, c.y, 6u + 0xfcu, c.y + 0x16u, 0u);
                                 (void)Axl_CopyFloatBlock3ToPacket();
                             }
                             Game_DrawObjectText_C03282(gptr<const uint8_t>(kText212), 0u, 6.0f, 24.0f);
                         },
                         __LINE__);
                    GA2T_CHECK(get32(kObject + 0x180u) == floatBitsOf(c.eased));
                }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------ C07134
        constexpr uint32_t kGame = 0x00630000u;

        void tinted212(Env &env)
        {
            struct Case
            {
                uint32_t flags;
                float level;
                uint32_t texture, a; // a: the alpha byte passed on
            };
            const Case cases[] = {
                {4u, 128.0f, 0u, 64u},      {4u, 127.0f, kTexB, 64u},  {0xffffffffu, 126.9f, 0u, 63u},
                {4u, 255.0f, kTexB, 128u},  {4u, 256.0f, 0u, 0u},      {4u, -1.0f, 0u, 128u},
                {4u, 2147483648.0f, 0u, 0u}, {4u, 2147483904.0f, kTexB, 0u}, {0u, 128.0f, 0u, 0u},
                {0xfffffffbu, 128.0f, kTexB, 0u},
            };
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    const auto seed = [&] {
                        seedTextures212();
                        seedSprite212(c.texture);
                        put32(kData_Ptr_Game_t212, kGame);
                        put32(kGame + 0x700u, c.flags);
                        putF(kData_Flt_PictureAlpha_t212, c.level);
                    };
                    same(env, seed,
                         [&] {
                             invoke<&Game_DrawTintedPicture_C07134>(env, guest, kAddr_Game_DrawTintedPicture_C07134,
                                                                    uint64_t{1}, uint64_t{2}, uint64_t{3},
                                                                    gptr<void>(kSprite));
                         },
                         [&] {
                             if ((c.flags & 4u) == 0u)
                                 return;
                             // bytes 0x12, 0x35, 0xff halved, rounded up
                             if (c.texture != 0u)
                             {
                                 (void)Axl_SetRasterTextureState_C04711(c.texture, 0);
                                 Axl_SetRecordBytes_2cf4a0(9u, 27u, 128u, c.a);
                                 Axl_SetRect(0, 0, 16, 8);
                                 Axl_SetRecordCorners4_2cf4a0(0u, 6.0f, 24.0f, 206.0f, 124.0f);
                                 (void)Axl_CopyRecordTail_C04798();
                             }
                             else
                             {
                                 Axl_SetRecordBytes_2cf4e0(9u, 27u, 128u, c.a);
                                 Axl_SetRecordCorners4_2cf4e0(0u, 6.0f, 24.0f, 206.0f, 124.0f);
                                 (void)Axl_CopyFloatBlock3ToPacket();
                             }
                         },
                         __LINE__);
                }
        }

        // ------------------------------------------------------------------------------------------------ C07015
        constexpr uint32_t kSelf = 0x00640000u, kCg = 0x00641000u, kDesc = 0x00642000u, kSelection = 0x00643000u,
                           kUnit = 0x00644000u, kOther = 0x00645000u, kThird = 0x00646000u, kHolder = 0x00647000u,
                           kList = 0x00647100u, kEntry = 0x00647200u, kGrid = 0x00648000u, kColumns = 0x00648100u,
                           kCells = 0x00648200u, kSentinel = 0x00648300u, kNode = 0x00648400u, kTriangle = 0x00648500u,
                           kManager = 0x00649000u, kMarkerGame = 0x0064a000u, kRenderer = 0x0064c000u;

        enum class Out
        {
            Hidden,
            Untouched,
            Two,
            Destination,
            Centre
        };

        struct Marker
        {
            uint32_t word448 = 0u;
            int32_t state = 0;
            uint32_t selected = kUnit;
            uint32_t alive = 1u;
            int32_t hp = 1;
            uint32_t range = 0u, word54c = 0u, kind = 0u;
            uint32_t other2fc = kOther, other300 = kThird;
            int32_t otherHp = 1;
            uint32_t otherAlive = 1u;
            float depth = 2.0f;
            float ux = 100.0f, uy = 200.0f, ox = 130.0f, oy = 240.0f;
            float entry = 1.0f; // both coordinates of the list entry: 1 is inside the triangle, 100 outside the grid
        };

        void seedUnit212(uint32_t at, uint32_t alive, int32_t hp, float x, float y)
        {
            std::memset(mem(at), 0, 0x400u);
            put32(at + 0x364u, alive);
            put32(at + 0x1d0u, static_cast<uint32_t>(hp));
            putF(at + 0x1a0u, x);
            putF(at + 0x1a4u, y);
        }

        void seedMarker212(const Marker &c)
        {
            openPacket();
            std::memset(mem(kSelf), 0x11, 0x100u);
            put32(kSelf + 0x60u, kCg);
            put32(kSelf + 0x64u, 1u);
            put32(kSelf + 0x78u, 0xaa112233u);
            put32(kSelf + 0x7cu, 0xbb445566u);
            std::memset(mem(kCg), 0, 0x100u);
            put32(kCg + 8u, 2u);
            put32(kCg + 0x10u, 0x20000000u);
            put32(kCg + 0x28u, kDesc);
            std::memset(mem(kDesc), 0, 0x200u);
            put32(kDesc + 0xcu, 7u);
            put32(kDesc + 0x10u, 0x00633000u);
            put32(kDesc + 0x14u, 0x00633100u);

            put32(kData_Ptr_Game_t212, kMarkerGame);
            put32(kData_Ptr_ModelSet_t212, kHolder);
            std::memset(mem(kMarkerGame), 0, 0x800u);
            put32(kMarkerGame + 0x448u, c.word448);
            put32(kMarkerGame + 0x458u, kManager);
            put32(kMarkerGame + 0x510u, kGrid);
            put32(kMarkerGame + 0x514u, kSelection);
            put32(kMarkerGame + 0x54cu, c.word54c);
            // result = x * row0 + y * row1 + z * row2 + w * row3
            const float matrix[16]{1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                   0.0f, 1.0f, 0.0f, 0.0f, 2048.0f, 2048.0f, 0.0f, c.depth};
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kMarkerGame + 0x4c0u + 4u * i, matrix[i]);

            put32(kSelection + 8u, static_cast<uint32_t>(c.state));
            put32(kSelection + 0x28u, c.selected);
            seedUnit212(kUnit, c.alive, c.hp, c.ux, c.uy);
            put32(kUnit + 0x168u, c.range);
            put32(kUnit + 0x2f4u, c.kind);
            put32(kUnit + 0x2fcu, c.other2fc);
            put32(kUnit + 0x300u, c.other300);
            putF(kUnit + 0x310u, 4000.0f);
            putF(kUnit + 0x314u, 999.0f);
            putF(kUnit + 0x318u, 2000.0f);
            seedUnit212(kOther, c.otherAlive, c.otherHp, c.ox, c.oy);
            seedUnit212(kThird, c.otherAlive, c.otherHp, c.ox + 1.0f, c.oy + 1.0f);

            for (int32_t i = -1; i < 16; ++i)
                put32(kData_Tab_MarkerColour_t212 + static_cast<uint32_t>(4 * i), 0x77000000u + 0x1234u * static_cast<uint32_t>(i + 2));

            put32(kHolder + 0xcu, kList);
            put32(kList, kEntry);
            putF(kEntry, c.entry);
            putF(kEntry + 8u, c.entry);
            put32(kGrid + 4u, 1u);
            put32(kGrid + 8u, 1u);
            put32(kGrid + 0x14u, kColumns);
            put32(kColumns, kCells);
            put32(kCells + 4u, kSentinel);
            put32(kSentinel, kNode);
            put32(kNode, kSentinel);
            put32(kNode + 8u, kTriangle);
            putF(kTriangle, 0.0f);
            putF(kTriangle + 8u, 0.0f);
            putF(kTriangle + 0x10u, 7.0f);
            putF(kTriangle + 0x18u, 0.0f);
            putF(kTriangle + 0x20u, 0.0f);
            putF(kTriangle + 0x28u, 7.0f);
            put32(kTriangle + 0xcu, 7u);

            // what drawing the points does reads: the point tables, the chunk, and the pipeline's functions
            put32(kData_Obj_PointTables_t190 + 0x30u, 2u);
            put32(kData_Obj_PointTables_t190 + 0x10u, 4u);
            put32(kData_PacketState_t171 + 4u, kPacket);
            put32(kData_Obj_Chunks_C04762 + 4u, 0x00dc0000u);
            put32(kData_Obj_Chunks_C04762 + 8u, 100u);
            put32(0x00dc0008u, 0x00dc1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (const uint32_t o : {0x1cu, 0x20u, 0x24u, 0x30u, 0x34u, 0x74u})
                put32(kRenderer + o, stubAddress(0));
        }

        void drawModel212(uint32_t colour)
        {
            const uint32_t data = Cg_GetData(gptr<void>(kManager), gptr<void>(kCg), gptr<uint32_t>(kScratch)).addr;
            for (const uint32_t o : {0x14u, 0x08u})
                put32(data + o, colour);
            for (const uint32_t o : {0x50u, 0x20u, 0x2cu, 0x38u, 0x44u})
                put32(data + o, colour | 0x80000000u);
            Common_FlipAndDrawPoints_C00584(kManager, kCg, static_cast<int32_t>(get32(kScratch)));
        }

        uint32_t tableColour212m(int32_t kind) { return (0x77000000u + 0x1234u * static_cast<uint32_t>(kind + 2)) & 0xffffffu; }

        struct Expect
        {
            Out out;
            float x, y, cx, cy;
            uint32_t colour;
        };

        void marker212(Env &env)
        {
            std::vector<std::pair<Marker, Expect>> cases;
            const Expect hidden{Out::Hidden, 0, 0, 0, 0, 0u};
            const Expect untouched{Out::Untouched, 0, 0, 0, 0, 0u};
            const auto two = [](int32_t kind, float x, float y, float cx, float cy) {
                return Expect{Out::Two, x, y, cx, cy, tableColour212m(kind)};
            };
            const auto add = [&](auto change, Expect e) {
                Marker m;
                change(m);
                cases.push_back({m, e});
            };
            add([](Marker &m) { m.word448 = 1u; }, hidden);
            for (const int32_t state : {-1, 2, 11, 0x7fffffff, std::numeric_limits<int32_t>::min()})
                add([&](Marker &m) { m.state = state; }, untouched);
            for (const int32_t state : {0, 3, 10})
                add([&](Marker &m) { m.state = state; }, two(0, 130.0f, 240.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.selected = 0u; }, hidden);
            add([](Marker &m) { m.alive = 0u; }, hidden);
            add([](Marker &m) { m.hp = 0; }, hidden);
            add([](Marker &m) { m.hp = -1; }, hidden);
            add([](Marker &m) { m.range = 10u; }, hidden);
            add([](Marker &m) { m.range = 0x31u; }, hidden);
            add([](Marker &m) { m.range = 0x32u; }, two(0, 130.0f, 240.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.range = 0x32u; m.word54c = 1u; }, hidden);
            add([](Marker &m) { m.range = 0x33u; }, two(0, 130.0f, 240.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.range = 0x33u; m.word54c = 0x100u; }, hidden);
            add([](Marker &m) { m.range = 0x3cu; m.word54c = 1u; }, two(0, 130.0f, 240.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.kind = 3u; }, two(3, 130.0f, 240.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.kind = 4u; }, two(4, 131.0f, 241.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.kind = 7u; }, two(7, 131.0f, 241.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.kind = 8u; }, two(8, 130.0f, 240.0f, 100.0f, 200.0f));
            add([](Marker &m) { m.kind = 0xffffffffu; }, two(-1, 130.0f, 240.0f, 100.0f, 200.0f));
            // the limits, one coordinate at a time and at the limit itself
            add([](Marker &m) { m.ox = -2000.0f; m.uy = -2000.0f; }, two(0, -1727.0f, 240.0f, 100.0f, -1807.0f));
            add([](Marker &m) { m.oy = -2000.0f; m.ux = -2000.0f; }, two(0, 130.0f, -1807.0f, -1727.0f, 200.0f));
            add([](Marker &m) { m.ox = -1727.0f; m.oy = -1807.0f; m.ux = -1807.0f; m.uy = -1727.0f; },
                two(0, -1727.0f, -1807.0f, -1727.0f, -1727.0f));
            // no live second unit: state 1 of the unit's own kind shows the destination, others nothing
            add([](Marker &m) { m.other2fc = 0u; }, hidden);
            // (4 + 2048) / 2 - 2048 + 320, (2 + 2048) / 2 - 2048 + 240
            const Expect destination{Out::Destination, -702.0f, -783.0f, 100.0f, 200.0f, tableColour212m(1)};
            add([](Marker &m) { m.kind = 1u; m.other2fc = 0u; }, destination);
            add([](Marker &m) { m.kind = 1u; m.otherHp = 0; }, destination);
            add([](Marker &m) { m.kind = 1u; m.otherAlive = 0u; }, destination);
            add([](Marker &m) { m.kind = 1u; m.otherHp = -5; m.depth = -1.0f; m.ux = -1800.0f; m.uy = -1900.0f; },
                Expect{Out::Destination, -1727.0f, -1807.0f, -1727.0f, -1807.0f, tableColour212m(1)});
            add([](Marker &m) { m.kind = 1u; m.other2fc = 0u; m.depth = 0.0f; },
                Expect{Out::Hidden, 0, 0, 0, 0, tableColour212m(1)});
            add([](Marker &m) { m.kind = 1u; m.other2fc = 0u; m.depth = -0.0f; },
                Expect{Out::Hidden, 0, 0, 0, 0, tableColour212m(1)});
            // state 1: from the screen's centre
            add([](Marker &m) { m.state = 1; }, Expect{Out::Centre, 320.0f, 240.0f, 100.0f, 200.0f, 0x112233u});
            add([](Marker &m) { m.state = 1; m.entry = 100.0f; },
                Expect{Out::Centre, 320.0f, 240.0f, 100.0f, 200.0f, 0x445566u});
            add([](Marker &m) { m.state = 1; m.ux = -3000.0f; m.uy = -3000.0f; m.range = 10u; },
                Expect{Out::Centre, 320.0f, 240.0f, -1727.0f, -1807.0f, 0x112233u});
            add([](Marker &m) { m.state = 1; m.selected = 0u; }, hidden);
            add([](Marker &m) { m.state = 1; m.alive = 0u; }, hidden);
            add([](Marker &m) { m.state = 1; m.hp = 0; }, hidden);

            int index = 0;
            for (const auto &[c, e] : cases)
            {
                const bool guest = (index++ & 1) == 0;
                const Marker &m = c;
                const Expect &x = e;
                same(env, [&] { seedMarker212(m); },
                     [&] {
                         invoke<&Game_UpdateTargetMarker_C07015>(env, guest, kAddr_Game_UpdateTargetMarker_C07015,
                                                                 gptr<void>(kSelf));
                     },
                     [&] {
                         if (x.out == Out::Untouched)
                             return;
                         if (x.out == Out::Hidden)
                         {
                             // a destination at depth 0 has already had its points coloured and drawn
                             if (x.colour != 0u)
                                 drawModel212(x.colour);
                             (void)Cg_SetVisible(gptr<void>(kManager), gptr<void>(kCg), 0);
                             return;
                         }
                         drawModel212(x.colour);
                         const float bias = x.out == Out::Two ? -24.0f : x.out == Out::Centre ? -32.0f : 0.0f;
                         Game_PlaceMarker_C07014(gptr<void>(kSelf), x.x, x.y, x.cx, x.cy, bias);
                     },
                     __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C06982
        constexpr uint32_t kTrail = 0x00650000u, kBlock = kTrail + 0x60u, kAtoms = 0x00651000u, kSecond = 0x00652000u,
                           kTrailGame = 0x00653000u, kTrailHolder = 0x00654000u, kTrailList = 0x00654100u,
                           kChunk = 0x006b0000u;

        struct Trail
        {
            uint32_t word448;
            int32_t current;
            int32_t pieces;
            float ex, ey, ez; // the edge from the new point to the next
            float width;
            float sx, sy, sz; // the side vector expected (edge x (0,0,1), width / 2 long)
            float fade;
        };

        void seedTrail212(const Trail &c)
        {
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            // the primitive list: vertex memory, the records (the first one is the chunk being filled) and its limit
            put32(kData_Obj_Chunks_C04762, kChunk + 0x1000u);
            put32(kData_Obj_Chunks_C04762 + 4u, kChunk);
            put32(kData_Obj_Chunks_C04762 + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
            // the plug-in table's current entry is the pipeline pointer (AxlBss - 0x370); it already is plug-in 1, so
            // selecting plug-in 1 changes nothing
            put32(kRenderer, 1u);
            put32(kData_PlugInTable_t159, kRenderer);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kRenderer);
            put32(kData_Word_TrailParam_t212, 0x1234u);

            put32(kData_Ptr_Game_t212, kTrailGame);
            put32(kData_Ptr_ModelSet_t212, kTrailHolder);
            put32(kTrailGame + 0x448u, c.word448);
            put32(kTrailHolder + 4u, kSecond);
            put32(kSecond + 0x40u, 0x00ff00ffu);
            put32(kTrailHolder + 0xcu, kTrailList);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t atom = kAtoms + 0x100u * i;
                put32(kTrailList + 4u * i, atom);
                const float matrix[16]{1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                       0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 2.0f, 3.0f + static_cast<float>(i), 1.0f};
                for (uint32_t k = 0; k < 16u; ++k)
                    putF(atom + 0x20u + 4u * k, matrix[k]);
            }
            std::memset(mem(kTrail), 0, 0x100u);
            // the new point: anchor (7, 8, 9) moved by the atom's translation
            putF(kBlock + 4u, 7.0f);
            putF(kBlock + 8u, 8.0f);
            putF(kBlock + 0xcu, 9.0f);
            const float px = 8.0f, py = 10.0f, pz = 12.0f + static_cast<float>(c.word448);
            const uint32_t current = static_cast<uint32_t>(c.current), next = (current + 1u) % 3u,
                           third = (current + 2u) % 3u;
            putF(kBlock + 0x10u + 12u * next, px - c.ex);
            putF(kBlock + 0x14u + 12u * next, py - c.ey);
            putF(kBlock + 0x18u + 12u * next, pz - c.ez);
            putF(kBlock + 0x10u + 12u * third, -20.0f);
            putF(kBlock + 0x14u + 12u * third, -30.0f);
            putF(kBlock + 0x18u + 12u * third, -40.0f);
            put32(kBlock + 0x40u, current);
            put32(kBlock + 0x44u, static_cast<uint32_t>(c.pieces));
            putF(kBlock + 0x4cu, c.width);
        }

        void modelTrail212(const Trail &c)
        {
            const uint32_t identity = kScratch;
            std::memset(mem(identity), 0, 0x40u);
            for (uint32_t i = 0; i < 4u; ++i)
                putF(identity + 0x14u * i, 1.0f);
            (void)Gs_SetAlphaPreset(0u, 1u);
            (void)Gs_SetFrameMask(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 0u);
            AxlAddMatrix(1u, gptr<float>(identity));
            (void)Axl_SetRenderParam7_C04746(0x1234u);
            Axl_SetFlag(1);
            for (const int32_t flag : {3, 5, 6, 7, 8, 2})
                Axl_ClearFlag(flag);
            Axl_SetFlag(4);
            AxlAddMatrix(0u, gptr<float>(identity));
            const float p[3]{8.0f, 10.0f, 12.0f + static_cast<float>(c.word448)};
            const uint32_t current = static_cast<uint32_t>(c.current);
            for (uint32_t k = 0; k < 3u; ++k)
                putF(kBlock + 0x10u + 12u * current + 4u * k, p[k]);
            const float side[3]{c.sx, c.sy, c.sz};
            if (c.pieces >= 2)
            {
                Axl_BeginPrimitive_C04761(0x13u);
                uint32_t corner = current;
                for (int32_t done = 0; done < c.pieces; ++done)
                {
                    const float share = static_cast<float>(c.pieces - done) / static_cast<float>(c.pieces);
                    Axl_SetVec4(255.0f, 255.0f, 255.0f, share * 64.0f * c.fade);
                    for (const float sign : {1.0f, -1.0f})
                    {
                        float v[3];
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            const float at = getF(kBlock + 0x10u + 12u * corner + 4u * k), offset = side[k] * share;
                            v[k] = sign > 0.0f ? at + offset : at - offset;
                        }
                        (void)Axl_AddChunkPoint_C04765(v[0], v[1], v[2]);
                    }
                    corner = (corner + 1u) % 3u;
                }
                (void)Axl_CountAndFlush_C04764();
            }
            AxlAddMatrix(0u, gptr<float>(kAtoms + 0x100u * c.word448 + 0x20u));
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetFrameMask(0u, 0x00ff00ffu);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        void trail212(Env &env)
        {
            GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
            const Trail cases[] = {
                // word448 = 0: not dimmed, even along z
                {0u, 0, 5, 3.0f, 4.0f, 0.0f, 10.0f, 4.0f, -3.0f, 0.0f, 1.0f},
                {0u, 1, 2, 3.0f, 4.0f, 0.0f, 20.0f, 8.0f, -6.0f, 0.0f, 1.0f},
                {0u, 2, 3, 0.0f, 0.0f, 50.0f, 10.0f, 0.0f, 0.0f, 0.0f, 1.0f},
                // dimmed: short and across z, length 150, length 250, along z (widths with an exact width / 2 / length)
                {1u, 2, 4, 3.0f, 4.0f, 0.0f, 10.0f, 4.0f, -3.0f, 0.0f, 1.0f},
                {1u, 0, 3, 150.0f, 0.0f, 0.0f, 18.75f, 0.0f, -9.375f, 0.0f, 0.5f},
                {1u, 1, 3, 250.0f, 0.0f, 0.0f, 31.25f, 0.0f, -15.625f, 0.0f, 0.0f},
                {1u, 0, 3, 0.0f, 0.0f, 50.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f},
                // no ribbon below two pieces
                {0u, 0, 1, 3.0f, 4.0f, 0.0f, 10.0f, 4.0f, -3.0f, 0.0f, 1.0f},
                {1u, 1, 0, 3.0f, 4.0f, 0.0f, 10.0f, 4.0f, -3.0f, 0.0f, 1.0f},
                {0u, 2, -3, 3.0f, 4.0f, 0.0f, 10.0f, 4.0f, -3.0f, 0.0f, 1.0f},
            };
            int index = 0;
            for (const Trail &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                uint64_t got = 0u;
                same(env, [&] { seedTrail212(c); },
                     [&] {
                         got = invoke<&Game_DrawTriangleTrail_C06982>(env, guest, kAddr_Game_DrawTriangleTrail_C06982,
                                                                      gptr<void>(kTrail));
                     },
                     [&] { modelTrail212(c); }, __LINE__);
                GA2T_CHECK(got == 1u);
            }
        }
#endif
    }

    int runW212Draw()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        selection212(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        tinted212(env);
        marker212(env);
        trail212(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW212Draw);
}
GA2_END_DISC_NS
