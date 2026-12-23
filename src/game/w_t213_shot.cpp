// t213: the draw routine of the shot effect (C03147 creates it).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t213.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

namespace
{
    inline float shotBits213(uint32_t v) { return std::bit_cast<float>(v); }
    inline uint64_t shotWord213(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // Four lq then four sq.
    void shotCopyMatrix213(uint32_t from, uint32_t to)
    {
        __m128i rows[4];
        for (uint32_t i = 0; i < 4u; ++i)
            rows[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(to + 0x10u * i, rows[i]);
    }

    // The matrix at `matrix` with its translation already zero replaced by its inverse: the 3x3 part transposed
    // (pextlw/pextuw/pcpyld) and the translation minus the transposed rows times the old translation.
    void shotInverse213(uint32_t matrix)
    {
        const __m128i t0 = ::ga2::load128(matrix);
        const __m128i t1 = ::ga2::load128(matrix + 0x10u);
        const __m128i t2 = ::ga2::load128(matrix + 0x20u);
        vu::Vec vf4 = vu::lqc2(matrix + 0x30u);
        const vu::Vec vf5 = vf4;
        vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf4);
        const vu::Vec vf9 = vf4;
        const __m128i t3 = vu::qmfc2(vf4);
        const __m128i t4 = _mm_unpacklo_epi32(t0, t1);
        const __m128i t5 = _mm_unpackhi_epi32(t0, t1);
        const __m128i t6 = _mm_unpacklo_epi32(t2, t3);
        const __m128i t7 = _mm_unpackhi_epi32(t2, t3);
        const __m128i row0 = _mm_unpacklo_epi64(t4, t6);
        const __m128i row1 = _mm_unpackhi_epi64(t4, t6);
        const __m128i row2 = _mm_unpacklo_epi64(t5, t7);
        const vu::Vec vf6 = vu::qmtc2(row0);
        const vu::Vec vf7 = vu::qmtc2(row1);
        const vu::Vec vf8 = vu::qmtc2(row2);
        vu::Vec acc = vu::mula<vu::XYZ>(vu::acc(), vf6, vu::bc<0>(vf5));
        acc = vu::madda<vu::XYZ>(acc, vf7, vu::bc<1>(vf5));
        vf4 = vu::madd<vu::XYZ>(vf4, acc, vf8, vu::bc<2>(vf5));
        vf4 = vu::sub<vu::XYZ>(vf4, vf9, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
        ::ga2::store128(matrix, row0);
        ::ga2::store128(matrix + 0x10u, row1);
        ::ga2::store128(matrix + 0x20u, row2);
        vu::sqc2(matrix + 0x30u, vf4);
    }

    // AxlAtomicRender of the `count` nodes of the model's list (+0x18 links); count from the model's clump.
    void shotRender213(uint32_t model)
    {
        int32_t count = static_cast<int32_t>(at<uint32_t>(at<uint32_t>(model) + 0x1cu));
        uint32_t node = at<uint32_t>(model + 8u);
        if (count <= 0)
            return;
        do
        {
            (void)AxlAtomicRender(shotWord213(at<uint32_t>(node)));
            --count;
            node = at<uint32_t>(node + 0x18u);
        } while (count != 0);
    }

    // Places the second model (self+0x68), if there is one: the offset self+0xd0 stretched by 25 times self+0x124,
    // added to self+0x80.
    void shotPlaceSecond213(uint32_t sp, uint32_t shot)
    {
        if (at<uint32_t>(shot + 8u) != 0u)
        {
            t213vu::identity(at<uint32_t>(shot + 8u) + 0x10u);
            const __m128i offset = ::ga2::load128(shot + 0x70u);
            ::ga2::setGpr128(25, offset);
            ::ga2::store128(sp, offset);
            const float length = at<float>(shot + 0xc4u) * shotBits213(0x41c80000u);
            vu::Vec vf4 = vu::lqc2(sp);
            vu::Vec vf5 = vu::qmtc2AfterMfc1(length, 25u);
            ::ga2::setGpr128(25, vu::qmfc2(vf5));
            vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<0>(vf5));
            vu::set(4, vf4);
            vu::sqc2(sp, vf4);
            vf4 = vu::lqc2(sp);
            vf5 = vu::lqc2(shot + 0x20u);
            vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::sqc2(sp, vf4);
            const uint32_t target = at<uint32_t>(shot + 8u) + 0x10u;
            sceVu0TransMatrix(gptr<float>(target), gptr<float>(target), gptr<float>(sp));
            const uint32_t placed = at<uint32_t>(shot + 0xccu);
            const uint32_t second = at<uint32_t>(shot + 8u);
            if (placed == 0u)
            {
                const float unit = shotBits213(0x3a83126eu);
                const float x = at<float>(second + 0x40u) * unit;
                const float z = at<float>(second + 0x48u) * unit;
                at<float>(second + 0x44u) = 0.0f;
                at<float>(second + 0x40u) = x;
                at<float>(second + 0x48u) = z;
            }
            EffectModelAnimUpdate(gptr<void>(second), 0.0f);
            Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(shot + 8u)));
        }
    }

    // Draws the two models; `cameraIndex(game)` gives the camera in use.
    template <typename CameraIndex> void shotDraw213(uint32_t sp, uint32_t shot, CameraIndex cameraIndex)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        (void)Gs_SetAlphaPreset(0u, 1u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(shotWord213(at<uint32_t>(kData_Word_RenderTexture_t213)));
        t213vu::identity(sp + 0x10u);
        AxlAddMatrix(1u, gptr<float>(sp + 0x10u));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_SetFlag(4);
        Axl_SetFlag(2);

        if (at<float>(kData_Float_ShotDetail_t213) < 2.0f)
        {
            const uint32_t model = at<uint32_t>(shot + 4u);
            (void)EffectModelClumpUpdateFrame(shotWord213(at<uint32_t>(model)), gptr<float>(model + 0x10u));
            shotRender213(at<uint32_t>(shot + 4u));
        }

        const uint32_t second = at<uint32_t>(shot + 8u);
        if (second != 0u)
        {
            (void)EffectModelClumpUpdateFrame(shotWord213(at<uint32_t>(second)), gptr<float>(second + 0x10u));
            const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
            const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
            const uint32_t index = cameraIndex(game);
            const uint32_t camera = at<uint32_t>(at<uint32_t>(system + 0xcu) + (index << 2u));
            const uint32_t node = sp + 0x50u;
            const uint32_t inverse = sp + 0x90u;
            shotCopyMatrix213(camera + 0x60u, node);
            shotCopyMatrix213(camera + 0x20u, inverse);
            for (uint32_t i = 3u; i-- > 0u;)
                at<uint32_t>(inverse + 0x30u + 4u * i) = 0u;
            shotInverse213(inverse);

            const uint32_t model = at<uint32_t>(shot + 8u);
            uint32_t part = at<uint32_t>(model + 8u);
            if (at<uint16_t>(at<uint32_t>(model + 4u) + 8u) != 0u)
            {
                int32_t done = 0;
                const uint32_t scales = sp + 0xd0u;
                for (;;)
                {
                    if ((at<uint32_t>(at<uint32_t>(part + 0xcu)) & 1u) == 0u)
                    {
                        shotCopyMatrix213(inverse, node);
                        t213vu::identity(scales);
                        const uint32_t data = at<uint32_t>(part + 4u);
                        const uint32_t sizes = at<uint32_t>(part + 0xcu);
                        const float size = at<float>(shot + 0xc0u);
                        const uint32_t placed = at<uint32_t>(shot + 0xccu);
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            const uint32_t diagonal = scales + 0x14u * k;
                            float value = at<float>(diagonal) * (at<float>(sizes + 0x30u + 4u * k) * size);
                            at<float>(diagonal) = value;
                            if (placed == 0u)
                            {
                                value = value * shotBits213(0x3a83126eu);
                                at<float>(diagonal) = value;
                            }
                            at<uint32_t>(node + 0x30u + 4u * k) = at<uint32_t>(data + 0xa0u + 4u * k);
                        }
                        t213vu::transform(node, scales, node, 4u);
                        shotCopyMatrix213(node, at<uint32_t>(part + 4u) + 0x70u);
                    }
                    part = at<uint32_t>(part + 0x18u);
                    ++done;
                    const uint32_t list = at<uint32_t>(at<uint32_t>(shot + 8u) + 4u);
                    if (!(done < static_cast<int32_t>(at<uint16_t>(list + 8u))))
                        break;
                }
            }
            shotRender213(at<uint32_t>(shot + 8u));
        }

        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001db8e8, eigou-1 0x001e3270, eigou-2 0x001dc480; cluster C03145
// Draws the shot effect: its two models (self+0x64 and self+0x68) with the camera matrix at self+0xb0. Nothing is done
// (returns 1) while self+0x104 is 0 and the game's flag word too, while 0 < self+0x70, or while self+0x120 is 0.
// Once per value of the flag word (kept at self+0x12c) the models are placed; then they are drawn, and each node of the
// second model's hierarchy gets a matrix of the camera's inverted rotation, scaled by the node's sizes times
// self+0x120 (and 0.001 while the flag word is 0). Returns 1.
// Frame 0x140: offset +0, identity +0x10, node matrix +0x50, inverse camera +0x90, scale matrix +0xd0; s0..s3 +0x110,
// ra +0x130, f20 +0x138.
int32_t Game_DrawShotEffect_C03145(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x140u);
    for (unsigned i = 0; i < 4u; ++i)
        w114::save(frame, 0x110u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x130u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x138u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t sp = frame.addr();
    const uint32_t base = self.addr;
    const uint32_t shot = base + 0x60u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCameraIndex = 0x4f0u;
#else
    constexpr uint32_t kCameraIndex = 0x450u;
#endif
    const auto flagWord = [] { return at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + kCameraIndex); };

    if (at<uint32_t>(shot + 0xa4u) == 0u && flagWord() == 0u)
        return 1;
    if (0.0f < at<float>(shot + 0x10u))
        return 1;
    if (at<float>(shot + 0xc0u) == 0.0f)
        return 1;

    if (at<uint32_t>(base + 0x12cu) != flagWord())
    {
        t213vu::identity(at<uint32_t>(shot + 4u) + 0x10u);
        const uint32_t state = flagWord();
        at<uint32_t>(shot + 0xccu) = state;
        const float unit = shotBits213(0x3a83126eu);
        const uint32_t camera = base + 0xb0u;
        const uint32_t first = at<uint32_t>(shot + 4u);
        if (state == 0u)
        {
            at<float>(first + 0x38u) = unit;
            at<float>(first + 0x10u) = unit;
            at<float>(first + 0x24u) = unit;
            at<float>(first + 0x38u) = at<float>(shot + 0xc0u) * unit;
            t213vu::transform(camera, first + 0x10u, first + 0x10u, 4u);
            const float px = at<float>(shot + 0x20u) * unit;
            const uint32_t model = at<uint32_t>(shot + 4u);
            at<float>(model + 0x44u) = 0.0f;
            at<float>(model + 0x40u) = px;
            at<float>(model + 0x48u) = at<float>(shot + 0x28u) * unit;
        }
        else
        {
            at<float>(first + 0x38u) = at<float>(first + 0x38u) * at<float>(shot + 0xc0u);
            t213vu::transform(camera, first + 0x10u, first + 0x10u, 4u);
            const uint32_t target = at<uint32_t>(shot + 4u) + 0x10u;
            sceVu0TransMatrix(gptr<float>(target), gptr<float>(target), gptr<float>(base + 0x80u));
        }
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(shot + 4u)), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(shot + 4u)));

        shotPlaceSecond213(sp, shot);
    }

    shotDraw213(sp, shot, [](uint32_t game) { return at<uint32_t>(game + kCameraIndex); });
    return 1;
}
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001b4710, mugen-2 0x001b61b0; cluster C07080
// The shot effect of zettai and mugen-2: C03145 with the game's flag word read by Game_GetWord448 and all three
// diagonals of the first model's matrix scaled by self+0x120. Returns 1.
// Frame 0x150: as C03145; s0..s4 +0x110, ra +0x138, f20 +0x140.
int32_t Game_DrawShotEffect_C07080(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x150u);
    for (unsigned i = 0; i < 5u; ++i)
        w114::save(frame, 0x110u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x138u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x140u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t sp = frame.addr();
    const uint32_t base = self.addr;
    const uint32_t shot = base + 0x60u;
    const auto flagWord = [] { return Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213))); };

    if (at<uint32_t>(shot + 0xa4u) == 0u && flagWord() == 0u)
        return 1;
    if (0.0f < at<float>(shot + 0x10u))
        return 1;
    if (at<float>(shot + 0xc0u) == 0.0f)
        return 1;

    const uint32_t now = flagWord();
    if (at<uint32_t>(base + 0x12cu) != now)
    {
        t213vu::identity(at<uint32_t>(shot + 4u) + 0x10u);
        const uint32_t state = flagWord();
        at<uint32_t>(shot + 0xccu) = state;
        const float unit = shotBits213(0x3a83126eu);
        const uint32_t camera = base + 0xb0u;
        const uint32_t first = at<uint32_t>(shot + 4u);
        if (state == 0u)
        {
            at<float>(first + 0x10u) = unit;
            at<float>(first + 0x24u) = unit;
            at<float>(first + 0x38u) = unit;
            for (uint32_t k = 0; k < 3u; ++k)
                at<float>(first + 0x10u + 0x14u * k) = at<float>(shot + 0xc0u) * unit;
            t213vu::transform(camera, first + 0x10u, first + 0x10u, 4u);
            const float px = at<float>(shot + 0x20u) * unit;
            const uint32_t model = at<uint32_t>(shot + 4u);
            at<float>(model + 0x44u) = 0.0f;
            at<float>(model + 0x40u) = px;
            at<float>(model + 0x48u) = at<float>(shot + 0x28u) * unit;
        }
        else
        {
            for (uint32_t k = 0; k < 3u; ++k)
            {
                const uint32_t diagonal = first + 0x10u + 0x14u * k;
                at<float>(diagonal) = at<float>(diagonal) * at<float>(shot + 0xc0u);
            }
            t213vu::transform(camera, first + 0x10u, first + 0x10u, 4u);
            const uint32_t target = at<uint32_t>(shot + 4u) + 0x10u;
            sceVu0TransMatrix(gptr<float>(target), gptr<float>(target), gptr<float>(base + 0x80u));
        }
        EffectModelAnimUpdate(gptr<void>(at<uint32_t>(shot + 4u)), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(shot + 4u)));
        shotPlaceSecond213(sp, shot);
    }

    shotDraw213(sp, shot, [](uint32_t game) { return Game_GetWord448(gptr<void>(game)); });
    return 1;
}
#endif
GA2_END_DISC_NS
