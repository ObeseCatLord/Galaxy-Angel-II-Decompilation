// orig zettai 0x001ae730, mugen-2 0x001b01d0; cluster C07044
// t221: the draw routine of a clipped beam effect with an animated model.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t221_clip.h"

#include <bit>
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    namespace pairvu = ::ga2::vu0;

    inline uint32_t pairBeamWord448() { return Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213))); }

    // The thickness by the time self+0x84: (time - 4.9) / 0.1 * 15 after 4.9, time / 0.1 * 15 before 0.1, else 15; not
    // below 0.
    float pairBeamThickness221(uint32_t shot)
    {
        const float start = t221clip::bits(0x409cccccu);
        const float span = t221clip::bits(0x3dccccccu);
        const float time = at<float>(shot + 0x24u);
        float thickness = 15.0f;
        if (start < time)
            thickness = ::ga2::fdivS(time - start, span) * thickness;
        else if (time < span)
            thickness = ::ga2::fdivS(time, span) * thickness;
        if (thickness <= 0.0f)
            thickness = 0.0f;
        return thickness;
    }

    // The beam from self+0x6c to self+0x78 around the object *(self+0x8c). It is not cut, and both cut flags (self+0xa8
    // / self+0xac) are cleared, only when the flag word is 0 and then 5. False when the plane hides it all.
    bool pairBeamDraw221(uint32_t sp, uint32_t shot)
    {
        constexpr t221clip::Shot kShot = {0xcu, 0x18u, 0x2cu, 0x190u, 0x48u, 0x50u};
        const float value = pairBeamThickness221(shot);
        const auto thickness = [value] { return value; };
        t221clip::sides(sp, shot, kShot, thickness);
        t221clip::copyUv(sp, kData_Tbl_PairBeamUv_t221);
        t221clip::texture(0x584u, 4u);

        const bool planar = pairBeamWord448() != 0u || pairBeamWord448() != 5u;
        const auto space = [] { return pairBeamWord448() != 0u; };
        if (!planar)
            t221clip::uncut(shot, kShot);
        else if (!t221clip::cut(sp, shot, kShot, kData_Mtx_ClipView_t221, space))
            return false;
        t221clip::body(sp, shot, kShot, thickness, 0x584u, 0x8cu, space);
        return true;
    }

    // Copies the four quadwords at `source` to `destination` (lq / sq: the low four address bits are ignored).
    void pairBeamCopy221(uint32_t source, uint32_t destination)
    {
        __m128i rows[4];
        for (uint32_t i = 0; i < 4u; ++i)
            rows[i] = ::ga2::load128(source + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(destination + 0x10u * i, rows[i]);
    }

    // The matrix at `matrix` with its translation dropped, turned into its inverse rotation: the three columns become the
    // rows (their w lanes 0), and the fourth row is (0, 0, 0, w).
    void pairBeamInvert221(uint32_t matrix)
    {
        for (uint32_t i = 3u; i-- != 0u;)
            at<uint32_t>(matrix + 0x30u + 4u * i) = 0u;
        uint32_t rows[3][4];
        for (uint32_t row = 0; row < 3u; ++row)
            for (uint32_t lane = 0; lane < 4u; ++lane)
                rows[row][lane] = at<uint32_t>(matrix + 0x10u * row + 4u * lane);

        pairvu::Vec vf4 = pairvu::lqc2(matrix + 0x30u);
        const pairvu::Vec vf5 = vf4;
        vf4 = pairvu::sub<pairvu::XYZ>(vf4, vf4, vf4);
        const pairvu::Vec vf9 = vf4;
        uint32_t cleared[4];
        _mm_storeu_si128(reinterpret_cast<__m128i *>(cleared), pairvu::qmfc2(vf4));

        uint32_t columns[3][4];
        for (uint32_t column = 0; column < 3u; ++column)
        {
            for (uint32_t row = 0; row < 3u; ++row)
                columns[column][row] = rows[row][column];
            columns[column][3] = cleared[column];
        }
        const auto vector = [&columns](uint32_t column) {
            return pairvu::qmtc2(_mm_loadu_si128(reinterpret_cast<const __m128i *>(columns[column])));
        };
        const pairvu::Vec vf6 = vector(0u);
        const pairvu::Vec vf7 = vector(1u);
        const pairvu::Vec vf8 = vector(2u);
        pairvu::Vec acc = pairvu::mula<pairvu::XYZ>(pairvu::acc(), vf6, pairvu::bc<0>(vf5));
        acc = pairvu::madda<pairvu::XYZ>(acc, vf7, pairvu::bc<1>(vf5));
        vf4 = pairvu::madd<pairvu::XYZ>(vf4, acc, vf8, pairvu::bc<2>(vf5));
        vf4 = pairvu::sub<pairvu::XYZ>(vf4, vf9, vf4);
        pairvu::set(4, vf4);
        pairvu::set(5, vf5);
        pairvu::set(6, vf6);
        pairvu::set(7, vf7);
        pairvu::set(8, vf8);
        pairvu::set(9, vf9);
        pairvu::setAcc(acc);
        for (uint32_t column = 0; column < 3u; ++column)
            ::ga2::store128(matrix + 0x10u * column, _mm_loadu_si128(reinterpret_cast<const __m128i *>(columns[column])));
        pairvu::sqc2(matrix + 0x30u, vf4);
    }

    // One part of the model: its matrix is the camera's inverse rotation (sp+0x210) scaled by the part's scale
    // (*(node+0xc) + 0x30) and placed at *(node+4) + 0xa0, and is stored to *(node+4) + 0x70.
    void pairBeamPart221(uint32_t sp, uint32_t node)
    {
        const uint32_t work = sp + 0x1d0u;
        const uint32_t scales = sp + 0x250u;
        pairBeamCopy221(sp + 0x210u, work);
        t213vu::identity(scales);
        const uint32_t data = at<uint32_t>(node + 4u);
        const uint32_t base = at<uint32_t>(node + 0xcu);
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const uint32_t diagonal = scales + 0x14u * i;
            at<float>(diagonal) = at<float>(diagonal) * at<float>(base + 0x30u + 4u * i);
            at<float>(work + 0x30u + 4u * i) = at<float>(data + 0xa0u + 4u * i);
        }
        t213vu::transform(work, scales, work, 4u);
        pairBeamCopy221(work, at<uint32_t>(node + 4u) + 0x70u);
    }

    // The model of the kind self+0xa0 (nothing for kind 2 or with the flag word 0), from the records at self+0x64: the
    // clump's frame is updated, the parts whose flag bit 0 is clear are turned to the camera, and the atomics rendered.
    void pairBeamModel221(uint32_t sp, uint32_t shot)
    {
        if (at<uint32_t>(shot + 0x40u) == 2u)
            return;
        if (pairBeamWord448() == 0u)
            return;
        const uint32_t records = shot + 4u;
        const uint32_t updated = at<uint32_t>(records + (at<uint32_t>(shot + 0x40u) << 2u));
        (void)EffectModelClumpUpdateFrame(t221clip::word(at<uint32_t>(updated)), gptr<float>(updated + 0x10u));

        const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
        const uint32_t table = at<uint32_t>(system + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(game));
        const uint32_t camera = at<uint32_t>(table + (index << 2u));
        pairBeamCopy221(camera + 0x60u, sp + 0x1d0u);
        pairBeamCopy221(camera + 0x20u, sp + 0x210u);
        pairBeamInvert221(sp + 0x210u);

        uint32_t kind = at<uint32_t>(shot + 0x40u);
        const uint32_t first = at<uint32_t>(records + (kind << 2u));
        const uint32_t animation = at<uint32_t>(first + 4u);
        int32_t parts = at<uint16_t>(animation + 8u);
        uint32_t node = at<uint32_t>(first + 8u);
        if (parts != 0)
        {
            int32_t done = 0;
            do
            {
                if ((at<uint32_t>(at<uint32_t>(node + 0xcu)) & 1u) == 0u)
                {
                    pairBeamPart221(sp, node);
                    node = at<uint32_t>(node + 0x18u);
                    kind = at<uint32_t>(shot + 0x40u);
                }
                else
                {
                    node = at<uint32_t>(node + 0x18u);
                }
                ++done;
                parts = at<uint16_t>(at<uint32_t>(at<uint32_t>(records + (kind << 2u)) + 4u) + 8u);
            } while (done < parts);
        }

        const uint32_t list = at<uint32_t>(records + (kind << 2u));
        const uint32_t clump = at<uint32_t>(list);
        int32_t count = static_cast<int32_t>(at<uint32_t>(clump + 0x1cu));
        uint32_t atomic = at<uint32_t>(list + 8u);
        if (count > 0)
        {
            do
            {
                (void)AxlAtomicRender(t221clip::word(at<uint32_t>(atomic)));
                --count;
                atomic = at<uint32_t>(atomic + 0x18u);
            } while (count != 0);
        }
    }
}

// The effect at self+0x60. While self+0x9c is set the beam is drawn: from self+0x6c to self+0x78 around the object
// *(self+0x8c), cut at a plane (as C07178 does; nothing more is drawn, the model included, when both ends are on the cut
// side). Then the model of the kind self+0xa0 is drawn. Returns 1.
// Frame 0x300: matrix +0, the beam's work +0x40..+0x1cf, part matrix +0x1d0, camera +0x210, scales +0x250; s0..s7, fp
// +0x290, ra +0x2d8, f20..f22 +0x2e0.
int32_t Game_DrawClippedPairBeamEffect_C07044(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x300u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 0x290u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x2d0u, 30u);
    w114::save(frame, 0x2d8u, w114::kRa);
    for (unsigned i = 0; i < 3u; ++i)
        ::ga2::store<uint32_t>(frame.addr() + 0x2e0u + 8u * i, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20u + i]));
    const uint32_t sp = frame.addr();
    const uint32_t shot = self.addr + 0x60u;

    t221clip::state(sp);
    if (at<uint32_t>(shot + 0x3cu) == 0u || pairBeamDraw221(sp, shot))
        pairBeamModel221(sp, shot);
    t221clip::restore();
    return 1;
}
GA2_END_DISC_NS
#endif
