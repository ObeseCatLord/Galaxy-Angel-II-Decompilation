// t221: what the three draw routines of the clipped beam effect share (C07178, C07044 and C03182). Their frames have
// the same layout from +0x40 to +0x1c0: sides +0x40..+0x70, the object's point +0x80, quaternion +0x90, turn matrix
// +0xa0, E / F +0xe0 / +0xf0, the four corners +0x100 (12 bytes apart), uv pairs +0x130, plane +0x150, matrix +0x160,
// ends +0x1a0 / +0x1b0, H +0x1c0. The members of the shot differ between the three.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t213.h"
#include "ga2/data_addr_wave_t221.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "game/w_t213_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t221clip
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::gptr;

    // Offsets in the shot: the start and end points, the pointer to the object the beam belongs to, the offset of that
    // object's axis, the two cut flags (the end's flag is 4 after the start's) and the crossing point.
    struct Shot
    {
        uint32_t start, end, object, axis, cutStart, crossing;
    };

    inline float bits(uint32_t v) { return std::bit_cast<float>(v); }
    inline uint64_t word(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // Alpha preset 1, depth test without writes, the identity matrix at `matrix` and the render texture.
    inline void state(uint32_t matrix)
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        t213vu::identity(matrix);
        AxlAddMatrix(1u, gptr<float>(matrix));
        (void)Axl_SetRenderParam7_C04746(word(at<uint32_t>(kData_Word_RenderTexture_t213)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_SetFlag(2);
        Axl_SetFlag(4);
    }

    // The alpha preset and Z state put back at the end.
    inline void restore()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }

    // mfc1 t9 / qmtc2 t9, vf5 / vmulx.xyzw / sqc2: all four lanes of the quadword at `source` times `factor`.
    inline void scaleAll(uint32_t source, float factor, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = vu::qmtc2AfterMfc1(factor, 25u);
        t35vu::setGprLow(25, vu::bits(factor));
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<0>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

    // vmul.xyzw, the three adds into x and qmfc2 t9: the four-component dot product.
    inline float dot4(uint32_t first, uint32_t second)
    {
        vu::Vec vf4 = vu::lqc2(first);
        const vu::Vec vf5 = vu::lqc2(second);
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<3>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        return vu::lane<vu::x>(vf4);
    }

    // The side vectors of the beam: the point of the object (at sp+0x80) turned by +45 and -45 degrees about the
    // object's axis, and their opposites (+0x40..+0x70), then scaled by half the thickness; the two turned points times
    // half the thickness times 1.41413 go to +0xe0 and +0xf0. `thickness()` is asked after the calls.
    template <typename Thickness> void sides(uint32_t sp, uint32_t shot, const Shot &members, Thickness thickness)
    {
        const uint32_t point = sp + 0x80u;
        const uint32_t quat = sp + 0x90u;
        const uint32_t turn = sp + 0xa0u;
        Game_CopyQuadFromObjectVfn_C02177(gptr<void>(at<uint32_t>(shot + members.object)), gptr<void>(point));
        Axl_QuatIdentity(gptr<float>(quat));
        t213vu::identity(turn);

        const float negate = -1.0f;
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(at<uint32_t>(shot + members.object) + members.axis),
                            bits(0x3f490fdau));
        Axl_QuatToMatrix(gptr<float>(turn), gptr<float>(quat));
        t213vu::transform(turn, point, sp + 0x40u, 1u);
        scaleAll(sp + 0x40u, negate, sp + 0x50u);
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(at<uint32_t>(shot + members.object) + members.axis),
                            bits(0xbf490fdau));
        Axl_QuatToMatrix(gptr<float>(turn), gptr<float>(quat));
        t213vu::transform(turn, point, sp + 0x60u, 1u);
        scaleAll(sp + 0x60u, negate, sp + 0x70u);

        const float half = thickness() * 0.5f;
        const float wide = half * bits(0x3fb50265u);
        scaleAll(sp + 0x40u, wide, sp + 0xe0u);
        scaleAll(sp + 0x60u, wide, sp + 0xf0u);
        for (uint32_t i = 0; i < 4u; ++i)
            scaleAll(sp + 0x40u + 0x10u * i, half, sp + 0x40u + 0x10u * i);
    }

    // The four uv pairs at `table` to sp+0x130.
    inline void copyUv(uint32_t sp, uint32_t table)
    {
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint64_t>(sp + 0x130u + 8u * i) = at<uint64_t>(table + 8u * i);
    }

    // The uv pairs written in place: the texture from u = `left` to 1.
    inline void writeUv(uint32_t sp, float left)
    {
        const float values[8] = {left, 0.0f, 1.0f, 0.0f, left, 1.0f, 1.0f, 1.0f};
        for (uint32_t i = 0; i < 8u; ++i)
            at<float>(sp + 0x130u + 4u * i) = values[i];
    }

    // The texture *(*(game + list) + slot) with context 0.
    inline void texture(uint32_t list, uint32_t slot)
    {
        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
        (void)Axl_SetRasterTextureState_C04711(word(at<uint32_t>(at<uint32_t>(game + list) + slot)), 0);
    }

    // The quad of the corners at sp+0x100 with the uv pairs at sp+0x130, colour 128, alpha 255. When `space()` says no
    // (asked at every corner) the corner is drawn on the map: (x, 0, z) times 0.001.
    template <typename Space> void quad(uint32_t sp, Space space)
    {
        Axl_BeginPrimitive_C04761(0x13u);
        const float grey = bits(0x43000000u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t corner = sp + 0x100u + 0xcu * i;
            Axl_SetVec2Slot(at<float>(sp + 0x130u + 8u * i), at<float>(sp + 0x134u + 8u * i), 0u);
            Axl_SetVec4(grey, grey, grey, bits(0x437f0000u));
            if (space())
            {
                (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
            }
            else
            {
                const float scale = bits(0x3a83126eu);
                (void)Axl_AddChunkPoint_C04765(at<float>(corner) * scale, 0.0f, at<float>(corner + 8u) * scale);
            }
        }
        (void)Axl_CountAndFlush_C04764();
    }

    // The plane (0, 0, -1, 30) turned by the transpose of the matrix at `matrix`, at sp+0x150; the transpose goes to
    // sp+0x160.
    inline void plane(uint32_t sp, uint32_t matrix)
    {
        const uint32_t equation = sp + 0x150u;
        const uint32_t transposed = sp + 0x160u;
        at<float>(equation + 8u) = -1.0f;
        at<float>(equation + 0xcu) = 30.0f;
        at<uint32_t>(equation) = 0u;
        at<uint32_t>(equation + 4u) = 0u;
        uint32_t words[16];
        for (uint32_t i = 0; i < 16u; ++i)
            words[i] = at<uint32_t>(matrix + 4u * i);
        for (uint32_t row = 0; row < 4u; ++row)
            for (uint32_t column = 0; column < 4u; ++column)
                at<uint32_t>(transposed + 0x10u * row + 4u * column) = words[4u * column + row];
        t213vu::transform(transposed, equation, equation, 1u);
    }

    // The point at `source` as a quadword with w 1.0 at `out`.
    inline void point(uint32_t source, uint32_t out)
    {
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(out + 4u * i) = at<float>(source + 4u * i);
        at<float>(out + 0xcu) = 1.0f;
    }

    // The crossed cap at `centre`: corners centre + F, centre - E, centre + E, centre - F (E at sp+0xe0, F at +0xf0).
    inline void capCorners(uint32_t sp, uint32_t centre)
    {
        const uint32_t corners = sp + 0x100u;
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const float c = at<float>(centre + 4u * i);
            const float e = at<float>(sp + 0xe0u + 4u * i);
            const float f = at<float>(sp + 0xf0u + 4u * i);
            at<float>(corners + 4u * i) = c + f;
            at<float>(corners + 0xcu + 4u * i) = c - e;
            at<float>(corners + 0x18u + 4u * i) = c + e;
            at<float>(corners + 0x24u + 4u * i) = c - f;
        }
    }

    // The cap at the crossing of the segment from p0 to p1 with the plane (the crossing point goes to the shot).
    template <typename Space> void crossingCap(uint32_t sp, uint32_t crossing, uint32_t p0, uint32_t p1, Space space)
    {
        (void)Common_SegmentPlaneIntersect_C00075(gptr<float>(crossing), gptr<const float>(sp + 0x150u),
                                                  gptr<const float>(p0), gptr<const float>(p1));
        capCorners(sp, crossing);
        quad(sp, space);
    }

    // Cuts the beam at the plane. The end's cut flag is stored first (dot of 0 or more); with both dots 0 or more
    // nothing is drawn (false; the start's flag keeps its value). Otherwise the start's flag is stored and a cap is drawn
    // at the crossing point for the end that is cut.
    template <typename Space>
    bool cut(uint32_t sp, uint32_t shot, const Shot &members, uint32_t matrix, Space space)
    {
        plane(sp, matrix);
        const uint32_t equation = sp + 0x150u;
        const uint32_t endPoint = sp + 0x1a0u;
        const uint32_t startPoint = sp + 0x1b0u;
        point(shot + members.end, endPoint);
        point(shot + members.start, startPoint);
        const uint32_t endCut = 0.0f <= dot4(endPoint, equation) ? 1u : 0u;
        at<uint32_t>(shot + members.cutStart + 4u) = endCut;
        const float startDot = dot4(startPoint, equation);
        if (endCut != 0u && 0.0f <= startDot)
            return false;
        at<uint32_t>(shot + members.cutStart) = 0.0f <= startDot ? 1u : 0u;
        if (endCut != 0u)
            crossingCap(sp, shot + members.crossing, startPoint, endPoint, space);
        if (at<uint32_t>(shot + members.cutStart) != 0u)
            crossingCap(sp, shot + members.crossing, endPoint, startPoint, space);
        return true;
    }

    // Both cut flags cleared, the start's first.
    inline void uncut(uint32_t shot, const Shot &members)
    {
        at<uint32_t>(shot + members.cutStart) = 0u;
        at<uint32_t>(shot + members.cutStart + 4u) = 0u;
    }

    // The corners of a half quad at the beam's start: start + P, start + P - H, start + Q, start + Q - H, where H (at
    // sp+0x1c0) is the object's axis times half the thickness.
    inline void halfCorners(uint32_t sp, uint32_t start, uint32_t p, uint32_t q)
    {
        const uint32_t corners = sp + 0x100u;
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const float first = at<float>(start + 4u * i) + at<float>(p + 4u * i);
            const float second = at<float>(start + 4u * i) + at<float>(q + 4u * i);
            const float back = at<float>(sp + 0x1c0u + 4u * i);
            at<float>(corners + 4u * i) = first;
            at<float>(corners + 0xcu + 4u * i) = first - back;
            at<float>(corners + 0x18u + 4u * i) = second;
            at<float>(corners + 0x24u + 4u * i) = second - back;
        }
    }

    // The corners of a strip along the beam between the sides P and Q. An end that was cut is at the crossing point.
    inline void stripCorners(uint32_t sp, uint32_t shot, const Shot &members, uint32_t p, uint32_t q)
    {
        const uint32_t corners = sp + 0x100u;
        for (uint32_t end = 0; end < 2u; ++end)
        {
            const uint32_t flag = at<uint32_t>(shot + members.cutStart + 4u * end);
            const uint32_t from = shot + (flag != 0u ? members.crossing : (end == 0u ? members.start : members.end));
            const uint32_t out = corners + 0x18u * end;
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const float value = at<float>(from + 4u * i);
                at<float>(out + 4u * i) = value + at<float>(p + 4u * i);
                at<float>(out + 0xcu + 4u * i) = value + at<float>(q + 4u * i);
            }
        }
    }

    // What is drawn after the cut: the cap at the start, the two half quads at the start (right half of the texture,
    // sides +0x60/+0x70 first) and the two strips (whole texture, sides +0x40/+0x50 first). `thickness()` is the value
    // the half quads use, asked after the cap; the strips take the texture *(*(game + list) + slot).
    template <typename Thickness, typename Space>
    void body(uint32_t sp, uint32_t shot, const Shot &members, Thickness thickness, uint32_t list, uint32_t slot,
              Space space)
    {
        capCorners(sp, shot + members.start);
        quad(sp, space);

        scaleAll(at<uint32_t>(shot + members.object) + members.axis, thickness() * 0.5f, sp + 0x1c0u);
        halfCorners(sp, shot + members.start, sp + 0x60u, sp + 0x70u);
        writeUv(sp, 0.5f);
        quad(sp, space);
        halfCorners(sp, shot + members.start, sp + 0x40u, sp + 0x50u);
        quad(sp, space);

        writeUv(sp, 0.0f);
        stripCorners(sp, shot, members, sp + 0x40u, sp + 0x50u);
        texture(list, slot);
        quad(sp, space);
        stripCorners(sp, shot, members, sp + 0x60u, sp + 0x70u);
        quad(sp, space);
    }
}
GA2_END_DISC_NS
