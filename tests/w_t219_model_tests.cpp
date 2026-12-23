// t219: the model draws (C07086, C07172, C03058, C03151), the team colour bar C02231, eigou-1's aim line C02519 and the
// later discs' placed effect tasks C02398 and C03100. Each native is compared (all guest memory below the stacks) with a
// model that writes the members the listing stores and calls its callees with the listing's arguments; the matrices and
// members are checked again by value, and the render calls by the atomic they get. Positions and matrices are powers of
// two, so that the products with a thousandth are exact. Offsets and words come from the listing of the disc under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t219.h"
#include "w_t219_render_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t219test;

    namespace
    {
        constexpr uint32_t kSelfM = 0x00600000u, kModelM = 0x00601000u, kHeaderM = 0x00601100u, kClumpM = 0x00601200u,
                           kRootM = 0x00601300u, kNodesM = 0x00601400u, kAtomicsM = 0x00601500u,
                           kRecordsM = 0x00601600u, kChunksM = 0x00601700u, kModeM = 0x00602000u,
                           kSourceM = 0x00603000u, kMoverM = 0x00604000u, kParamM = 0x00605000u,
                           kTexturesM = 0x00605100u, kKindM = 0x00606000u, kPointM = 0x00606800u,
                           kHandlesM = 0x00940000u, kSlotsM = 0x00941000u, kGensM = 0x00942000u,
                           kObjectM = 0x00943000u, kNodeM = 0x00944000u, kVtableM = 0x00945000u;

        // zettai lui/ori 0x3A83126E (e.g. 1b58fc), the same on every disc
        inline float thousandth() { return floatOf(0x3a83126eu); }

        void renderer219(Env &env)
        {
            seedRenderer219();
            GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
            put32(kData_Word_DrawParam_t201, kParamM);
        }

        float getAt(uint32_t matrix, uint32_t row, uint32_t column) { return getF(matrix + 0x10u * row + 4u * column); }
        void setMatrix(uint32_t at, const float (&m)[16])
        {
            for (uint32_t i = 0; i < 16u; ++i)
                putF(at + 4u * i, m[i]);
        }
        bool isMatrix(uint32_t at, const float (&m)[16])
        {
            bool good = true;
            for (uint32_t i = 0; i < 16u; ++i)
                good = good && get32(at + 4u * i) == floatBitsOf(m[i]);
            return good;
        }
        // powers of two, all different rows
        const float kPlacement[16]{2.0f, 4.0f,  8.0f,   0.0f, 16.0f, 0.5f,   32.0f,  0.0f,
                                   0.25f, 64.0f, 128.0f, 0.0f, 256.0f, 512.0f, 1024.0f, 1.0f};

        // A model of `materials` material records and `atomics` atomics, its clump of one identity node.
        void seedModel(uint32_t headerFlags, uint32_t materials, uint32_t atomics)
        {
            for (uint32_t o = 0; o < 0x100u; o += 4u)
            {
                put32(kModelM + o, 0u);
                put32(kHeaderM + o, 0u);
                put32(kClumpM + o, 0u);
                put32(kRootM + o, 0u);
            }
            put32(kModelM, kClumpM);
            put32(kModelM + 4u, kHeaderM);
            put32(kModelM + 8u, kNodesM);
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kModelM + 0x10u + 4u * i, 3.0f + static_cast<float>(i));
            put32(kHeaderM, headerFlags);
            putF(kHeaderM + 4u, 1.0f);
            putHalf(kHeaderM + 8u, 0u);
            putHalf(kHeaderM + 0xau, materials);
            put32(kHeaderM + 0x1cu, kChunksM);
            // the animation chunks: an empty first one, then the duration (600 frames) as the second's payload
            std::memset(mem(kChunksM), 0, 0x40u);
            putHalf(kChunksM + 0x20u, 600u);
            put32(kClumpM + 0xcu, kRootM);
            put32(kClumpM + 0x1cu, atomics);
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kRootM + 0x30u + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
            for (uint32_t k = 0; k < 4u; ++k)
            {
                const uint32_t node = kNodesM + 0x20u * k, atomic = kAtomicsM + 0x20u * k;
                put32(node, atomic);
                put32(node + 0x10u, kRecordsM + 0x10u * k);
                put32(node + 0x18u, k + 1u < 4u ? node + 0x20u : 0u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kPlug219);
            }
        }

        // ---------------------------------------------------------------- C07086 C07172 (family A), C03058 C03151
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModeAt = 0x4f0u, kSourceAt = 0x190u, kMatricesAt = 0x870u; // 1d45d0, 1d46e0, 1d4664
#elif !GA2_FAMILY_IS(A)
        constexpr uint32_t kModeAt = 0x450u, kSourceAt = 0x190u, kMatricesAt = 0x780u; // mugen-1 1ccf50, 1cd060, 1ccfe4
#else
        constexpr uint32_t kModeAt = 0x448u, kSourceAt = 0x180u, kMatricesAt = 0x710u; // zettai 1653e0, 1b59c8, 1b594c
#endif

        void seedDraw(uint32_t kept, uint32_t mode)
        {
            std::memset(mem(kSelfM), 0, 0x200u);
            put32(kData_Word_ModeObject_t219, kModeM);
            // decoys at the other families' mode offsets
            put32(kModeM + 0x448u, mode + 1u);
            put32(kModeM + 0x450u, mode + 2u);
            put32(kModeM + 0x4f0u, mode + 3u);
            put32(kModeM + kModeAt, mode);
            for (uint32_t o = 0; o < 0x900u; o += 4u)
                putF(kSourceM + o, static_cast<float>(o + 4u) * 0.0625f);
            putF(kSourceM + kSourceAt, 1024.0f);
            putF(kSourceM + kSourceAt + 4u, 2048.0f);
            putF(kSourceM + kSourceAt + 8u, 4096.0f);
            setMatrix(kSourceM + kMatricesAt, kPlacement);
            put32(kSelfM + 0x64u, kModelM);
            put32(kSelfM + 0x68u, kSourceM);
            put32(kSelfM + 0x78u, kept);
        }

        template <auto Fn>
        void modelDraw(Env &env, uint32_t entry, uint32_t u, uint32_t v, uint32_t w)
        {
            struct Case
            {
                uint32_t kept, mode;
            };
            for (const Case c : {Case{5u, 0u}, Case{5u, 1u}, Case{1u, 1u}, Case{0u, 0u}})
            {
                const auto seed = [&] {
                    renderer219(env);
                    seedModel(0u, 3u, 2u);
                    seedDraw(c.kept, c.mode);
                };
                uint64_t got = 0u;
                Calls219 native, model;
                same(
                    env, seed,
                    [&] {
                        got = invoke<Fn>(env, true, entry, gptr<void>(kSelfM));
                        native = calls219();
                        GA2T_CHECK(env.preserved());
                        // zettai 1b5878 / mugen-1 1ccf20: the frame of 0x20 keeps ra at +0x18 / +0x10
                        GA2T_CHECK(::t115test::get64(kStack - 0x20u + (GA2_FAMILY_IS(A) ? 0x18u : 0x10u)) == kReturn);
                        const float s = thousandth();
                        if (c.kept == c.mode)
                        {
                            for (uint32_t i = 0; i < 16u; ++i)
                                GA2T_CHECK(getF(kModelM + 0x10u + 4u * i) == 3.0f + static_cast<float>(i));
                            GA2T_CHECK(get32(kSelfM + 0x78u) == c.kept);
                        }
                        else if (c.mode == 0u)
                        {
                            const float scaled[16]{s, 0.0f, 0.0f, 0.0f, 0.0f,      s,    0.0f,      0.0f,
                                                   0.0f, 0.0f, s, 0.0f, 1024.0f * s, 0.0f, 4096.0f * s, 1.0f};
                            GA2T_CHECK(isMatrix(kModelM + 0x10u, scaled));
                        }
                        else
                        {
                            float placed[16];
                            std::memcpy(placed, kPlacement, sizeof placed);
                            placed[12] = 1024.0f;
                            placed[13] = 2048.0f;
                            placed[14] = 4096.0f;
                            GA2T_CHECK(isMatrix(kModelM + 0x10u, placed));
                        }
                        if (c.kept != c.mode)
                            GA2T_CHECK(get32(kSelfM + 0x60u + 0x18u) == c.mode);
                        for (uint32_t k = 0; k < 4u; ++k)
                        {
                            const uint32_t record = kRecordsM + 0x10u * k;
                            GA2T_CHECK(get32(record) == (k < 3u ? u : 0u));
                            GA2T_CHECK(get32(record + 4u) == (k < 3u ? v : 0u));
                            GA2T_CHECK(get32(record + 8u) == (k < 3u ? w : 0u));
                        }
                        GA2T_CHECK(callsOf219(1u) == (std::vector<uint32_t>{kAtomicsM, kAtomicsM + 0x20u}));
                        GA2T_CHECK(callsOf219(0u).size() == 1u && packetUsed());
                    },
                    [&] {
                        const float s = thousandth();
                        if (c.kept != c.mode)
                        {
                            const uint32_t matrix = kModelM + 0x10u;
                            if (c.mode == 0u)
                            {
                                const float scaled[16]{s, 0.0f, 0.0f, 0.0f, 0.0f,      s,    0.0f,      0.0f,
                                                       0.0f, 0.0f, s, 0.0f, 1024.0f * s, 0.0f, 4096.0f * s, 1.0f};
                                setMatrix(matrix, scaled);
                            }
                            else
                            {
                                setMatrix(matrix, kPlacement);
                                putF(kModelM + 0x40u, 1024.0f);
                                putF(kModelM + 0x44u, 2048.0f);
                                putF(kModelM + 0x48u, 4096.0f);
                            }
                            put32(kSelfM + 0x60u + 0x18u, c.mode);
                        }
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            put32(kRecordsM + 0x10u * k + 8u, w);
                            put32(kRecordsM + 0x10u * k, u);
                            put32(kRecordsM + 0x10u * k + 4u, v);
                        }
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                        (void)Gs_SetAlphaPreset(0u, 1u);
                        AxlPlgSetPlugInID(1u);
                        (void)Gs_SetZState(6u, 0u);
                        (void)Gs_SetZState(5u, 0u);
                        (void)Gs_SetZState(4u, 1u);
                        Axl_SetFlag(4);
                        (void)EffectModelClumpUpdateFrame(kClumpM, gptr<float>(kModelM + 0x10u));
                        (void)AxlAtomicRender(kAtomicsM);
                        (void)AxlAtomicRender(kAtomicsM + 0x20u);
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                        model = calls219();
                    },
                    __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(got) == 1u);
                GA2T_CHECK(native == model);
            }
            // without a model: nothing but the 1
            uint64_t got = 0u;
            same(
                env,
                [&] {
                    renderer219(env);
                    seedModel(0u, 3u, 2u);
                    seedDraw(5u, 0u);
                    put32(kSelfM + 0x64u, 0u);
                },
                [&] { got = invoke<Fn>(env, true, entry, gptr<void>(kSelfM)); }, [] {}, __LINE__);
            GA2T_CHECK(static_cast<uint32_t>(got) == 1u && env.preserved() && stubs().seen.empty());
        }

        void modelDraws()
        {
            Env env;
            GA2T_CHECK(env.ok);
#if GA2_FAMILY_IS(A)
            // zettai 1b5a5c.. and the unit task 1c8840's words
            modelDraw<&Game_DrawOwnerEffectModel_C07086>(env, kAddr_Game_DrawOwnerEffectModel_C07086, 0x3ed80000u,
                                                         0x3f400000u, 0x3f4a0000u);
            modelDraw<&Game_DrawUnitModel_C07172>(env, kAddr_Game_DrawUnitModel_C07172, 0x3ed20000u, 0x3f7e0000u,
                                                  0x3ed80000u);
#else
            // mugen-1 1cd0f4..1cd10c (C03058) and 1dca80's words (C03151)
            modelDraw<&Game_DrawUnitModel_C03058>(env, kAddr_Game_DrawUnitModel_C03058, 0x3ed20000u, 0x3f7e0000u,
                                                  0x3ed80000u);
            modelDraw<&Game_DrawBusyEffectModel_C03151>(env, kAddr_Game_DrawBusyEffectModel_C03151, 0x3ed80000u,
                                                        0x3f400000u, 0x3f4a0000u);
#endif
        }

        // ---------------------------------------------------------------- C02231
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kKindAt = 0x170u, kListAt = 0x6f8u, kTextureAt = 0x6cu; // 1984cc, 198564, 19856c
#elif !GA2_FAMILY_IS(A)
        constexpr uint32_t kKindAt = 0x170u, kListAt = 0x634u, kTextureAt = 0x6cu; // mugen-1 192e3c, 192ed4, 192edc
#else
        constexpr uint32_t kKindAt = 0x16cu, kListAt = 0x584u, kTextureAt = 0x8u; // zettai 186108, 186194, 18619c
#endif
        constexpr uint32_t kBarTexture = 0x00607000u;

        struct Colour
        {
            uint32_t r, g, b;
        };
        // the jump table's blocks: zettai 186138 .. 186180; the later discs add the sixth and default to the first
        Colour colourOf(uint32_t kind)
        {
            switch (kind)
            {
            case 1u: return {0x80u, 0x4fu, 0x2bu};
            case 2u: return {0x3du, 0x75u, 0x4bu};
            case 3u: return {0x36u, 0x60u, 0x65u};
            case 4u: return {0x24u, 0x3bu, 0x80u};
            case 5u: return {0x76u, 0x3fu, 0x4du};
#if !GA2_FAMILY_IS(A)
            case 6u: return {0x7bu, 0x59u, 0x7bu};
            default: return {0x80u, 0x4fu, 0x2bu};
#else
            default: return {0u, 0u, 0u};
#endif
            }
        }

        void colourBars()
        {
            Env env;
            GA2T_CHECK(env.ok);
            struct Case
            {
                uint32_t kind;
                float width, narrow;
            };
            const Case cases[] = {{1u, 8.0f, 4.0f},  {2u, 8.0f, 4.0f},  {3u, 8.0f, 4.0f},  {4u, 8.0f, 4.0f},
                                  {5u, 8.0f, 4.0f},  {6u, 8.0f, 4.0f},  {7u, 8.0f, 4.0f},  {0u, 8.0f, 4.0f},
                                  {0xffffffffu, 8.0f, 4.0f},            {2u, -2.0f, 0.0f}, {2u, 0.0f, 0.0f}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    renderer219(env);
                    std::memset(mem(kSelfM), 0, 0x200u);
                    std::memset(mem(kKindM), 0, 0x200u);
                    put32(kSelfM + 0x60u + 0x2cu, kKindM);
                    put32(kKindM + 0x16cu, c.kind == 2u ? 3u : 2u); // the other family's offset: another kind
                    put32(kKindM + 0x170u, c.kind == 2u ? 3u : 2u);
                    put32(kKindM + kKindAt, c.kind);
                    put32(kData_Word_ModeObject_t219, kModeM);
                    for (const uint32_t list : {0x584u, 0x634u, 0x6f8u})
                        put32(kModeM + list, kTexturesM + 0x100u); // the others' lists: a list of another texture
                    put32(kModeM + kListAt, kTexturesM);
                    seedTexture(kBarTexture, 32u, 16u);
                    seedTexture(kBarTexture + 0x100u, 8u, 8u);
                    for (const uint32_t slot : {0x8u, 0x6cu})
                    {
                        put32(kTexturesM + slot, kBarTexture + 0x100u);
                        put32(kTexturesM + 0x100u + slot, kBarTexture + 0x100u);
                    }
                    put32(kTexturesM + kTextureAt, kBarTexture);
                    const uint32_t task = kSelfM + 0x60u;
                    putF(task + 4u, 100.0f);
                    putF(task + 8u, 200.0f);
                    putF(task + 0x10u, 320.0f);
                    putF(task + 0x14u, 40.0f);
                    putF(task + 0x28u, c.width);
                };
                uint64_t got = 0u;
                Calls219 native, model;
                same(
                    env, seed,
                    [&] {
                        got = invoke<&Game_DrawTeamColourBar_C02231>(env, true, kAddr_Game_DrawTeamColourBar_C02231,
                                                                     gptr<void>(kSelfM));
                        native = calls219();
                        GA2T_CHECK(env.preserved() && packetUsed());
                    },
                    [&] {
                        (void)Gs_SetAlphaPreset(0u, 1u);
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                        AxlPlgSetPlugInID(1u);
                        (void)Gs_SetZState(6u, 0u);
                        (void)Gs_SetZState(5u, 0u);
                        (void)Gs_SetZState(4u, 1u);
                        for (uint32_t i = 0; i < 16u; ++i)
                            putF(kScratch + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
                        AxlAddMatrix(1u, gptr<float>(kScratch));
                        (void)Axl_SetRenderParam7_C04746(kParamM);
                        Axl_SetFlag(1);
                        for (const int32_t flag : {3, 5, 6, 7, 8})
                            Axl_ClearFlag(flag);
                        Axl_SetFlag(2);
                        Axl_SetFlag(4);
                        (void)Axl_SetRasterTextureState_C04711(kBarTexture, 0);
                        const Colour colour = colourOf(c.kind);
                        Axl_SetRecordBytes_2cf690(colour.r, colour.g, colour.b, 0x80u);
                        Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
                        // 1861e4 .. 186240: x +- the narrow half, y1 +- the width
                        const float width = c.width;
                        Axl_SetRecordCorners8_2cf690(0xffffffu, 0xffffffu, 0xffffffu, 0xffffffu, 320.0f + c.narrow, 40.0f,
                                                     320.0f - c.narrow, 40.0f, 100.0f + width, 200.0f, 100.0f - width,
                                                     200.0f);
                        (void)Axl_CopyFloatBlock6ToPacket();
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                        model = calls219();
                    },
                    __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(got) == 1u);
                GA2T_CHECK(native == model);
            }
        }

#if GA2_DISC_IS(EIGOU_1)
        // ---------------------------------------------------------------- C02519
        void aimLines()
        {
            Env env;
            GA2T_CHECK(env.ok);
            struct Case
            {
                uint32_t kept, mode;
                bool source;
            };
            const float kOld[16]{1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                 1.0f, 2.0f, 4.0f, 0.0f, 8.0f, 16.0f, 32.0f, 1.0f};
            const float kNew[16]{1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                 0.5f, -0.25f, 2.0f, 0.0f, 64.0f, 128.0f, 256.0f, 1.0f};
            for (const Case c : {Case{5u, 0u, true}, Case{5u, 1u, true}, Case{5u, 1u, false}, Case{0u, 0u, true},
                                 Case{1u, 1u, true}})
            {
                const auto seed = [&] {
                    renderer219(env);
                    std::memset(mem(kSelfM), 0, 0x200u);
                    put32(kData_Word_ModeObject_t219, kModeM);
                    put32(kModeM + 0x4f0u, c.mode); // 1b1ea8
                    put32(kSelfM + 0xb0u, c.kept);
                    put32(kSelfM + 0x64u, c.source ? kSourceM : 0u);
                    setMatrix(kSelfM + 0x70u, kOld);
                    setMatrix(kSourceM, kNew);
                };
                const bool changed = c.kept != c.mode, copied = changed && c.source;
                // end = point + 100000 (0x47C35000) times the third row; the point (+0xa0) is the matrix's fourth row
                float x1 = copied ? 64.0f : 8.0f, y1 = copied ? 128.0f : 16.0f, z1 = copied ? 256.0f : 32.0f;
                float x2 = x1 + (copied ? 50000.0f : 100000.0f), y2 = y1 + (copied ? -25000.0f : 200000.0f),
                      z2 = z1 + (copied ? 200000.0f : 400000.0f);
                if (c.mode == 0u)
                {
                    x1 *= thousandth();
                    z1 *= thousandth();
                    x2 *= thousandth();
                    z2 *= thousandth();
                    y1 = y2 = 0.0f;
                }
                uint64_t got = 0u;
                Calls219 native, model;
                same(
                    env, seed,
                    [&] {
                        got = invoke<&Game_DrawAimLine_C02519>(env, true, kAddr_Game_DrawAimLine_C02519, gptr<void>(kSelfM));
                        native = calls219();
                        GA2T_CHECK(env.preserved() && packetUsed());
                        GA2T_CHECK(isMatrix(kSelfM + 0x70u, copied ? kNew : kOld));
                        GA2T_CHECK(get32(kSelfM + 0xb0u) == c.mode);
                        const uint32_t sp = kStack - 0x80u; // the two ends at +0x40 and +0x50
                        GA2T_CHECK(getF(sp + 0x40u) == x1 && getF(sp + 0x44u) == y1 && getF(sp + 0x48u) == z1);
                        GA2T_CHECK(getF(sp + 0x50u) == x2 && getF(sp + 0x54u) == y2 && getF(sp + 0x58u) == z2);
                    },
                    [&] {
                        if (copied)
                            setMatrix(kSelfM + 0x70u, kNew);
                        if (changed)
                            put32(kSelfM + 0xb0u, c.mode);
                        (void)Gs_SetAlphaPreset(0u, 1u);
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                        AxlPlgSetPlugInID(1u);
                        (void)Gs_SetZState(6u, 0u);
                        (void)Gs_SetZState(5u, 0u);
                        (void)Gs_SetZState(4u, 1u);
                        for (uint32_t i = 0; i < 16u; ++i)
                            putF(kScratch + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
                        AxlAddMatrix(1u, gptr<float>(kScratch));
                        (void)Axl_SetRenderParam7_C04746(kParamM);
                        Axl_SetFlag(1);
                        for (const int32_t flag : {3, 5, 6, 7, 8, 2})
                            Axl_ClearFlag(flag);
                        Axl_SetFlag(4);
                        Axl_BeginPrimitive_C04761(2u);
                        Axl_SetVec4(255.0f, 0.0f, 0.0f, 128.0f);
                        (void)Axl_AddChunkPoint_C04765(x1, y1, z1);
                        (void)Axl_AddChunkPoint_C04765(x2, y2, z2);
                        (void)Axl_CountAndFlush_C04764();
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                        model = calls219();
                    },
                    __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(got) == 1u);
                GA2T_CHECK(native == model);
            }
        }
#endif

#if !GA2_FAMILY_IS(A)
        // ---------------------------------------------------------------- C02398
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagAt = 0xd98u, kEffectMode = 0x4f0u;
#else
        constexpr uint32_t kFlagAt = 0xbacu, kEffectMode = 0x450u;
#endif
        // a handle table of two slots: the object and its node; a queued object's vtable slot is stub 3
        void seedHandles()
        {
            put32(kData_Word_C00090_HandleTable_t131, kHandlesM);
            std::memset(mem(kHandlesM), 0, 0x1440u);
            put32(kHandlesM + 4u, kSlotsM);
            put32(kHandlesM + 8u, kSlotsM + 8u);
            put32(kHandlesM + 0x14u, kGensM);
            put32(kSlotsM, kObjectM);
            put32(kSlotsM + 4u, kNodeM);
            put32(kGensM, 0x40u);
            put32(kGensM + 4u, 0x41u);
            std::memset(mem(kObjectM), 0, 0x100u);
            std::memset(mem(kNodeM), 0, 0x100u);
            put32(kObjectM + 8u, kVtableM);
            putHalf(kVtableM + 0x18u, 0x20u);
            put32(kVtableM + 0x1cu, stubAddress(3));
            put32(kNodeM + 0x30u, 0x40u << 16);
        }

        void placedEffects()
        {
            Env env;
            GA2T_CHECK(env.ok);
            struct Case
            {
                uint32_t mode;
                bool source, mover, flag;
                uint32_t header;
            };
            const Case cases[] = {{0u, true, true, false, 4u},  {0u, false, false, false, 4u},
                                  {2u, true, true, false, 4u},  {2u, false, true, false, 4u},
                                  {0u, true, true, true, 4u},   {2u, true, false, true, 4u},
                                  {0u, true, true, false, 0u},  {0u, true, true, false, 1u},
                                  {0u, true, true, false, 2u}};
            const float kMoved[4]{64.0f, 128.0f, 256.0f, 8.0f};
            for (const Case &c : cases)
            {
                const uint32_t task = kSelfM + 0x60u;
                const auto seed = [&] {
                    renderer219(env);
                    seedModel(c.header, 0u, 0u);
                    seedHandles();
                    std::memset(mem(kSelfM), 0, 0x200u);
                    put32(kSelfM + 0x30u, (0x41u << 16) | 1u);
                    put32(kData_Word_ModeObject_t219, kModeM);
                    put32(kModeM + 0x450u, c.mode + 1u);
                    put32(kModeM + 0x4f0u, c.mode + 2u);
                    put32(kModeM + kEffectMode, c.mode);
                    put32(kModeM + 0xbacu, c.flag ? 0u : 1u); // decoys: the other disc's flag word
                    put32(kModeM + 0xd98u, c.flag ? 0u : 1u);
                    put32(kModeM + kFlagAt, c.flag ? 1u : 0u);
                    put32(task + 4u, kModelM);
                    put32(task + 8u, c.source ? kSourceM : 0u);
                    put32(task + 0xcu, c.mover ? kMoverM : 0u);
                    // the delay has run out
                    putF(task + 0x50u, c.flag ? 9.0f : 0.25f);
                    putF(task + 0x54u, 10.0f);
                    putF(task + 0x58u, 0.5f);
                    for (uint32_t i = 0; i < 16u; ++i)
                        putF(task + 0x10u + 4u * i, kPlacement[15u - i]);
                    setMatrix(kSourceM, kPlacement);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        putF(task + 0x40u + 4u * i, 0.5f);
                        putF(kMoverM + 0x190u + 4u * i, kMoved[i]);
                    }
                };
                float placement[16];
                for (uint32_t i = 0; i < 16u; ++i)
                    placement[i] = c.source ? kPlacement[i] : kPlacement[15u - i];
                if (!c.source)
                    for (uint32_t i = 0; i < 4u; ++i)
                        placement[12u + i] = 0.5f;
                float at[4];
                for (uint32_t i = 0; i < 4u; ++i)
                    at[i] = c.mover ? kMoved[i] : (c.source ? kPlacement[12u + i] : 0.5f);
                // source copies 0x40 bytes over +0x10 .. +0x4f, so the position is its fourth row without a mover
                float expected[16];
                std::memcpy(expected, placement, sizeof expected);
                if (c.mover)
                    std::memcpy(expected + 12, at, sizeof at);
                if (c.mode == 0u)
                {
                    for (uint32_t i = 0; i < 12u; ++i)
                        expected[i] = thousandth() * placement[i];
                    expected[12] = at[0] * thousandth();
                    expected[13] = 0.0f;
                    expected[14] = at[2] * thousandth();
                    expected[15] = at[3];
                }
#if GA2_DISC_IS(EIGOU_1)
                const bool steps = !c.flag; // 1aa0..: AnimUpdate only while the flag word is 0
#else
                const bool steps = true;
#endif
                const bool queued = (c.header & 2u) == 0u && (c.header & 1u) == 0u;
                Calls219 native;
                same(
                    env, seed,
                    [&] {
                        (void)invoke<&Game_UpdatePlacedEffect_C02398>(env, true, kAddr_Game_UpdatePlacedEffect_C02398,
                                                                      gptr<void>(kSelfM), 0.25f);
                        native = calls219();
                        GA2T_CHECK(env.preserved());
                        GA2T_CHECK(get32(task + 0x60u) == c.mode);
                        GA2T_CHECK(isMatrix(kModelM + 0x10u, expected));
                        GA2T_CHECK(getF(task + 0x50u) == (c.flag ? 9.0f : 0.0f));
                        GA2T_CHECK(getF(task + 0x58u) == (c.flag ? 0.5f : 0.75f));
                        GA2T_CHECK(getF(kHeaderM + 4u) == (steps && c.header != 0u ? 1.25f : 1.0f));
                        GA2T_CHECK(callsOf219(3u) ==
                                   (queued ? std::vector<uint32_t>{kObjectM + 0x20u} : std::vector<uint32_t>{}));
                    },
                    [&] {
                        if (!c.flag)
                        {
                            putF(task + 0x58u, 0.75f);
                            putF(task + 0x50u, 0.0f);
                        }
                        if (c.source)
                            setMatrix(task + 0x10u, kPlacement);
                        if (c.mover)
                            for (uint32_t i = 0; i < 4u; ++i)
                                putF(task + 0x40u + 4u * i, kMoved[i]);
                        put32(task + 0x60u, c.mode);
                        setMatrix(kModelM + 0x10u, expected);
                        if (steps)
                        {
                            EffectModelAnimUpdate(gptr<void>(kModelM), 0.25f);
                            Common_UpdateObjectFrames(gptr<void>(kModelM));
                        }
                        if (queued)
                            Common_QueueTreeOfWord30_C00090(gptr<void>(kSelfM));
                    },
                    __LINE__);
            }
        }

        // ---------------------------------------------------------------- C03100
        void placedDraws()
        {
            Env env;
            GA2T_CHECK(env.ok);
            struct Case
            {
                uint32_t kept, mode, count;
            };
            for (const Case c : {Case{5u, 0u, 2u}, Case{5u, 1u, 0u}, Case{1u, 1u, 0xffffffffu}, Case{0u, 0u, 0u}})
            {
                const uint32_t task = kSelfM + 0x60u;
                const auto seed = [&] {
                    renderer219(env);
                    seedModel(4u, 0u, 2u);
                    std::memset(mem(kSelfM), 0, 0x200u);
                    put32(kData_Word_ModeObject_t219, kModeM);
                    put32(kModeM + 0x450u, c.mode + 1u);
                    put32(kModeM + 0x4f0u, c.mode + 2u);
                    put32(kModeM + kEffectMode, c.mode);
                    put32(task + 4u, kModelM);
                    putF(kSelfM + 0x68u, 1.0f);
                    put32(kSelfM + 0x104u, c.count);
                    put32(kSelfM + 0x114u, c.kept);
                    setMatrix(kSelfM + 0xc0u, kPlacement);
                    put32(kSelfM + 0x140u, kPointM);
                    putF(kPointM, 64.0f);
                    putF(kPointM + 4u, 128.0f);
                    putF(kPointM + 8u, 256.0f);
                };
                float expected[16];
                for (uint32_t i = 0; i < 16u; ++i)
                    expected[i] = 3.0f + static_cast<float>(i);
                if (c.kept != c.mode)
                {
                    std::memcpy(expected, kPlacement, sizeof expected);
                    if (c.mode == 0u)
                    {
                        for (uint32_t i = 0; i < 12u; ++i)
                            expected[i] = thousandth() * kPlacement[i];
                        expected[12] = 64.0f * thousandth();
                        expected[13] = 0.0f;
                        expected[14] = 256.0f * thousandth();
                    }
                }
                uint64_t got = 0u;
                Calls219 native, model;
                same(
                    env, seed,
                    [&] {
                        got = invoke<&Game_DrawPlacedEffect_C03100>(env, true, kAddr_Game_DrawPlacedEffect_C03100,
                                                                    gptr<void>(kSelfM));
                        native = calls219();
                        GA2T_CHECK(env.preserved() && packetUsed());
                        GA2T_CHECK(isMatrix(kModelM + 0x10u, expected));
                        GA2T_CHECK(get32(kSelfM + 0x114u) == (c.kept != c.mode ? c.mode : c.kept));
                        GA2T_CHECK(callsOf219(1u) == (std::vector<uint32_t>{kAtomicsM, kAtomicsM + 0x20u}));
                    },
                    [&] {
                        if (c.kept != c.mode)
                        {
                            put32(kSelfM + 0x114u, c.mode);
                            setMatrix(kModelM + 0x10u, expected);
                            EffectModelAnimUpdate(gptr<void>(kModelM), 0.0f);
                            Common_UpdateObjectFrames(gptr<void>(kModelM));
                        }
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        AxlPlgSetPlugInID(1u);
                        (void)Gs_SetZState(6u, 0u);
                        (void)Gs_SetZState(5u, 0u);
                        (void)Gs_SetZState(4u, 1u);
                        (void)Axl_SetRenderParam7_C04746(kParamM);
                        Axl_SetFlag(4);
                        (void)Gs_SetFrameMask(0u, 0u);
                        (void)EffectModelClumpUpdateFrame(kClumpM, gptr<float>(kModelM + 0x10u));
                        (void)AxlAtomicRender(kAtomicsM);
                        (void)AxlAtomicRender(kAtomicsM + 0x20u);
                        (void)Gs_SetFrameMask(0u, 0xff000000u);
                        (void)Gs_SetAlphaPreset(0u, 0u);
                        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
                        model = calls219();
                    },
                    __LINE__);
                GA2T_CHECK(static_cast<uint32_t>(got) == 1u);
                GA2T_CHECK(native == model);
            }
        }
#endif
    }

    int runW219Model()
    {
        const int before = counters().failures;
        modelDraws();
        colourBars();
#if GA2_DISC_IS(EIGOU_1)
        aimLines();
#endif
#if !GA2_FAMILY_IS(A)
        placedEffects();
        placedDraws();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW219Model);
} // namespace tests
GA2_END_DISC_NS
