// t213: the homing shot effect (C06968, C02392). The shot flies along +z, the camera sits above the head (+y), so the
// side vector is along x. The expected velocity of a steered shot is worked out from the listing's operations.
#include "ga2gen.h"

#include "w_t213_support.h"

#include <bit>
#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t213test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntry = 0x00195928u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntry = 0x001a39b0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntry = 0x001973c8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntry = 0x001a8f30u;
#else
        constexpr uint32_t kEntry = 0x001a4538u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr auto kFn = &Game_DrawHomingEffect_C06968;
        constexpr bool kFamily = true;
        constexpr uint32_t kBase = 0x8u, kOther = 0x20u, kOwnerAt = 0x2fcu, kTargetAt = 0x180u;
#else
        constexpr auto kFn = &Game_DrawHomingEffect_C02392;
        constexpr bool kFamily = false;
        constexpr uint32_t kBase = 0xcu, kTargetAt = 0x190u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOther = 0x28u, kOwnerAt = 0x360u;
#else
        constexpr uint32_t kOther = 0x24u, kOwnerAt = 0x340u;
#endif
#endif
        constexpr uint32_t kM = kScratch, kTarget = 0x00630000u, kSlotObject = 0x00631000u;

        struct Case
        {
            uint32_t flag = 1u, mode = 1u, follow = 1u, shown = 1u, plain = 0u, owner = 0u, hit = 0u;
            float speed = 30.0f, targetY = 0.0f, delay = 0.0f, height = 20.0f;
        };

        void seed(const Case &c)
        {
            put32(kGame + kFlagAt, c.flag);
            put32(kSelf + 0x64u, kModel);
            put32(kSelf + 0x68u, kKind);
            put3(kSelf + 0x6cu, 1000.0f, 0.0f, 3000.0f);
            put3(kSelf + 0x78u, 1000.0f, 0.0f, 3030.0f);
            put32(kSelf + 0x3cu, c.follow);
            putF(kSelf + 0x8cu, 1.0f);
            put32(kSelf + 0x90u, kMatrix);
            identity(kMatrix);
            put3(kMatrix + 0x30u, 1000.0f, 0.0f, 3000.0f);
            put32(kSelf + 0x94u, c.mode == 1u && c.flag == 0u ? c.shown : c.mode);
            putF(kSelf + 0xa0u, c.delay);
            putF(kSelf + 0xa8u, 10.0f);
            putF(kSelf + 0xb0u, 1.0f); // homing only once +0xb0 <= +0xa0
            put32(kKind + 8u, c.plain);
            const uint32_t block = kKind + (c.hit != 0u ? kOther : kBase);
            putF(block + 0xcu, c.speed);
            putF(block + 0x14u, 2.0f);
            if (c.owner != 0u || c.hit != 0u)
            {
                put32(kSelf + 0x84u, kSlotObject);
                put32(kSlotObject + kOwnerAt, c.owner != 0u ? kTarget : 0u);
                put3(kTarget + kTargetAt, 1000.0f, c.targetY, 3100.0f);
            }
            if (c.hit != 0u)
                slotHit(kSlotObject);
            put3(kCamera + 0x200u, 1000.0f, c.height, 3000.0f);
            put32(kSizes + 0x104u, 20000u);
            put32(kAtomics + 0x40u + 0x10u, kSizes + 0x110u);
            put32(kSizes + 0x114u, 7u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kData_Word_HomingTexture_t213, kTexA);
            uvTable(kData_Tbl_HomingUv_t213);
#else
            put32(kImages + 0x9cu, kTexA);
            uvTable(kData_Tbl_HomingUvB_t213);
            put32(kData_Word_HomingRangeSet_t213, 0u);
#endif
        }

        // the velocity after the head matrix (and the steering)
        struct Velocity
        {
            float y, z;
        };
        Velocity velocityOf(const Case &c, bool steered)
        {
            float y = 0.0f, z = 1.0f;
            if (steered)
            {
                const float length = std::sqrt(c.targetY * c.targetY + 100.0f * 100.0f);
                const float inverse = 1.0f / length;
                if (std::bit_cast<float>(0x3f733333u) <= 100.0f * inverse)
                {
                    const float dy = c.targetY * inverse;
                    y = dy * c.speed;
                    z = 100.0f * inverse * c.speed;
                    const float step = (1000.0f - length) * 0.5f / 500.0f;
                    if (0.0f <= dy)
                        y = static_cast<float>(static_cast<double>(y) + (static_cast<double>(step) + 0.5));
                    else
                        y = y - (step + 0.5f);
                    const float again = 1.0f / std::sqrt(y * y + z * z);
                    y *= again;
                    z *= again;
                }
            }
            return {y * c.speed, z * c.speed};
        }

        void trailQuad(float headX, float tailX, float tailY, float tailZ)
        {
            (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
            (void)Gs_SetFrameMask(0u, 0u);
            Axl_BeginPrimitive_C04761(0x13u);
            const float corners[4][3] = {{1000.0f + headX, 0.0f, 3000.0f},
                                         {1000.0f - headX, 0.0f, 3000.0f},
                                         {1000.0f + tailX, tailY, tailZ},
                                         {1000.0f - tailX, tailY, tailZ}};
            quad(corners, 80.0f);
            (void)Axl_CountAndFlush_C04764();
            (void)Gs_SetFrameMask(0u, 0x00ff00ffu);
            restore();
        }

        void textured(const Case &c, bool steered, bool drawn)
        {
            same([c] { seed(c); }, draws<kFn>(kEntry), [c, steered, drawn] {
                (void)Gs_SetAlphaPreset(0u, 1u);
                effectState(1u, kM);
                Axl_SetFlag(2);
                Axl_SetFlag(4);
                float tailY = 0.0f, tailZ = 3030.0f;
                if (c.follow != 0u)
                {
                    const Velocity v = velocityOf(c, steered);
                    tailY = v.y;
                    tailZ = v.z + 3000.0f;
                    put3(kSelf + 0x6cu, 1000.0f, 0.0f, 3000.0f);
                    put3(kSelf + 0x78u, 1000.0f, tailY, tailZ);
                    if (steered)
                        put32(kSelf + 0xa4u, 1u);
                }
                const bool aligned = steered;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                put32(kData_Word_HomingRangeSet_t213, 1u);
                putF(kData_Static_HomingRange_t213, c.speed);
#endif
                if (!drawn)
                    return;
                // side = direction x (0, height, 0) = (-direction.z * height, 0, 0), scaled to half the thickness
                const float directionZ = tailZ - 3000.0f;
                const float x = 0.0f * 0.0f - directionZ * c.height;
                const float width = std::sqrt(x * x);
                const float thickness = kFamily && aligned ? 1.0f : 10.0f;
                const float side = x * (thickness * 0.5f / width);
                trailQuad(side, side, tailY, tailZ);
            });
        }
    }

    int runW213Homing()
    {
        const int before = counters().failures;
        // the flat line: head to tail times 0.001, coloured by the discs' rule
        for (const uint32_t plain : {0u, 1u})
        {
            Case c;
            c.flag = 0u;
            c.plain = plain;
            same([c] { seed(c); }, draws<kFn>(kEntry), [plain] {
                const float unit = std::bit_cast<float>(0x3a83126eu);
                (void)Gs_SetAlphaPreset(0u, 1u);
                effectState(0u, kM);
                Axl_ClearFlag(2);
                Axl_SetFlag(4);
                Axl_BeginPrimitive_C04761(2u);
                if (kFamily || plain == 0u)
                    Axl_SetVec4(255.0f, 0.0f, 255.0f, 255.0f);
                else
                    Axl_SetVec4(0.0f, 127.5f, 255.0f, 255.0f);
                point(1000.0f * unit, 0.0f, 3000.0f * unit);
                point(1000.0f * unit, 0.0f, 3030.0f * unit);
                (void)Axl_CountAndFlush_C04764();
                restore();
            });
        }
        { // nothing to show: the flat line switched off, and a mode above 1
            Case c;
            c.flag = 0u;
            c.shown = 0u;
            same([c] { seed(c); }, draws<kFn>(kEntry), [] {});
            Case other;
            other.mode = 2u;
            same([other] { seed(other); }, draws<kFn>(kEntry), [] {});
        }
        { // the models: alpha preset 1 only for the atomic numbered 20000
            Case c;
            c.mode = 0u;
            same([c] { seed(c); }, draws<kFn>(kEntry), [] {
                (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
                AxlPlgSetPlugInID(1u);
                (void)Gs_SetZState(6u, 0u);
                (void)Gs_SetZState(5u, 0u);
                (void)Gs_SetZState(4u, 1u);
                (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
                Axl_SetFlag(4);
                (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kModel + 0x10u));
                (void)Gs_SetAlphaPreset(0u, 1u);
                (void)AxlAtomicRender(uint64_t{kAtomics});
                (void)Gs_SetAlphaPreset(0u, 0u);
                (void)AxlAtomicRender(uint64_t{kAtomics + 0x40u});
                restore();
            });
        }
        Case straight;
        textured(straight, false, true);
        Case still;
        still.follow = 0u;
        textured(still, false, true);
        Case steer;
        steer.owner = 1u;
        steer.delay = 1.0f; // equal to +0xb0: homing
        textured(steer, true, true);
        steer.targetY = -30.0f; // aimed downwards: the float subtraction
        textured(steer, true, true);
        Case early = steer;
        early.delay = 0.5f; // not yet
        textured(early, false, true);
        early.hit = 1u; // a slot result overrides the delay and selects the other block
        early.targetY = 0.0f;
        textured(early, true, true);
        Case wide = steer;
        wide.targetY = 50.0f; // more than the cone: the velocity stays
        textured(wide, false, true);
        Case far;
        far.height = 3000.0f;
        far.speed = 10.0f;
        textured(far, false, false);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW213Homing);
}
GA2_END_DISC_NS
