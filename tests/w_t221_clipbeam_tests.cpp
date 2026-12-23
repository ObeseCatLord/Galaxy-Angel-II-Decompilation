// t221: the clipped beam draw (C07178), against the written-out sequence of its callees (w_t221_beam_support.h).
#include "ga2gen.h"

#include "w_t221_beam_support.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t221test;

    namespace
    {
        namespace clip221
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kEntry = 0x001c8ef0u;
#else
            constexpr uint32_t kEntry = 0x001ca990u;
#endif
            constexpr auto kFn = &Game_DrawClippedBeamEffect_C07178;
            constexpr Members kMembers = {8u, 0x14u, 0x20u, 0x190u, 0x34u, 0x40u};

            struct Case
            {
                Ends ends = kEnds[0];
                uint32_t flag = 1u;
                float time = 1.0f;
                Vec plane = kIdentityPlane;
                float matrixW = 0.0f; // the word at row 0, column 3 of the matrix
            };

            void seed(const Case &c)
            {
                seedObject(kMembers);
                put32(kGame + 0x448u, c.flag);
                put32(kShot + 4u, kKind);
                putF(kKind + 8u + 0x10u, 2.0f);
                putF(kShot + 0x24u, c.time);
                seedEnds(kMembers, c.ends);
                put32(kImages + 0x84u, kTexA);
                put32(kImages + 0x88u, kTexB);
                putF(kData_Mtx_ClipView_t221 + 0xcu, c.matrixW);
                (void)tableUv(kData_Tbl_ClipBeamUv_t221);
            }

            // the fade of 0x001c9004..0x001c9058
            float fade(float time)
            {
                const float span = std::bit_cast<float>(0x3dccccccu);
                if (2.0f - span < time)
                    return (time - (2.0f - span)) / span * 400.0f;
                if (time < span)
                    return time / span * 400.0f;
                return 400.0f;
            }

            void run(const Case &c)
            {
                beamSame([c] { seed(c); }, draws<kFn>(kEntry), [c] {
                    beamState();
                    const Uv table = tableUv(kData_Tbl_ClipBeamUv_t221);
                    const float thickness = fade(c.time);
                    const Sides sides = sidesFor(thickness);
                    (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                    const bool space = c.flag != 0u;
                    const Vec a = startOf(c.ends), b = endOf(c.ends);
                    Vec from = a, to = b;
                    if (!space)
                    {
                        put32(kShot + 0x34u, 0u);
                        put32(kShot + 0x38u, 0u);
                    }
                    else if (!cutModel(kMembers, a, b, c.plane, sides, table, space, from, to))
                    {
                        restore();
                        return;
                    }
                    body({a, from, to, sides, thickness, table, space}, kTexB);
                    restore();
                });
            }
        }
    }

    int runW221ClipBeam()
    {
        using namespace clip221;
        const int before = counters().failures;
        for (const Ends &ends : kEnds)
        {
            Case c;
            c.ends = ends;
            run(c);
        }
        { // the game word clear: not cut even with both ends behind the plane, and drawn on the map
            Case c;
            c.flag = 0u;
            c.ends = kEnds[3];
            run(c);
        }
        for (const float time : {1.9375f, 0.0625f})
        {
            Case c;
            c.ends = kEnds[1];
            c.time = time;
            run(c);
        }
        { // the plane turned by the transposed matrix: (15, 0, -1, 30), so x decides
            Case c;
            c.matrixW = 0.5f;
            c.plane = {15.0f, 0.0f, -1.0f, 30.0f};
            c.ends = {4.0f, 30.0f, -4.0f, 30.0f};
            run(c);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW221ClipBeam);
}
GA2_END_DISC_NS
#endif
