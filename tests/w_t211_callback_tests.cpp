// t211 tests of the sprite draw callbacks C01885, C02769, C02316, C02319, C02320, C02321, C02202, C02641 and C01019.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t18.h"

#include "w_t211_support.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t211test;

    namespace
    {
        // The callback drew iff `drawn`: native == model, and the model used the packet exactly then.
        template <class Seed, class Native>
        void callback211(Env &env, Seed seed, Native native, bool drawn, int line)
        {
            same(env, seed, native, [&] {
                if (drawn)
                    paint();
            }, line);
            GA2T_CHECK(packetUsed() == drawn);
        }

        void flagCases211(Env &env)
        {
            int index = 0;
            for (const uint32_t flag : {0u, 1u, 0x80000000u})
            {
                const bool guest = (index++ & 1) == 0;
                callback211(env, [&] {
                    seedSprite();
                    put32(kObject + 0x170u, flag);
                }, [&] {
                    invoke<&Game_DrawSpriteIfWord170_C01885>(env, guest, kAddr_Game_DrawSpriteIfWord170_C01885, 1u, 2u,
                                                             3u, sprite(), object());
                }, flag != 0u, __LINE__);
            }
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kHide = 0xb98u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kHide = 0xa8cu;
#else
            constexpr uint32_t kHide = 0x600u;
#endif
            for (const uint32_t hide : {0u, 1u})
                for (const uint32_t ready : {0u, 7u})
                {
                    const bool guest = (index++ & 1) == 0;
                    callback211(env, [&] {
                        seedSprite();
                        put32(kGame + kHide, hide);
                        put32(kGame + kHide - 4u, ready);
                    }, [&] {
                        invoke<&Game_DrawSpriteByGameFlags_C02769>(env, guest, kAddr_Game_DrawSpriteByGameFlags_C02769,
                                                                   1u, 2u, 3u, sprite());
                    }, hide == 0u && ready != 0u, __LINE__);
                }
        }

        void numberCases211(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kKind = 0x168u, kFirst = 0x1d4u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kKind = 0x170u, kFirst = 0x214u;
#else
            constexpr uint32_t kKind = 0x170u, kFirst = 0x208u;
#endif
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kByMode = 0x2e21f0u, kByIndex = 0x2cd220u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kByMode = 0x2ff760u, kByIndex = 0x2e97a8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kByMode = 0x2e3e90u, kByIndex = 0x2ced40u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kByMode = 0x30dcc0u, kByIndex = 0x2f7858u;
#else
            constexpr uint32_t kByMode = 0x300b90u, kByIndex = 0x2ea858u;
#endif
            // C02175's word
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kWord2F4 = 0x354u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kWord2F4 = 0x334u;
#else
            constexpr uint32_t kWord2F4 = 0x2f4u;
#endif
            int index = 0;
            // C02316: the register's upper half is part of the comparison
            for (const uint32_t kind : {2u, 3u, 4u})
                for (const int64_t which : {int64_t{10}, int64_t{11}, int64_t{0x10000000a}, int64_t{0x10000000b}})
                {
                    const bool guest = (index++ & 1) == 0;
                    callback211(env, [&] {
                        seedSprite();
                        put32(kObject + 0xa0u, kUnit);
                        put32(kUnit + kKind, kind);
                    }, [&] {
                        invoke<&Game_DrawSpriteForUnitKind_C02316>(env, guest, kAddr_Game_DrawSpriteForUnitKind_C02316,
                                                                   1u, 2u, which, sprite(), object());
                    }, which == (kind == 3u ? 11 : 10), __LINE__);
                }
            // C02319
            for (const uint32_t unit : {0u, kUnit})
                for (const int64_t which : {int64_t{0x22}, int64_t{-5}, int64_t{0xfffffffb}, int64_t{0x100000022}})
                {
                    const bool guest = (index++ & 1) == 0;
                    callback211(env, [&] {
                        seedSprite();
                        put32(kObject + 0xa0u, unit);
                        put32(kUnit + kWord2F4, 3u);
                        put32(kByMode + 40u, 0x22u);
                        put32(kByMode + 12u, 0xfffffffbu);
                    }, [&] {
                        invoke<&Game_DrawSpriteForUnitMode_C02319>(env, guest, kAddr_Game_DrawSpriteForUnitMode_C02319,
                                                                   1u, 2u, which, sprite(), object());
                    }, which == (unit != 0u ? -5 : 0x22), __LINE__);
                }
            // C02320: only 0x1A..0x1C look at a word; every other number draws; no unit draws nothing
            for (const uint32_t unit : {0u, kUnit})
                for (const int64_t which : {int64_t{-1}, int64_t{0x19}, int64_t{0x1a}, int64_t{0x1b}, int64_t{0x1c},
                                            int64_t{0x1d}, int64_t{0x10000001a}})
                    for (const uint32_t set : {0u, 1u, 2u, 3u})
                    {
                        const bool guest = (index++ & 1) == 0;
                        bool drawn = unit != 0u;
                        if (which >= 0x1a && which <= 0x1c)
                            drawn = drawn && set == static_cast<uint32_t>(which - 0x1a) + 1u;
                        callback211(env, [&] {
                            seedSprite();
                            put32(kObject + 0xa0u, unit);
                            for (uint32_t i = 0; i < 3u; ++i)
                                put32(kUnit + kFirst + 12u * i, set == i + 1u ? 1u : 0u);
                        }, [&] {
                            invoke<&Game_DrawSpriteForUnitGauge_C02320>(env, guest,
                                                                        kAddr_Game_DrawSpriteForUnitGauge_C02320, 1u,
                                                                        2u, which, sprite(), object());
                        }, drawn, __LINE__);
                    }
            // C02321
            for (const uint32_t state : {4u, 5u, 6u})
                for (const int64_t which : {int64_t{77}, int64_t{78}, int64_t{0x10000004d}})
                {
                    const bool guest = (index++ & 1) == 0;
                    callback211(env, [&] {
                        seedSprite();
                        put32(kObject + 0x8cu, state);
                        put32(kObject + 0x9cu, 2u);
                        put32(kByIndex + 8u, 77u);
                    }, [&] {
                        invoke<&Game_DrawSpriteForIndex_C02321>(env, guest, kAddr_Game_DrawSpriteForIndex_C02321, 1u,
                                                                2u, which, sprite(), object());
                    }, state == 5u && which == 77, __LINE__);
                }
        }

        // ------------------------------------------------------------------------------------------------ C02202
        void clutCases211(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kImages = 0xb24u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kImages = 0xa1cu;
#else
            constexpr uint32_t kImages = 0x938u;
#endif
            int index = 0;
            for (const uint32_t parity : {0u, 1u, 2u, 0x80000001u})
            {
                const bool guest = (index++ & 1) == 0;
                const auto seed = [&] {
                    seedSprite();
                    put32(kData_Word_7f8d60, parity);
                    put32(kTexture + 0x28u, kSpare); // a CLUT buffer to attach to
                    put32(kObject + kImages, kUnit);
                    put32(kObject + kImages + 4u, kUnit + 0x400u);
                    for (uint32_t i = 0; i < 0x200u; ++i)
                        put32(kUnit + 4u * i, 0x01010101u * (i & 0x7fu));
                };
                same(env, seed, [&] {
                    invoke<&Game_DrawSpriteWithClutByFrame_C02202>(env, guest,
                                                                   kAddr_Game_DrawSpriteWithClutByFrame_C02202, 1u, 2u,
                                                                   3u, sprite(), object());
                }, [&] {
                    (void)AxlTexAttachClutImage(gptr<void>(kTexture),
                                                gptr<void>((parity & 1u) != 0u ? kUnit + 0x400u : kUnit));
                    (void)Axl_SetRasterTextureState_C04711(kTexture, 0);
                    paint();
                }, __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C02641
        void gaugeFullCases211(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kPanel = 0x52cu, kSelection = 0x514u, kShown = 0x364u, kEnabled = 0x1ecu, kMax = 0x1e4u;
            constexpr bool kExact = true; // state 1 wants now == max
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kPanel = 0x5dcu, kSelection = 0x5c4u, kShown = 0x3ecu, kEnabled = 0x22cu, kMax = 0x224u;
            constexpr bool kExact = false;
#else
            constexpr uint32_t kPanel = 0x53cu, kSelection = 0x524u, kShown = 0x3bcu, kEnabled = 0x220u, kMax = 0x218u;
            constexpr bool kExact = false;
#endif
            constexpr uint32_t kList = kSpare, kFirst = kUnit, kSecond = kUnit + 0x800u, kRecord = kSpare + 0x800u;
            struct Case
            {
                uint32_t state, answer, kind, chosen, shown, enabled;
                int32_t max, now;
            };
            const Case cases[] = {
                {0u, 2u, 0u, 0x28u, 1u, 1u, 10, 10}, {0u, 2u, 1u, 0x2cu, 1u, 1u, 10, 10},
                {0u, 2u, 2u, 0x2cu, 1u, 1u, 10, 10}, {0u, 2u, 3u, 0x28u, 1u, 1u, 10, 11},
                {0u, 2u, 1u, 0x2cu, 1u, 1u, 10, 9},  {0u, 2u, 1u, 0x2cu, 1u, 1u, -1, -2},
                {0u, 2u, 1u, 0x2cu, 0u, 1u, 10, 10}, {0u, 2u, 1u, 0x2cu, 1u, 0u, 10, 10},
                {0u, 3u, 1u, 0x2cu, 1u, 1u, 10, 10}, {0u, 2u, 1u, 0u, 1u, 1u, 10, 10},
                {1u, 0u, 0u, 0u, 1u, 1u, 10, 10},    {1u, 0u, 0u, 0u, 1u, 1u, 10, 11},
                {1u, 0u, 0u, 0u, 1u, 1u, 10, 9},     {2u, 2u, 1u, 0x2cu, 1u, 1u, 10, 10},
                {0xffffffffu, 2u, 1u, 0x2cu, 1u, 1u, 10, 10},
            };
            int index = 0;
            for (const Case &c : cases)
            {
                const bool guest = (index++ & 1) == 0;
                bool drawn = false;
                if (c.state == 0u)
                    drawn = c.answer == 2u && c.chosen != 0u && c.shown != 0u && c.enabled != 0u && c.now >= c.max;
                else if (c.state == 1u)
                    drawn = kExact ? c.now == c.max : c.now >= c.max;
                callback211(env, [&] {
                    seedSprite();
                    put32(kGame + kState, c.state);
                    put32(kGame + kPanel, kList + 0x100u);
                    put32(kList + 0x100u + 0x8cu, c.answer);
                    put32(kGame + kSelection, kList);
                    put32(kList + 8u, c.kind);
                    put32(kList + 0x28u, c.chosen == 0x28u ? kFirst : 0u);
                    put32(kList + 0x2cu, c.chosen == 0x2cu ? kSecond : 0u);
                    for (const uint32_t unit : {kFirst, kSecond})
                    {
                        put32(unit + kShown, c.shown);
                        put32(unit + kEnabled, c.enabled);
                        put32(unit + kMax, static_cast<uint32_t>(c.max));
                        put32(unit + kMax + 4u, static_cast<uint32_t>(c.now));
                    }
                    put32(kObject + 0x120u, kRecord);
                    put32(kRecord + kMax, static_cast<uint32_t>(c.max));
                    put32(kRecord + kMax + 4u, static_cast<uint32_t>(c.now));
                }, [&] {
                    invoke<&Game_DrawSpriteWhenGaugeFull_C02641>(env, guest, kAddr_Game_DrawSpriteWhenGaugeFull_C02641,
                                                                 1u, 2u, 3u, sprite(), object());
                }, drawn, __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C01019
        void movedCases211(Env &env)
        {
            const float nan = std::numeric_limits<float>::quiet_NaN();
#if GA2_DISC_IS(ZETTAI)
            struct Case
            {
                uint32_t n;
                float shift;
            };
            const Case cases[] = {{0u, 0.0f}, {3u, 120.0f}, {0xffffffffu, -40.0f}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedSprite();
                    put32(kSelf + 0x58u, c.n);
                };
                same(env, seed, [&] {
                    invoke<&Game_DrawMovedSprite_C01019>(env, true, kAddr_Game_DrawMovedSprite_C01019,
                                                         gptr<void>(kSelf), 1u, 2u, 3u, sprite());
                }, [&] {
                    putF(kSprite + 0x20u, 220.0f + c.shift);
                    putF(kSprite + 0x18u, 20.0f + c.shift);
                    paint();
                }, __LINE__);
            }
#elif GA2_DISC_IS(MUGEN_2)
            struct Case
            {
                uint32_t layout, n;
                float shift;
            };
            const Case cases[] = {{0u, 2u, 80.0f}, {1u, 2u, 68.0f}, {2u, 2u, 80.0f}, {1u, 0xffffffffu, -34.0f}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    seedSprite();
                    put32(kSelf + 0x48u, c.layout);
                    put32(kSelf + 0x5cu, c.n);
                };
                same(env, seed, [&] {
                    invoke<&Game_DrawMovedSprite_C01019>(env, true, kAddr_Game_DrawMovedSprite_C01019,
                                                         gptr<void>(kSelf), 1u, 2u, 3u, sprite());
                }, [&] {
                    putF(kSprite + 0x20u, 220.0f + c.shift);
                    putF(kSprite + 0x18u, 20.0f + c.shift);
                    paint();
                }, __LINE__);
            }
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTable = 0x307da0u, kPage = 0x68u, kCursor = 0x7cu, kPerPage = 5u, kX = 0x30u;
#else
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kTable = 0x2f9b20u;
#else
            constexpr uint32_t kTable = 0x2fae50u;
#endif
            constexpr uint32_t kPage = 0x80u, kCursor = 0x94u, kPerPage = 6u, kX = 0x40u;
#endif
            for (const uint32_t entry : {0u, 2u, 5u})
                for (const float dy : {7.0f, nan})
                {
                    const auto seed = [&] {
                        seedSprite();
                        put32(kSelf + kPage, 1u);
                        put32(kSelf + kCursor, 3u);
                        put32(kTable + 4u * (kPerPage + 3u), entry);
                        putF(kSelf + 8u + 8u * entry + kX, 3.0f);
                        putF(kSelf + 8u + 8u * entry + kX + 4u, dy);
                        put32(kSprite + 0x2cu, 0x3f000000u);
                    };
                    same(env, seed, [&] {
                        invoke<&Game_DrawMovedSprite_C01019>(env, true, kAddr_Game_DrawMovedSprite_C01019,
                                                             gptr<void>(kSelf), 1u, 2u, 3u, sprite());
                    }, [&] {
                        putF(kSprite + 0x20u, 220.0f + dy);
                        putF(kSprite + 0x1cu, 110.0f + 3.0f);
                        putF(kSprite + 0x18u, 20.0f + dy);
                        putF(kSprite + 0x14u, 10.0f + 3.0f);
#if GA2_DISC_IS(EIGOU_1)
                        put32(kSprite + 0x2cu, 0u);
#else
                        put32(kSprite + 0x2cu, entry == 5u ? 0x40490fdau : 0u);
#endif
                        paint();
                    }, __LINE__);
                }
#endif
            (void)nan;
        }
    }

    int runW211Callbacks()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        flagCases211(env);
        numberCases211(env);
        clutCases211(env);
        gaugeFullCases211(env);
        movedCases211(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW211Callbacks);
}
GA2_END_DISC_NS
