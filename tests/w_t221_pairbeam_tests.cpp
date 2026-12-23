// t221: the clipped beam with an animated model (C07044), against the written-out sequence of its callees.
#include "ga2gen.h"

#include "w_t221_beam_support.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t221test;

    namespace
    {
        namespace pair221
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kEntry = 0x001ae730u;
#else
            constexpr uint32_t kEntry = 0x001b01d0u;
#endif
            constexpr auto kFn = &Game_DrawClippedPairBeamEffect_C07044;
            constexpr Members kMembers = {0xcu, 0x18u, 0x2cu, 0x190u, 0x48u, 0x50u};

            struct Case
            {
                Ends ends = kEnds[0];
                uint32_t on = 1u, flag = 1u, kind = 0u, parts = 2u, atomics = 2u;
                uint32_t skip[2] = {0u, 1u}; // the flag words of the two parts
                float time = 1.0f;
            };

            void seed(const Case &c)
            {
                seedObject(kMembers);
                put32(kGame + 0x448u, c.flag);
                put32(kShot + 0x3cu, c.on);
                putF(kShot + 0x24u, c.time);
                put32(kShot + 0x40u, c.kind);
                put32(kShot + 4u, kModel);
                put32(kShot + 8u, kModel2);
                put16(kHeader + 8u, static_cast<uint16_t>(c.parts));
                put32(kClump + 0x1cu, c.atomics);
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    put32(kSizes + 0x40u * i, c.skip[i]);
                    for (uint32_t w = 0; w < 12u; ++w) // the part's place follows at +0xa0
                        putF(kData + 0x100u * i + 0x70u + 4u * w, 3.0f);
                }
                seedEnds(kMembers, c.ends);
                put32(kImages + 4u, kTexA);
                put32(kImages + 0x8cu, kTexB);
                (void)tableUv(kData_Tbl_PairBeamUv_t221);
                // camera 1 (the game word is also the camera's number): a quarter turn about z, a place and w 2
                const uint32_t turn = kCamera + 0x200u + 0x20u;
                store(turn, {0.0f, 1.0f, 0.0f, 0.0f});
                store(turn + 0x10u, {-1.0f, 0.0f, 0.0f, 0.0f});
                store(turn + 0x20u, {0.0f, 0.0f, 1.0f, 0.0f});
                store(turn + 0x30u, {5.0f, 6.0f, 7.0f, 2.0f});
            }

            // the thickness of 0x001ae840..0x001ae8a0
            float thicknessAt(float time)
            {
                const float start = std::bit_cast<float>(0x409cccccu), span = std::bit_cast<float>(0x3dccccccu);
                float thickness = 15.0f;
                if (start < time)
                    thickness = (time - start) / span * 15.0f;
                else if (time < span)
                    thickness = time / span * 15.0f;
                return thickness <= 0.0f ? 0.0f : thickness;
            }

            // 0x001af81c..0x001af96c for part i: the transposed turn, scaled by (2, 4, 8) and placed at the part's place
            void part(uint32_t i)
            {
                const float at = static_cast<float>(i);
                const Vec work[4] = {{0.0f, -1.0f, 0.0f, 0.0f},
                                     {1.0f, 0.0f, 0.0f, 0.0f},
                                     {0.0f, 0.0f, 1.0f, 0.0f},
                                     {10.0f + at, 20.0f + at, 30.0f + at, 2.0f}};
                const Vec scales[4] = {{2.0f, 0.0f, 0.0f, 0.0f},
                                       {0.0f, 4.0f, 0.0f, 0.0f},
                                       {0.0f, 0.0f, 8.0f, 0.0f},
                                       {0.0f, 0.0f, 0.0f, 1.0f}};
                for (uint32_t row = 0; row < 4u; ++row)
                {
                    Vec out{};
                    for (uint32_t lane = 0; lane < 4u; ++lane)
                        out[lane] = ((work[0][lane] * scales[row][0] + work[1][lane] * scales[row][1]) +
                                     work[2][lane] * scales[row][2]) +
                                    work[3][lane] * scales[row][3];
                    store(kData + 0x100u * i + 0x70u + 0x10u * row, out);
                }
            }

            // 0x001af6ac..0x001af9d0
            void modelPart(const Case &c)
            {
                if (c.kind == 2u || c.flag == 0u)
                    return;
                const uint32_t record = c.kind == 0u ? kModel : kModel2;
                (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(record + 0x10u));
                for (uint32_t i = 0; i < c.parts; ++i)
                    if ((c.skip[i] & 1u) == 0u)
                        part(i);
                if (c.atomics != 0u)
                {
                    (void)AxlAtomicRender(uint64_t{kAtomics});
                    (void)AxlAtomicRender(uint64_t{kAtomics + 0x40u});
                }
            }

            void run(const Case &c)
            {
                beamSame([c] { seed(c); }, draws<kFn>(kEntry), [c] {
                    beamState();
                    if (c.on != 0u)
                    {
                        const Uv table = tableUv(kData_Tbl_PairBeamUv_t221);
                        const float thickness = thicknessAt(c.time);
                        const Sides sides = sidesFor(thickness);
                        (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                        // cut with the game word 0 as well (the second test is against 5); only the space differs
                        const bool space = c.flag != 0u;
                        const Vec a = startOf(c.ends), b = endOf(c.ends);
                        Vec from = a, to = b;
                        if (!cutModel(kMembers, a, b, kIdentityPlane, sides, table, space, from, to))
                        {
                            restore();
                            return;
                        }
                        body({a, from, to, sides, thickness, table, space}, kTexB);
                    }
                    modelPart(c);
                    restore();
                });
            }
        }
    }

    int runW221PairBeam()
    {
        using namespace pair221;
        const int before = counters().failures;
        for (const Ends &ends : kEnds)
        {
            Case c;
            c.ends = ends;
            run(c); // both behind the plane: no model either
        }
        { // the game word clear: still cut, drawn on the map, no model
            Case c;
            c.flag = 0u;
            c.ends = kEnds[1];
            run(c);
        }
        // the thickness: growing after 4.9 and before 0.1, 15 between (both limits included), never below 0
        for (const float time : {std::bit_cast<float>(0x409cccccu), 5.0f, std::bit_cast<float>(0x3dccccccu), 0.0625f,
                                 -1.0f})
        {
            Case c;
            c.time = time;
            run(c);
        }
        { // the beam off: only the model
            Case c;
            c.on = 0u;
            run(c);
            c.kind = 1u;
            c.skip[1] = 0u;
            run(c);
            c.skip[0] = 1u;
            run(c);
            c.skip[0] = 2u; // bit 0 clear
            run(c);
            c.parts = 1u; // the second part is not reached
            run(c);
            c.parts = 0u;
            run(c);
            c.atomics = 0u;
            run(c);
            c.kind = 2u;
            c.parts = 2u;
            run(c);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW221PairBeam);
}
GA2_END_DISC_NS
#endif
