// t238: the draw callbacks. Each runs as a guest entry over the drawing world of w_t213_support.h and its memory image is
// compared with the one the listing's callees leave with the arguments written out here.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/fpu.h"
#include "w_t238_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace t238test
{
    namespace
    {
        constexpr uint32_t kSprite = kW + 0x100u, kOwnerAt = kW + 0x400u, kRec = kW + 0x1000u;

        // an untextured, unrotated quad sprite
        void seedSprite()
        {
            for (uint32_t o = 4u; o < 0x40u; o += 4u)
                put32(kSprite + o, 0x5a5a5a5au);
            put32(kSprite + 8u, 0u);
            put32(kSprite + 0xcu, kTexA);
            put32(kSprite + 0x10u, 0x80ffffffu);
            putF(kSprite + 0x14u, 10.0f);
            putF(kSprite + 0x18u, 20.0f);
            putF(kSprite + 0x1cu, 110.0f);
            putF(kSprite + 0x20u, 220.0f);
            for (uint32_t o = 0x24u; o <= 0x34u; o += 4u)
                put32(kSprite + o, 0u);
            putF(kSprite + 0x38u, 1.0f);
            putF(kSprite + 0x3cu, 1.0f);
        }
        void modelSprite() { Common_DrawSpriteObject_C00527(gptr<void>(kSprite)); }

        void spriteCases()
        {
            same(
                [] {
                    begin();
                    seedSprite();
                },
                [](Env &env) {
                    (void)invoke<&Game_DrawSpriteCallback_C02771>(env, true, kAddr_Game_DrawSpriteCallback_C02771,
                                                                  uint64_t{1u}, uint64_t{2u}, uint64_t{3u},
                                                                  gptr<void>(kSprite));
                },
                modelSprite);
        }

        void fullCases()
        {
            struct Case
            {
                uint32_t first, second;
                bool drawn;
            };
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kRecordAt = 0x13cu, kFirstAt = 0x1e4u, kSecondAt = 0x1e8u;
            const Case cases[] = {{5u, 5u, true},  {5u, 4u, false}, {5u, 6u, false},
                                  {0u, 0u, true},  {0xffffffffu, 0xffffffffu, true}, {0x80000000u, 0u, false}};
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFirstAt = 0x224u, kSecondAt = 0x228u;
#else
            constexpr uint32_t kFirstAt = 0x218u, kSecondAt = 0x21cu;
#endif
            constexpr uint32_t kRecordAt = 0x10cu;
            const Case cases[] = {{5u, 5u, true},          {5u, 4u, false},
                                  {5u, 6u, true},          {0xffffffffu, 0u, true},
                                  {0u, 0xffffffffu, false}, {0x80000000u, 0x7fffffffu, true},
                                  {0x7fffffffu, 0x80000000u, false}};
#endif
            for (const Case &k : cases)
                same(
                    [&] {
                        begin();
                        seedSprite();
                        put32(kOwnerAt + kRecordAt, kRec);
                        put32(kRec + kFirstAt, k.first);
                        put32(kRec + kSecondAt, k.second);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawSpriteWhenFull_C02692>(env, true, kAddr_Game_DrawSpriteWhenFull_C02692,
                                                                      uint64_t{1u}, uint64_t{2u}, uint64_t{3u},
                                                                      gptr<void>(kSprite), gptr<void>(kOwnerAt));
                    },
                    [&] {
                        if (k.drawn)
                            modelSprite();
                    });
        }

        // C03515: the panel holds the alpha quad object at +0x20, elapsed at +0x24 and the total at +0x28
        void fadingCases()
        {
            constexpr uint32_t kPanel = kW + 0x100u, kQuadObject = kW + 0x200u, kHeader = kW + 0x400u,
                               kQuads = kW + 0x800u, kViewVt = kW + 0x600u;
            struct Case
            {
                bool set;
                float elapsed, total, alpha;
            };
            const Case cases[] = {{false, 1.0f, 4.0f, 0.0f}, {true, 1.0f, 4.0f, 0.75f},
                                  {true, 1.0f, 3.0f, ::ga2::fdivS(2.0f, 3.0f)}, {true, 1.0f, 0.0f, 1.0f},
                                  {true, 1.0f, -2.0f, 1.0f},  {true, 4.0f, 4.0f, 0.0f},
                                  {true, 6.0f, 4.0f, -0.5f}};
            for (const Case &k : cases)
                same(
                    [&] {
                        begin();
                        put32(kData_Ptr_ModelSystem_t238, kSystem);
                        put32(kPanel + 0x20u, k.set ? kQuadObject : 0u);
                        putF(kPanel + 0x24u, k.elapsed);
                        putF(kPanel + 0x28u, k.total);
                        put32(kQuadObject + 0x10u, kHeader);
                        put32(kQuadObject + 0x14u, kQuads);
                        put32(kQuadObject + 0x1cu, 7u);
                        put32(kHeader + 0xacu, kTexA);
                        put32(kHeader + 0xc0u, 2u);
                        for (uint32_t q = 0; q < 2u; ++q)
                            for (uint32_t i = 0; i < 16u; ++i)
                                putF(kQuads + 0x40u * q + 4u * i, i == 3u ? 1.0f : static_cast<float>(q * 16u + i + 1u));
                        put32(kData_Word_DebugPageA_t201, 3u);
                        put32(kData_Word_DebugPageB_t201, 4u);
                        put32(kData_Word_DrawParam_t201, kParam);
                        put32(kCamera + 0x200u + 0xc8u, kViewVt);
                        put16(kViewVt + 0x18u, 0x10u);
                        put32(kViewVt + 0x1cu, stubAddress(2));
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawFadingPanel_C03515>(env, true, kAddr_Game_DrawFadingPanel_C03515,
                                                                   gptr<void>(kPanel));
                        GA2T_CHECK(get32(kCameraTable + 0x18u) == (k.set ? 1u : 0u));
                        if (k.set)
                        {
                            bool seen = false;
                            for (const Seen &s : stubs().seen)
                                seen = seen || (s.stub == 2u &&
                                                static_cast<uint32_t>(s.a0) == kCamera + 0x210u);
                            GA2T_CHECK(seen);
                        }
                    },
                    [&] {
                        if (!k.set)
                            return;
                        Common_SelectViewObject_C00463(gptr<void>(kCameraTable), 1);
                        Game_DrawAlphaQuads_C03520(gptr<void>(kQuadObject), k.alpha);
                    });
        }

        // C03659: the panel arrives in t0. In state 1 with no history manager yet the draw creates one.
        void historyCases()
        {
            constexpr uint32_t kPanel = kW + 0x100u;
            for (const uint32_t state : {1u, 2u, 0u, 3u})
                same(
                    [&] {
                        begin();
                        put32(kData_Ptr_HistoryMgr_t232, 0u);
                        put32(kPanel + 0x4cu, state);
                    },
                    [&](Env &env) {
                        (void)invoke<&Game_DrawHistoryPanelCallback_C03659>(
                            env, true, kAddr_Game_DrawHistoryPanelCallback_C03659, uint64_t{1u}, uint64_t{2u},
                            uint64_t{3u}, uint64_t{4u}, gptr<void>(kPanel));
                        GA2T_CHECK((get32(kData_Ptr_HistoryMgr_t232) != 0u) == (state == 1u || state == 2u));
                    },
                    [&] { Game_DrawHistoryPanel_C03649(gptr<void>(kPanel)); });
        }

#if !GA2_FAMILY_IS(A)
        void numberCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kNumberAt = 0x128u;
#else
            constexpr uint32_t kNumberAt = 0xf4u;
#endif
            constexpr uint32_t kObject238 = kW + 0x2000u, kTextures = kW + 0x3000u;
            for (const uint32_t number : {0u, 7u, 1234u})
                for (const uint32_t byte : {0u, 0x99u, 0xffu})
                    same(
                        [&] {
                            begin();
                            put32(kObject238 + kNumberAt, number);
                            for (uint32_t i = 0; i < 12u; ++i)
                            {
                                texture(kTextures + 0x80u * i, 8u + 4u * i, 12u + 2u * i);
                                put32(kObject238 + 0x14u + 4u * i, kTextures + 0x80u * i);
                            }
                            *mem(kSprite + 0x13u) = static_cast<uint8_t>(byte);
                            putF(kSprite + 0x18u, 70.5f);
                            putF(kSprite + 0x1cu, 300.25f);
                        },
                        [&](Env &env) {
                            (void)invoke<&Game_DrawNumberOnSprite_C01328>(
                                env, true, kAddr_Game_DrawNumberOnSprite_C01328, gptr<void>(kObject238), uint64_t{1u},
                                uint64_t{2u}, uint64_t{3u}, gptr<void>(kSprite));
                        },
                        [&] {
                            if (number != 0u)
                                Game_DrawNumber_C01315(gptr<void>(kObject238 + 0x14u), 1, static_cast<int64_t>(number),
                                                       -1, 0, 300.25f, 70.5f, 15.0f, 1.0f,
                                                       ::ga2::fdivS(static_cast<float>(byte), 255.0f));
                        });
        }
#endif
    }

    int runW238Draws()
    {
        const int before = ::ga2test::counters().failures;
        spriteCases();
        fullCases();
        fadingCases();
        historyCases();
#if !GA2_FAMILY_IS(A)
        numberCases();
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW238Draws);
}
GA2_END_DISC_NS
