// t221: the clipped beam with a model at its end (C03182, eigou-1), against the written-out sequence of its callees.
#include "ga2gen.h"

#include "w_t221_beam_support.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t221test;

    namespace
    {
        namespace model221
        {
            constexpr uint32_t kEntry = 0x001e89a8u;
            constexpr auto kFn = &Game_DrawClippedModelBeamEffect_C03182;
            constexpr Members kMembers = {0x10u, 0x1cu, 0x30u, 0x1a0u, 0x48u, 0x50u};

            struct Case
            {
                Ends ends = kEnds[0];
                uint32_t on = 1u, flag = 1u, kind = 0u, atomics = 2u;
                float thickness = 40.0f;
            };

            void seed(const Case &c)
            {
                seedObject(kMembers);
                put32(kGame + 0x4f0u, c.flag);
                put32(kShot + 0x3cu, c.on);
                putF(kShot + 0x2cu, c.thickness);
                put32(kShot + 0x40u, c.kind);
                put32(kShot + 8u, kModel);
                put32(kShot + 0xcu, kModel2);
                put32(kClump + 0x1cu, c.atomics);
                seedEnds(kMembers, c.ends);
                put32(kImages + 0xc0u, kTexA);
                put32(kImages + 0xc4u, kTexB);
                (void)tableUv(kData_Tbl_EigouBeamUv_t221);
                // the model matrices start with something else
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    putF(kModel + 0x10u + 4u * i, 3.0f);
                    putF(kModel2 + 0x10u + 4u * i, 5.0f);
                }
            }

            // 0x001e98d4..0x001e9a18
            void modelPart(const Case &c)
            {
                if (c.kind == 2u)
                    return;
                const uint32_t record = c.kind == 0u ? kModel : kModel2;
                const Vec b = endOf(c.ends);
                identity(record + 0x10u);
                put3(record + 0x40u, b[0], b[1], b[2]);
                if (c.flag == 0u)
                {
                    const float unit = std::bit_cast<float>(0x3a83126eu);
                    diagonal(record + 0x10u, unit, unit, unit);
                    put3(record + 0x40u, b[0] * unit, b[1] * 0.0f, b[2] * unit);
                }
                (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(record + 0x10u));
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
                        const Uv table = tableUv(kData_Tbl_EigouBeamUv_t221);
                        const Sides sides = sidesFor(c.thickness);
                        (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                        const bool cuts = c.flag != 0u && c.flag != 5u;
                        const bool space = c.flag != 0u;
                        const Vec a = startOf(c.ends), b = endOf(c.ends);
                        Vec from = a, to = b;
                        if (!cuts)
                        {
                            put32(kShot + 0x48u, 0u);
                            put32(kShot + 0x4cu, 0u);
                        }
                        else if (!cutModel(kMembers, a, b, kIdentityPlane, sides, table, space, from, to))
                        {
                            restore();
                            return;
                        }
                        body({a, from, to, sides, c.thickness, table, space}, kTexB);
                    }
                    modelPart(c);
                    restore();
                });
            }
        }
    }

    int runW221ModelBeam()
    {
        using namespace model221;
        const int before = counters().failures;
        for (const Ends &ends : kEnds)
        {
            Case c;
            c.ends = ends;
            run(c); // both behind the plane: no model either
        }
        for (const uint32_t flag : {0u, 5u, 4u})
        {
            Case c;
            c.flag = flag;
            c.ends = kEnds[3];
            run(c);
        }
        { // the beam off: only the model, placed at the end; kind 1, kind 2 and a clump without atomics
            Case c;
            c.on = 0u;
            run(c);
            c.flag = 0u;
            run(c);
            c.kind = 1u;
            run(c);
            c.kind = 2u;
            run(c);
            c.kind = 0u;
            c.atomics = 0u;
            run(c);
        }
        {
            Case c;
            c.thickness = 3.0f;
            c.kind = 1u;
            c.ends = kEnds[2];
            run(c);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW221ModelBeam);
}
GA2_END_DISC_NS
#endif
