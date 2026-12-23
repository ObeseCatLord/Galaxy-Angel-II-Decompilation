// t221: the flash beam draw (C06956). Each case compares the memory image the native leaves with the one the written-out
// sequence of its callees leaves (w_t213_support.h): the vertices of every primitive stay in the vertex memory and the
// state changes in the packet. The camera sits above the head, so the beam's side vector is along x.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t221.h"
#include "w_t213_support.h"

#include <bit>
#include <cmath>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t213test;

    namespace
    {
        namespace flash221
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kEntry = 0x00191c40u;
#else
            constexpr uint32_t kEntry = 0x001936e0u;
#endif
            constexpr auto kFn = &Game_DrawFlashBeamEffect_C06956;
            constexpr uint32_t kShot = kSelf + 0x60u, kM = kScratch, kCorners = kScratch + 0x200u,
                               kTarget = 0x00630000u, kSlotObject = 0x00631000u, kTexC = 0x00609800u;

            struct Case
            {
                uint32_t flag = 1u, mode = 1u, follow = 0u, owner = 0u, hit = 0u, steered = 0u;
                float speed = 30.0f, targetY = 0.0f, delay = 0.0f, start = 1.0f, time = 1.0f, height = 20.0f;
                float tailZ = 3030.0f, cameraZ = 3000.0f;
            };

            void seed(const Case &c)
            {
                put32(kGame + 0x448u, c.flag);
                put32(kShot + 4u, kKind);
                // with the move on, the head is taken from the matrix: seed something else
                put3(kShot + 8u, c.follow != 0u ? 7.0f : 1000.0f, 0.0f, 3000.0f);
                put3(kShot + 0x14u, 1000.0f, 0.0f, c.tailZ);
                put32(kSelf + 0x3cu, c.follow);
                put32(kShot + 0x20u, kSlotObject);
                putF(kShot + 0x28u, c.time);
                put32(kShot + 0x2cu, kMatrix);
                identity(kMatrix);
                put3(kMatrix + 0x30u, 1000.0f, 0.0f, 3000.0f);
                put32(kShot + 0x30u, c.mode);
                putF(kShot + 0x3cu, c.delay);
                put32(kShot + 0x40u, c.steered);
                putF(kShot + 0x48u, c.start);
                // the two kind blocks differ in every member
                putF(kKind + 8u + 0xcu, c.speed);
                putF(kKind + 8u + 0x10u, 16.0f);
                putF(kKind + 8u + 0x14u, 2.0f);
                putF(kKind + 0x20u + 0xcu, 60.0f);
                putF(kKind + 0x20u + 0x10u, 32.0f);
                putF(kKind + 0x20u + 0x14u, 4.0f);
                std::memset(mem(kSlotObject), 0, 0x400u);
                put32(kSlotObject + 0x2fcu, c.owner != 0u ? kTarget : 0u);
                put3(kTarget + 0x180u, 1000.0f, c.targetY, 3100.0f);
                if (c.hit != 0u)
                    slotHit(kSlotObject);
                put3(kCamera + 0x200u, 1000.0f, c.height, c.cameraZ);
                texture(kTexC, 8u, 64u);
                put32(kImages + 0xcu, kTexC);
                put32(kImages + 0x1cu, kTexA);
                put32(kImages + 0x20u, kTexB);
                uvTable(kData_Tbl_FlashBeamUv_t221);
                for (uint32_t i = 0; i < 8u; ++i)
                    putF(kData_Tbl_FlashUv_t221 + 4u * i, 0.0625f * static_cast<float>(i + 1u));
            }

            void state(uint32_t zstate4, bool flag2, uint32_t matrix)
            {
                (void)Gs_SetAlphaPreset(0u, 1u);
                effectState(zstate4, matrix);
                if (flag2)
                    Axl_SetFlag(2);
                else
                    Axl_ClearFlag(2);
                Axl_SetFlag(4);
            }

            // the fade of 0x00191d8c..0x00191de0 and 0x001927fc..0x00192850
            float fade(float full, float limit, float time)
            {
                const float span = std::bit_cast<float>(0x3dccccccu);
                if (limit - span < time)
                    return (time - (limit - span)) / span * full;
                if (time < span)
                    return time / span * full;
                return full;
            }

            void line(const Case &c, float limit)
            {
                same([c] { seed(c); }, draws<kFn>(kEntry), [c, limit] {
                    state(0u, false, kM);
                    const float alpha = fade(255.0f, limit, c.time);
                    Axl_BeginPrimitive_C04761(2u);
                    Axl_SetVec4(0.0f, alpha * 0.5f, alpha, alpha);
                    const float unit = std::bit_cast<float>(0x3a83126eu);
                    point(1000.0f * unit, 0.0f, 3000.0f * unit);
                    point(1000.0f * unit, 0.0f, c.tailZ * unit);
                    (void)Axl_CountAndFlush_C04764();
                    restore();
                });
            }

            void square(float x, float y, float z, float half, const float (&uv)[4][2])
            {
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    Axl_SetVec2Slot(uv[i][0], uv[i][1], 0u);
                    point((i & 1u) != 0u ? x + half : x - half, (i & 2u) != 0u ? y + half : y - half, z);
                }
                (void)Axl_CountAndFlush_C04764();
            }

            // mode 0 with the game word 2: camera 2's matrix moves the head (1000, 0, 3000) by (1, 2, 3)
            void squares(float time, float column, float row)
            {
                Case c;
                c.flag = 2u;
                c.mode = 0u;
                c.time = time;
                same(
                    [c] {
                        seed(c);
                        put3(kCamera + 0x400u + 0x20u + 0x30u, 1.0f, 2.0f, 3.0f);
                    },
                    draws<kFn>(kEntry), [time, column, row] {
                        state(0u, true, kM);
                        AxlAddMatrix(0u, gptr<float>(kM));
                        (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexA}, 0);
                        Axl_BeginPrimitive_C04761(0x13u);
                        Axl_SetVec4(255.0f, 255.0f, 255.0f, 128.0f);
                        const float sheet[4][2] = {{column, row},
                                                   {column + 0.25f, row},
                                                   {column, row + 0.25f},
                                                   {column + 0.25f, row + 0.25f}};
                        square(1001.0f, 2.0f, 3003.0f, 10.0f, sheet);
                        const float part = (16.0f - time) / 16.0f;
                        (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexB}, 0);
                        Axl_BeginPrimitive_C04761(0x13u);
                        Axl_SetVec4(255.0f, 255.0f, 255.0f, 128.0f);
                        const float table[4][2] = {
                            {0.0625f, 0.125f}, {0.1875f, 0.25f}, {0.3125f, 0.375f}, {0.4375f, 0.5f}};
                        square(1001.0f, 2.0f, 3003.0f, 10.0f * part, table);
                        AxlAddMatrix(0u, gptr<float>(kCamera + 0x400u + 0x20u));
                        restore();
                    });
            }

            // the velocity after the head matrix (and the steering of 0x00192464..0x00192604)
            struct Velocity
            {
                float y, z;
            };
            Velocity velocityOf(const Case &c, bool steered, float speed)
            {
                float y = 0.0f, z = 1.0f;
                if (steered)
                {
                    const float length = std::sqrt(c.targetY * c.targetY + 100.0f * 100.0f);
                    const float inverse = 1.0f / length;
                    const float dy = c.targetY * inverse;
                    y = dy * speed;
                    z = 100.0f * inverse * speed;
                    const float step = (1000.0f - length) * 0.5f / 500.0f;
                    if (0.0f <= dy)
                        y = Libgcc_truncdfsf2(Libgcc_adddf3(
                            Libgcc_extendsfdf2(y), Libgcc_adddf3(Libgcc_extendsfdf2(step), 0x3fe0000000000000ull)));
                    else
                        y = y - (step + 0.5f);
                    const float again = 1.0f / std::sqrt(y * y + z * z);
                    y *= again;
                    z *= again;
                }
                return {y * speed, z * speed};
            }

            enum class Drawn
            {
                kYes,
                kNo
            };

            // mode 1: `steered` says whether the velocity is turned to the target in this call
            void beam(const Case &c, bool steered, Drawn drawn, float thicknessFull, float limit = 2.0f)
            {
                same([c] { seed(c); }, draws<kFn>(kEntry), [c, steered, drawn, thicknessFull, limit] {
                    state(1u, true, kM);
                    float tailY = 0.0f, tailZ = c.tailZ;
                    if (c.follow != 0u)
                    {
                        const Velocity v = velocityOf(c, steered, c.hit != 0u ? 60.0f : c.speed);
                        tailY = v.y + 0.0f;
                        tailZ = v.z + 3000.0f;
                        put3(kShot + 8u, 1000.0f, 0.0f, 3000.0f);
                        put3(kShot + 0x14u, 1000.0f, tailY, tailZ);
                        if (steered)
                            put32(kShot + 0x40u, 1u);
                    }
                    if (drawn == Drawn::kNo)
                        return;
                    const float x = tailY * 0.0f - (tailZ - 3000.0f) * c.height;
                    const float width = std::sqrt(x * x);
                    const float thickness = fade(thicknessFull, limit, c.time);
                    const float side = x * (thickness * 0.5f / width);
                    (void)Axl_SetRasterTextureState_C04711(uint64_t{kTexC}, 0);
                    (void)Gs_SetFrameMask(0u, 0u);
                    Axl_BeginPrimitive_C04761(0x13u);
                    const float corners[4][3] = {{1000.0f + side, 0.0f, 3000.0f},
                                                 {1000.0f - side, 0.0f, 3000.0f},
                                                 {1000.0f + side, tailY, tailZ},
                                                 {1000.0f - side, tailY, tailZ}};
                    quad(corners, 80.0f);
                    (void)Axl_CountAndFlush_C04764();
                    (void)Gs_SetFrameMask(0u, 0x00ff00ffu);
                    restore();
                });
            }
        }
    }

    int runW221FlashBeam()
    {
        using namespace flash221;
        const int before = counters().failures;

        // the game word clear: nothing for mode 0; the flat line otherwise, with both ends of the fade
        {
            Case c;
            c.flag = 0u;
            c.mode = 0u;
            same([c] { seed(c); }, draws<kFn>(kEntry), [] {});
            c.mode = 2u; // any mode but 0 draws the line
            for (const float time : {1.0f, 1.9375f, 0.0625f, 1.875f})
            {
                c.time = time;
                line(c, 2.0f);
            }
            c.hit = 1u; // the other block: it fades out at 4
            c.time = 3.9375f;
            line(c, 4.0f);
        }
        { // the game word set, a mode above 1
            Case c;
            c.mode = 2u;
            same([c] { seed(c); }, draws<kFn>(kEntry), [] {});
        }
        // the two squares: frame 5 of the sheet, frame 16, and a time past the life (frame -6)
        squares(10.5f, 0.25f, 0.25f);
        squares(0.0f, 0.0f, 1.0f);
        squares(22.5f, -0.5f, -0.25f);

        // the beam
        Case still;
        beam(still, false, Drawn::kYes, 10.0f);
        Case marked = still;
        marked.steered = 1u; // an earlier steering leaves it thin
        beam(marked, false, Drawn::kYes, 1.0f);
        for (const float time : {1.9375f, 0.0625f})
        {
            Case fading = still;
            fading.time = time;
            beam(fading, false, Drawn::kYes, 10.0f);
        }
        { // a side vector not longer than 1 (30 * 0.01, and exactly 4 * 0.25)
            Case flat = still;
            flat.height = 0.01f;
            beam(flat, false, Drawn::kNo, 10.0f);
            flat.tailZ = 3004.0f;
            flat.height = 0.25f;
            beam(flat, false, Drawn::kNo, 10.0f);
            flat.height = 0.5f;
            beam(flat, false, Drawn::kYes, 10.0f);
        }
        { // the camera range: both ends farther than 2000 are not drawn, one end within it is
            Case far = still;
            far.height = 3000.0f;
            beam(far, false, Drawn::kNo, 10.0f);
            far.height = 1900.0f;
            far.tailZ = 4000.0f; // the head within, the tail beyond
            beam(far, false, Drawn::kYes, 10.0f);
            far.height = 1200.0f;
            far.cameraZ = 5000.0f; // the head beyond
            far.tailZ = 3500.0f;
            beam(far, false, Drawn::kYes, 10.0f);
            far.tailZ = 3400.0f; // the tail at exactly 2000
            beam(far, false, Drawn::kYes, 10.0f);
            far.tailZ = 3390.0f;
            beam(far, false, Drawn::kNo, 10.0f);
        }
        { // the move without a target: head from the matrix, tail = head + 30 along z
            Case moving = still;
            moving.follow = 1u;
            beam(moving, false, Drawn::kYes, 10.0f);
            moving.owner = 1u;
            moving.start = 1.0f;
            moving.delay = 0.5f; // not yet
            beam(moving, false, Drawn::kYes, 10.0f);
            moving.delay = 1.0f; // equal to the start time: steering
            moving.targetY = 30.0f;
            beam(moving, true, Drawn::kYes, 1.0f);
            moving.targetY = -30.0f;
            beam(moving, true, Drawn::kYes, 1.0f);
            moving.targetY = 40.0f; // outside the cone
            beam(moving, false, Drawn::kYes, 10.0f);
            moving.targetY = 30.0f;
            moving.delay = 0.5f;
            moving.hit = 1u; // a slot result overrides the delay and takes the other block
            beam(moving, true, Drawn::kYes, 1.0f, 4.0f);
            moving.owner = 0u; // no target pointer
            beam(moving, false, Drawn::kYes, 10.0f, 4.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW221FlashBeam);
}
GA2_END_DISC_NS
#endif
