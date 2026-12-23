// t226: the model draws (C02496, C03203, C07008, C01398), the two sprite draws (C01478, C01221), the register list sprite
// (C02287) and the approach step (C02020). Each native is compared, over the whole arena below the stack, with the callees
// of its listing run by hand from the same seed; the values the listing computes are written out by hand.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t167.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t226.h"
#include "w_t157_support.h"
#include "w_t197_support.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w226d
    {
        using ::ga2::gptr;
        using namespace t197test;

        constexpr uint32_t kSelf = 0x00600000u, kHolder = 0x00601000u, kView = 0x00604000u, kViewTable = 0x00604800u,
                           kSet = 0x00606000u, kClump = 0x00607000u, kRoot = 0x00607100u, kHeader = 0x00607300u,
                           kList = 0x00608000u, kFrames = 0x00609000u, kObjects = 0x0060a000u, kAtomics = 0x0060b000u,
                           kRender = 0x0060c000u, kCameras = 0x0060d000u, kCameraTable = 0x0060d100u, kCamera = 0x0060e000u,
                           kParam = 0x0060f000u, kPlugIn = 0x0060f100u, kMarks = 0x00610000u;
        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20, kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf0 = 0x00c00000u, kBuf1 = 0x00c20000u;
        using Calls = std::vector<std::pair<unsigned, uint64_t>>;

        Calls calls()
        {
            Calls out;
            for (const Seen &s : stubs().seen)
                out.emplace_back(s.stub, s.a0);
            return out;
        }

        void openDraw()
        {
            std::memset(mem(kBlk20), 0, 0x70u);
            put32(kBlk20 + 0x10u, kBuf0);
            put32(kBlk20 + 0x20u, kBuf1);
            put32(kBlk20 + 0x44u, 0x1234u);
            put32(kBlk80 + 4u, kBuf0);
            put32(kBlk80 + 8u, kBuf0);
            put32(kBlk80 + 0xcu, kBuf0 + 0x10u);
            put32(kData_AccumCounter_2cf958, 0u);
            std::memset(mem(kData_AccumTable_2cf940), 0, 24u);
        }

        // A model set of three atomics. Atomic i's +0x10 record holds marks[i] at +4.
        void seedSet(int32_t atomicCount, const uint32_t (&marks)[3])
        {
            t157test::seedStdio();
            openDraw();
            put32(kSet, kClump);
            put32(kSet + 4u, kHeader);
            put32(kSet + 8u, kList);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                putF(kSet + 0x10u + 4u * i, i % 5u == 0u ? 2.0f : 0.0f);
                putF(kRoot + 0x30u + 4u * i, static_cast<float>(i + 1u));
            }
            put32(kClump + 0xcu, kRoot);
            put32(kClump + 0x1cu, static_cast<uint32_t>(atomicCount));
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t node = kList + 0x20u * i, atomic = kAtomics + 0x20u * i;
                put32(node, atomic);
                put32(node + 4u, kFrames + 0x100u * i);
                put32(node + 0x18u, i < 2u ? node + 0x20u : 0u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRender);
                put32(atomic + 0x10u, kMarks + 0x20u * i);
                put32(kMarks + 0x20u * i + 4u, marks[i]);
            }
            put32(kRender, 0x11u);
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(2));
            put32(kData_Obj_C04725, kRender);
            put32(kData_Obj_C04725 + 0x4cu, 1u);
            put32(kData_Ptr_RenderParam_t226, kParam);
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(kParam + i, 0x51000000u + i);
            put16(kData_Param_7fba60_t171, 4u);
            put32(kData_PlugInTable_t159, 0u);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kPlugIn);
            put32(kData_PlugInTable_t159 + 0x4cu, 1u);
            put32(kPlugIn, 1u);
            put32(kPlugIn + 0x18u, stubAddress(3));
        }

        unsigned count(const Calls &c, unsigned stub)
        {
            unsigned n = 0;
            for (const auto &p : c)
                n += p.first == stub ? 1u : 0u;
            return n;
        }

        // the three state words every draw sets before its atomics, and the atomics with the alpha presets given
        void modelStates()
        {
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kSet + 0x10u));
        }
        void modelAtomics(int32_t atomicCount, const std::vector<int> &presets)
        {
            for (int32_t i = 0; i < atomicCount; ++i)
            {
                if (!presets.empty())
                    (void)Gs_SetAlphaPreset(0u, static_cast<uint32_t>(presets[static_cast<size_t>(i)]));
                (void)AxlAtomicRender(uint64_t{kAtomics + 0x20u * static_cast<uint32_t>(i)});
            }
        }

#if GA2_FAMILY_IS(A)
        constexpr uint32_t kShown = 0x448u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kShown = 0x450u;
#else
        constexpr uint32_t kShown = 0x4f0u;
#endif

        // C02496
        void markedCases()
        {
            struct Case
            {
                uint32_t shown;
                int32_t atomics;
                uint32_t marks[3];
                std::vector<int> presets;
            };
            const Case cases[] = {{2u, 3, {20000u, 19999u, 20000u}, {1, 0, 1}},
                                  {0x80000000u, 3, {0u, 20000u, 20001u}, {0, 1, 0}},
                                  {1u, 1, {20000u, 0u, 0u}, {1}},
                                  {1u, 0, {20000u, 0u, 0u}, {}},
                                  {1u, -2, {20000u, 0u, 0u}, {}},
                                  {0u, 3, {20000u, 0u, 0u}, {}}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const auto seed = [&] {
                        seedSet(c.atomics, c.marks);
                        put32(kData_Ptr_GameObject_t226, kHolder);
                        put32(kHolder + kShown, c.shown);
                        put32(kSelf + 0x64u, kSet);
                    };
                    uint64_t result = 0;
                    bool preserved = false;
                    Calls got, want;
                    same(
                        env, seed,
                        [&] {
                            env.ctx.f[20] = floatOf(0x3f000000u + 20u);
                            result = invoke<&Game_DrawMarkedModelAtomics_C02496>(
                                env, guest, kAddr_Game_DrawMarkedModelAtomics_C02496, gptr<void>(kSelf));
                            preserved = env.preserved();
                            got = calls();
                        },
                        [&] {
                            if (c.shown != 0u)
                            {
                                (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                                AxlPlgSetPlugInID(1u);
                                modelStates();
                                modelAtomics(c.atomics, c.presets);
                                (void)Gs_SetAlphaPreset(0u, 0u);
                                (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                            }
                            want = calls();
                        },
                        __LINE__);
                    GA2T_CHECK(result == 1u && preserved);
                    GA2T_CHECK(got == want);
                    GA2T_CHECK(count(got, 2u) == (c.shown != 0u && c.atomics > 0 ? static_cast<unsigned>(c.atomics) : 0u));
                }
        }

#if !GA2_FAMILY_IS(A)
        // C03203: the render stub changes the register block, which the saved copy must undo
        void restoringCases()
        {
            static uint32_t block;
            for (const int32_t atomics : {3, 1, 0, -1})
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const uint32_t marks[3] = {20000u, 0u, 0u};
                    const auto seed = [&] {
                        seedSet(atomics, marks);
                        put32(kSelf + 0x64u, kSet);
                        fresh(env);
                        block = Axl_AddrOf_7f8e10().addr;
                        fresh(env);
                        for (uint32_t i = 0; i < 0xc0u; i += 4u)
                            put32(block + i, 0x61000000u + i);
                        stubs().effect = [](unsigned stub, R5900Context *) {
                            if (stub == 2u)
                                for (uint32_t i = 0; i < 0xc0u; i += 4u)
                                    put32(block + i, 0x77000000u + i);
                        };
                    };
                    uint64_t result = 0;
                    bool preserved = false;
                    Calls got, want;
                    same(
                        env, seed,
                        [&] {
                            result = invoke<&Game_DrawModelAtomicsRestoring_C03203>(
                                env, guest, kAddr_Game_DrawModelAtomicsRestoring_C03203, gptr<void>(kSelf));
                            preserved = env.preserved();
                            got = calls();
                        },
                        [&] {
                            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                            (void)Gs_SetAlphaPreset(0u, 1u);
                            AxlPlgSetPlugInID(1u);
                            modelStates();
                            std::memcpy(mem(kScratch), mem(block), 0xc0u);
                            modelAtomics(atomics, {});
                            Gs_LoadRegisterBlock(gptr<void>(kScratch));
                            (void)Gs_SetAlphaPreset(0u, 0u);
                            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                            want = calls();
                        },
                        __LINE__);
                    GA2T_CHECK(result == 1u && preserved);
                    GA2T_CHECK(got == want);
                }
        }
#endif

#if GA2_FAMILY_IS(A)
        // C07008
        void testOffCases()
        {
            struct Case
            {
                uint32_t shown, unit, current;
                uint32_t testEnable;
            };
            const Case cases[] = {{2u, 9u, 9u, 0u}, {2u, 9u, 8u, 1u}, {1u, 9u, 9u, 1u}, {3u, 9u, 9u, 1u}, {0u, 9u, 9u, 1u}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const uint32_t marks[3] = {20000u, 0u, 20000u};
                    const auto seed = [&] {
                        seedSet(3, marks);
                        put32(kData_Ptr_GameObject_t226, kHolder);
                        put32(kHolder + 0x448u, c.shown);
                        put32(kHolder + 0x544u, c.current);
                        put32(kSelf + 0x84u, c.unit);
                        put32(kSelf + 0x64u, kSet);
                    };
                    uint64_t result = 0;
                    bool preserved = false;
                    Calls got, want;
                    same(
                        env, seed,
                        [&] {
                            result = invoke<&Game_DrawModelAtomics_C07008>(env, guest, kAddr_Game_DrawModelAtomics_C07008,
                                                                           gptr<void>(kSelf));
                            preserved = env.preserved();
                            got = calls();
                        },
                        [&] {
                            if (c.shown != 0u)
                            {
                                (void)Gs_SetZStateContext(0u, c.testEnable, 2u, 0u);
                                (void)Gs_SetAlphaPreset(0u, 1u);
                                AxlPlgSetPlugInID(1u);
                                modelStates();
                                modelAtomics(3, {});
                                (void)Gs_SetAlphaPreset(0u, 0u);
                                (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                            }
                            want = calls();
                        },
                        __LINE__);
                    GA2T_CHECK(result == 1u && preserved);
                    GA2T_CHECK(got == want);
                    GA2T_CHECK(count(got, 2u) == (c.shown != 0u ? 3u : 0u));
                }
        }
#endif

        // C01398
        void effectTestCases()
        {
            struct Case
            {
                bool set;
                int32_t atomics;
                uint32_t marks[3];
                std::vector<int> presets;
            };
            const Case cases[] = {{true, 3, {20000u, 19999u, 20000u}, {1, 0, 1}},
                                  {true, 2, {0u, 20000u, 0u}, {0, 1}},
                                  {true, 0, {0u, 0u, 0u}, {}},
                                  {true, -1, {0u, 0u, 0u}, {}},
                                  {false, 3, {20000u, 0u, 0u}, {}}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const auto seed = [&] {
                        seedSet(c.atomics, c.marks);
                        put32(kSelf + 0x38u, c.set ? kSet : 0u);
                        put32(kSelf + 0x48u, kView);
                        std::memset(mem(kView), 0, 0x100u);
                        putF(kView + 8u, 7.0f);
                        put32(kView + 0xc8u, kViewTable);
                        put16(kViewTable + 0x18u, static_cast<uint16_t>(-16));
                        put32(kViewTable + 0x1cu, stubAddress(0));
                    };
                    bool preserved = false;
                    Calls got, want;
                    same(
                        env, seed,
                        [&] {
                            (void)invoke<&CScene_3DEffectTest_vfn_3>(env, guest, kAddr_CScene_3DEffectTest_vfn_3,
                                                                     gptr<void>(kSelf));
                            preserved = env.preserved();
                            got = calls();
                            GA2T_CHECK(getF(kView + 8u) == (c.set ? -500.0f : 7.0f));
                        },
                        [&] {
                            if (c.set)
                            {
                                putF(kView + 8u, -500.0f);
                                Common_ApplyViewObject_C00448(gptr<void>(kView));
                                (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
                                AxlPlgSetPlugInID(1u);
                                (void)Gs_SetZState(6u, 1u);
                                (void)Gs_SetZState(5u, 0u);
                                (void)Gs_SetZState(4u, 1u);
                                (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
                                Axl_SetFlag(4);
                                (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kSet + 0x10u));
                                modelAtomics(c.atomics, c.presets);
                                (void)Gs_SetAlphaPreset(0u, 0u);
                                (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                            }
                            want = calls();
                        },
                        __LINE__);
                    GA2T_CHECK(preserved);
                    GA2T_CHECK(got == want);
                    GA2T_CHECK(count(got, 0u) == (c.set ? 1u : 0u));
                    if (c.set && !got.empty())
                        GA2T_CHECK(got[0].first == 0u && got[0].second == kView - 16u);
                }
        }

        constexpr uint32_t kSprite = 0x00620000u, kTexture = 0x00621000u, kClock = 0x00622000u;

#if !GA2_FAMILY_IS(A)
        // C01478: alpha = 64 * t / 0.75 + 0x40, t mirrored above 0.75
        void fadingCases()
        {
            struct Case
            {
                float time;
                int alpha; // -1: nothing drawn
            };
            const Case cases[] = {{0.375f, 0x60}, {1.125f, 0x60}, {0.75f, 0x80}, {0.1875f, 0x50}, {1.3125f, 0x50},
                                  {0.0f, -1},     {-0.375f, -1},  {1.5f, -1},    {2.0f, -1}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const auto seed = [&] {
                        t157test::seedStdio();
                        openPacket();
                        std::memset(mem(kSprite), 0, 0x100u);
                        putF(kSprite + 0x14u, 10.0f);
                        putF(kSprite + 0x18u, 20.0f);
                        putF(kSprite + 0x1cu, 110.0f);
                        putF(kSprite + 0x20u, 220.0f);
                        put32(kSprite + 0x10u, 0x11334455u);
                        putF(kClock, c.time);
                    };
                    bool preserved = false;
                    same(
                        env, seed,
                        [&] {
                            (void)invoke<&Game_DrawFadingSprite_C01478>(env, guest, kAddr_Game_DrawFadingSprite_C01478, 0x11u,
                                                                        0x22u, 0x33u, gptr<void>(kSprite),
                                                                        gptr<float>(kClock));
                            preserved = env.preserved();
                            GA2T_CHECK(*mem(kSprite + 0x13u) == (c.alpha < 0 ? 0x11u : static_cast<unsigned>(c.alpha)));
                        },
                        [&] {
                            if (c.alpha < 0)
                                return;
                            *mem(kSprite + 0x13u) = static_cast<uint8_t>(c.alpha);
                            Common_DrawSpriteObject_C00527(gptr<void>(kSprite));
                        },
                        __LINE__);
                    GA2T_CHECK(preserved);
                }
        }
#endif

        // C01221
        void textureAtCases()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kTextureAt = 0x34u;
#else
            constexpr uint32_t kTextureAt = 0x4cu;
#endif
            for (const uint64_t flipped : {uint64_t{0}, uint64_t{1}, uint64_t{1} << 32u})
                for (const uint32_t width : {64u, 0xffffu})
                    for (const bool guest : {false, true})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        const auto seed = [&] {
                            t157test::seedStdio();
                            openPacket();
                            seedTexture(kTexture, width, 48u);
                            put32(kSelf + 0x34u, 0u);
                            put32(kSelf + 0x4cu, 0u);
                            put32(kSelf + kTextureAt, kTexture);
                        };
                        bool preserved = false;
                        same(
                            env, seed,
                            [&] {
                                (void)invoke<&Game_DrawTextureAt_C01221>(env, guest, kAddr_Game_DrawTextureAt_C01221,
                                                                         gptr<void>(kSelf), flipped, 3.0f, 5.0f, 0.75f);
                                preserved = env.preserved();
                            },
                            [&] {
                                (void)Gs_SetAlphaPreset(0u, 0u);
                                (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexture}, 0);
                                const float w = static_cast<float>(width);
                                const float top = flipped != 0u ? 48.0f : 0.0f, bottom = flipped != 0u ? 0.0f : 48.0f;
                                put32(kStack - 0x40u, floatBitsOf(0.75f));
                                set(env.ctx, 29u, kStack - 0x40u);
                                Common_DrawTexturedSprite_C00198(1u, 3.0f, 5.0f, 3.0f + w, 53.0f, 0.0f, top, w, bottom, 0.75f);
                                set(env.ctx, 29u, kStack);
                            },
                            __LINE__);
                        GA2T_CHECK(preserved && packetUsed());
                    }
        }

        // C02287
        void registerSpriteCases()
        {
            struct Case
            {
                uint64_t translucent;
                uint32_t z;
                uint64_t primitive;
            };
            const Case cases[] = {{0u, 0x12345678u, 0x196u}, {1u, 0u, 0x1d6u}, {uint64_t{1} << 40u, 0xffffffffu, 0x1d6u}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const uint64_t depth = static_cast<uint64_t>(c.z) << 32u;
                    // x0 1.5, y0 2.25, x1 3, y1 4.5, u0 5, v0 6.5, u1 -0.5, v1 8, alpha 0.75: sixteenths by hand
                    const uint64_t want[12] = {c.primitive,
                                               0u,
                                               0x3f80000060808080ull,
                                               1u,
                                               0x00680050ull,
                                               3u,
                                               0x00240018ull | depth,
                                               5u,
                                               0xfffffffffffffff8ull | (0x80ull << 16u),
                                               3u,
                                               0x00480030ull | depth,
                                               5u};
                    const auto seed = [&] {
                        t157test::seedStdio();
                        openPacket();
                    };
                    bool preserved = false;
                    same(
                        env, seed,
                        [&] {
                            if (guest)
                                put32(kStack, floatBitsOf(0.75f));
                            (void)invoke<&Game_DrawSpriteRegisters_C02287>(env, guest, kAddr_Game_DrawSpriteRegisters_C02287,
                                                                           c.translucent, c.z, 1.5f, 2.25f, 3.0f, 4.5f, 5.0f,
                                                                           6.5f, -0.5f, 8.0f, 0.75f);
                            // invoke() passes all nine floats in f12..f20; f20 is the harness's write, not the native's
                            if (guest)
                                env.ctx.f[20] = floatOf(0x3f000000u + 20u);
                            preserved = env.preserved();
                            for (uint32_t i = 0; i < 12u; ++i)
                                GA2T_CHECK(::t115test::get64(kStack - 0x80u + 8u * i) == want[i]);
                        },
                        [&] {
                            std::memcpy(mem(kScratch), want, sizeof want);
                            Gs_WriteRegisterList(gptr<void>(kScratch), 6);
                        },
                        __LINE__);
                    GA2T_CHECK(preserved);
                }
        }

        // C02020
        void approachCases()
        {
            constexpr uint32_t kPart = 0x00630000u, kModelObject = 0x00631000u, kVtable = 0x00632000u, kModelClump = 0x00633000u,
                               kParts = 0x00634000u, kState = 0x00635000u;
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kModel = 0x764u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kModel = 0x684u;
#else
            constexpr uint32_t kModel = 0x624u;
#endif
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kSpeed = 0x20cu, kHighest = 0x214u;
#elif GA2_FAMILY_IS(B)
            constexpr uint32_t kSpeed = 0x248u, kHighest = 0x250u;
#else
            constexpr uint32_t kSpeed = 0x254u, kHighest = 0x25cu;
#endif
            struct Case
            {
                float x;     // the point is (x, 4, 0) from the position (0, 0, 0)
                float speed, highest, wantCruise, wantHighest;
            };
            // distance 5 against the arrival distance 5 (not nearer) and 5.5 (nearer); both floors and both products
            const Case cases[] = {{3.0f, 100.0f, 200.0f, 50.0f, 100.0f},
                                  {3.0f, 1.0f, 2.0f, 3.0f, 7.0f},
                                  {2.0f, 100.0f, 200.0f, 0.0f, 0.0f}};
            for (const Case &c : cases)
                for (const bool guest : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const bool near = c.x == 2.0f;
                    const auto seed = [&] {
                        t157test::seedStdio();
                        std::memset(mem(kSelf), 0, 0x300u);
                        put32(kSelf + 0x54u, kPart);
                        put32(kSelf + 0x58u, kState);
                        put32(kState + 0xd0u, 0x99u);
                        put32(kSelf + 0x48u, 0x55u);
                        putF(kSelf + 0xf4u, 2.0f);
                        putF(kSelf + 0xc0u, 1.0f);
                        putF(kSelf + 0xd4u, 1.0f);
                        putF(kSelf + 0xe8u, 1.0f);
                        put32(kPart + kModel, kModelObject);
                        // the steering reads its numbers from the same object the model hangs from
                        put32(kPart + kSpeed, floatBitsOf(c.speed));
                        put32(kPart + kHighest, floatBitsOf(c.highest));
                        vtableSlot(kModelObject, kVtable, 0xa8u, -4, stubAddress(0));
                        put32(kModelClump + 4u, kParts);
                        put32(kModelClump + 8u, 1u);
                        put32(kParts + 4u, 9u);
                        put32(kData_UserFrameId_t167, 9u);
                        stubs().results[0] = {kModelClump, kModelClump};
                        putF(kParts + 0x70u + 0x30u, c.x);
                        putF(kParts + 0x70u + 0x34u, 4.0f);
                        putF(kParts + 0x70u + 0x3cu, 9.0f);
                        putF(kData_Float_ApproachArrive_t226, near ? 4.5f : 5.0f);
                        putF(kData_Float_ApproachSpeedScale_t226, 0.5f);
                        putF(kData_Float_ApproachSpeedFloor_t226, 3.0f);
                        putF(kData_Float_ApproachHighScale_t226, 0.5f);
                        putF(kData_Float_ApproachHighFloor_t226, 7.0f);
                        putF(kData_Float_ApproachRate_t226, 0.25f);
                        putF(kData_Float_ApproachBrake_t226, 11.0f);
                        putF(kData_Float_ApproachTurn_t226, 0.5f);
                        putF(kData_Float_ApproachLowest_t226, 1.25f);
                    };
                    bool preserved = false;
                    same(
                        env, seed,
                        [&] {
                            (void)invoke<&Game_ApproachTargetPoint_C02020>(env, guest, kAddr_Game_ApproachTargetPoint_C02020,
                                                                           gptr<void>(kSelf), 0.125f);
                            preserved = env.preserved();
                            GA2T_CHECK(getF(kSelf + 0xbcu) == 9.0f);
                            if (near)
                                GA2T_CHECK(get32(kSelf + 0x48u) == 1u && get32(kState + 0xd0u) == 0u);
                        },
                        [&] {
                            (void)Game_GetUserIdFramePart_C02040(gptr<void>(kSelf));
                            std::memcpy(mem(kSelf + 0xb0u), mem(kParts + 0xa0u), 16u);
                            if (near)
                            {
                                put32(kSelf + 0x48u, 1u);
                                put32(kState + 0xd0u, 0u);
                                return;
                            }
                            // distance 5: rate = cruise * (5 * 0.25) * 2
                            Game_SteerToPoint_C02036(gptr<void>(kSelf), gptr<float>(kSelf + 0xb0u), 0.125f, 1.25f, c.wantHighest,
                                                     c.wantCruise * 1.25f * 2.0f, 11.0f, 11.0f, 0.5f);
                            Game_TurnBasisTowards_C02038(gptr<void>(kSelf), gptr<float>(kSelf + 0xc0u), 0.125f,
                                                         floatOf(floatBitsOf(0.5f)) * floatOf(0x3f999999u));
                        },
                        __LINE__);
                    GA2T_CHECK(preserved);
                }
        }
    }

    int runW226Draws()
    {
        const int before = ga2test::counters().failures;
        t197test::EnvGuard guard;
        w226d::markedCases();
#if GA2_FAMILY_IS(A)
        w226d::testOffCases();
#else
        w226d::restoringCases();
        w226d::fadingCases();
#endif
        w226d::effectTestCases();
        w226d::textureAtCases();
        w226d::registerSpriteCases();
        w226d::approachCases();
        return ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW226Draws);
}
GA2_END_DISC_NS
