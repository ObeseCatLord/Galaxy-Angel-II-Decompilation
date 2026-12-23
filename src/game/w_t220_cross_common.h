// t220: what the two cross beam draw routines (C03064, C03094) share: the turned offsets, the plane test against the
// global basis matrix, the corners and the textured strips. Names are descriptive.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t220.h"
#include "ga2/fpu.h"
#include "game/w_t213_vu.h"
#include "game/w_t214_common.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w220x
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x4f0u;
#else
    constexpr uint32_t kIndex = 0x450u;
#endif

    // Where a routine keeps the beam in the effect's block at self+0x60, and how much higher than the offsets below its
    // frame has everything from +0xe0 up.
    struct Layout
    {
        uint32_t start, end, owner, startSide, endSide, hit, shift;
    };

    // Frame offsets below +0xe0: the matrix product of the turn and the four turned offsets.
    constexpr uint32_t kEndTurned = 0x40u, kEndTurnedBack = 0x50u, kSideTurned = 0x60u, kSideTurnedBack = 0x70u;
    constexpr uint32_t kBase = 0x80u, kQuat = 0x90u, kTurn = 0xa0u;
    // From +0xe0 up (plus Layout::shift): the diagonals, the corners, the texture coordinates, the plane, the transposed
    // basis, the two ends as points and the side offset of the bands.
    constexpr uint32_t kDiagonalA = 0xe0u, kDiagonalB = 0xf0u, kCorners = 0x100u, kUv = 0x130u, kPlane = 0x150u,
                       kBasis = 0x160u, kEndVec = 0x1a0u, kStartVec = 0x1b0u, kSide = 0x1c0u;

    inline uint32_t game() { return load<uint32_t>(kData_Ptr_Game_t220); }

    inline void copyWord(uint32_t to, uint32_t from) { store<float>(to, load<float>(from)); }

    inline void putVec(uint32_t at, float x, float y, float z)
    {
        store<float>(at, x);
        store<float>(at + 4u, y);
        store<float>(at + 8u, z);
    }

    // The quadword at `source` times `factor` in all four lanes, to `destination`.
    inline void scale4(uint32_t source, float factor, uint32_t destination)
    {
        namespace vu = ::ga2::vu0;
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = vu::qmtc2AfterMfc1(factor, 25u);
        t35vu::setGprLow(25, vu::bits(factor));
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<0>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

    // vmul.xyzw, then y, z and w added into x.
    inline float dot4(uint32_t first, uint32_t second)
    {
        namespace vu = ::ga2::vu0;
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

    // The base point turned by `angle` about the axis, and the negation of the result.
    inline void turnBase(uint32_t sp, uint32_t axis, float angle, uint32_t turned, uint32_t back)
    {
        Axl_AxisAngleToQuat(gptr<float>(sp + kQuat), gptr<float>(axis), angle);
        Axl_QuatToMatrix(gptr<float>(sp + kTurn), gptr<float>(sp + kQuat));
        t213vu::transform(sp + kTurn, sp + kBase, sp + turned, 1u);
        scale4(sp + turned, -1.0f, sp + back);
    }

    // The owner's point (C02177) into the frame, the quaternion and the matrix of the turn set to the identity.
    inline void startOffsets(uint32_t sp, uint32_t state, const Layout &at)
    {
        (void)Game_CopyQuadFromObjectVfn_C02177(gptr<void>(load<uint32_t>(state + at.owner)), gptr<void>(sp + kBase));
        Axl_QuatIdentity(gptr<float>(sp + kQuat));
        t213vu::identity(sp + kTurn);
    }

    // The point turned by +/- 45 degrees about the axis of each turn; `axis` is asked again for the second one.
    template <class Axis>
    inline void turnBoth(uint32_t sp, Axis axis)
    {
        turnBase(sp, axis(), w214::fb(0x3f490fdau), kEndTurned, kEndTurnedBack);
        turnBase(sp, axis(), w214::fb(0xbf490fdau), kSideTurned, kSideTurnedBack);
    }

    // The plane (0, 0, -1, 30) taken through the transpose of the global basis matrix, at frame +0x150.
    inline void buildPlane(uint32_t sp, const Layout &at)
    {
        const uint32_t plane = sp + kPlane + at.shift, basis = sp + kBasis + at.shift;
        store<float>(plane + 8u, -1.0f);
        store<float>(plane + 0xcu, 30.0f);
        store<uint32_t>(plane, 0u);
        store<uint32_t>(plane + 4u, 0u);
        const __m128i row0 = ::ga2::load128(kData_Matrix_2cefe0);
        const __m128i row1 = ::ga2::load128(kData_Matrix_2cefe0 + 0x10u);
        const __m128i row2 = ::ga2::load128(kData_Matrix_2cefe0 + 0x20u);
        const __m128i row3 = ::ga2::load128(kData_Matrix_2cefe0 + 0x30u);
        const __m128i low01 = _mm_unpacklo_epi32(row0, row1), high01 = _mm_unpackhi_epi32(row0, row1);
        const __m128i low23 = _mm_unpacklo_epi32(row2, row3), high23 = _mm_unpackhi_epi32(row2, row3);
        ::ga2::store128(basis, _mm_unpacklo_epi64(low01, low23));
        ::ga2::store128(basis + 0x10u, _mm_unpackhi_epi64(low01, low23));
        ::ga2::store128(basis + 0x20u, _mm_unpacklo_epi64(high01, high23));
        ::ga2::store128(basis + 0x30u, _mm_unpackhi_epi64(high01, high23));
        t213vu::transform(basis, plane, plane, 1u);
    }

    // The point at `at` with w = 1.
    inline void homogeneous(uint32_t to, uint32_t at)
    {
        copyWord(to, at);
        copyWord(to + 4u, at + 4u);
        const float z = load<float>(at + 8u);
        store<float>(to + 0xcu, 1.0f);
        store<float>(to + 8u, z);
    }

    // Which side of the plane each end is on (Layout endSide, startSide). False when nothing of the beam is to be
    // drawn: both on the non-negative side.
    inline bool classifyEnds(uint32_t sp, uint32_t state, const Layout &at)
    {
        buildPlane(sp, at);
        const uint32_t plane = sp + kPlane + at.shift;
        const uint32_t endVec = sp + kEndVec + at.shift, startVec = sp + kStartVec + at.shift;
        homogeneous(endVec, state + at.end);
        homogeneous(startVec, state + at.start);
        const float endDot = dot4(endVec, plane);
        store<uint32_t>(state + at.endSide, 0.0f <= endDot ? 1u : 0u);
        const float startDot = dot4(startVec, plane);
        if (load<uint32_t>(state + at.endSide) != 0u && 0.0f <= startDot)
            return false;
        store<uint32_t>(state + at.startSide, 0.0f <= startDot ? 1u : 0u);
        return true;
    }

    // The crossing of the segment from `from` to `to` with the plane, into Layout::hit.
    inline void clip(uint32_t sp, uint32_t state, const Layout &at, uint32_t from, uint32_t to)
    {
        (void)Common_SegmentPlaneIntersect_C00075(
            gptr<float>(state + at.hit), gptr<const float>(sp + kPlane + at.shift),
            gptr<const float>(sp + from + at.shift), gptr<const float>(sp + to + at.shift));
    }

    // The square around `point`: point + B, - A, + A, - B (the diagonals), as (x, y, z) at frame +0x100.
    inline void squareCorners(uint32_t sp, uint32_t shift, uint32_t point)
    {
        const uint32_t a = sp + kDiagonalA + shift, b = sp + kDiagonalB + shift, out = sp + kCorners + shift;
        float p[3], u[3], v[3];
        for (uint32_t k = 0; k < 3u; ++k)
        {
            p[k] = load<float>(point + 4u * k);
            u[k] = load<float>(a + 4u * k);
            v[k] = load<float>(b + 4u * k);
        }
        putVec(out, p[0] + v[0], p[1] + v[1], p[2] + v[2]);
        putVec(out + 0xcu, p[0] - u[0], p[1] - u[1], p[2] - u[2]);
        putVec(out + 0x18u, p[0] + u[0], p[1] + u[1], p[2] + u[2]);
        putVec(out + 0x24u, p[0] - v[0], p[1] - v[1], p[2] - v[2]);
    }

    // The strip of the four corners with the four texture coordinate pairs, colour (128, 128, 128, 255). Without a current
    // model the points are flattened into the ground plane and scaled by 0.001.
    inline void drawStrip(uint32_t sp, uint32_t shift)
    {
        Axl_BeginPrimitive_C04761(0x13u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(load<float>(sp + shift + kUv + 8u * i), load<float>(sp + shift + kUv + 8u * i + 4u), 0u);
            const float grey = w214::fb(0x43000000u);
            Axl_SetVec4(grey, grey, grey, w214::fb(0x437f0000u));
            const uint32_t at = sp + shift + kCorners + 0xcu * i;
            if (load<uint32_t>(game() + kIndex) != 0u)
                (void)Axl_AddChunkPoint_C04765(load<float>(at), load<float>(at + 4u), load<float>(at + 8u));
            else
            {
                const float scale = w214::fb(0x3a83126eu);
                (void)Axl_AddChunkPoint_C04765(load<float>(at) * scale, 0.0f, load<float>(at + 8u) * scale);
            }
        }
        (void)Axl_CountAndFlush_C04764();
    }

    inline void drawSquare(uint32_t sp, uint32_t shift, uint32_t point)
    {
        squareCorners(sp, shift, point);
        drawStrip(sp, shift);
    }

    // Corners first, first - h, second, second - h where h is the side offset at frame +0x1c0.
    inline void sideCorners(uint32_t sp, uint32_t shift, uint32_t base, uint32_t first, uint32_t second)
    {
        const uint32_t out = sp + shift + kCorners;
        float c0[3], c2[3], h[3];
        for (uint32_t k = 0; k < 3u; ++k)
        {
            const float at = load<float>(base + 4u * k);
            c0[k] = at + load<float>(sp + first + 4u * k);
            c2[k] = at + load<float>(sp + second + 4u * k);
            h[k] = load<float>(sp + shift + kSide + 4u * k);
        }
        putVec(out, c0[0], c0[1], c0[2]);
        putVec(out + 0xcu, c0[0] - h[0], c0[1] - h[1], c0[2] - h[2]);
        putVec(out + 0x18u, c2[0], c2[1], c2[2]);
        putVec(out + 0x24u, c2[0] - h[0], c2[1] - h[1], c2[2] - h[2]);
    }

    // Corners base + first, base + second, end + first, end + second.
    inline void lengthCorners(uint32_t sp, uint32_t shift, uint32_t base, uint32_t end, uint32_t first, uint32_t second)
    {
        const uint32_t out = sp + shift + kCorners;
        const uint32_t points[4] = {base, base, end, end};
        const uint32_t offsets[4] = {first, second, first, second};
        for (uint32_t i = 0; i < 4u; ++i)
            for (uint32_t k = 0; k < 3u; ++k)
                store<float>(out + 0xcu * i + 4u * k,
                             load<float>(points[i] + 4u * k) + load<float>(sp + offsets[i] + 4u * k));
    }

    // Texture coordinates (left, 0), (1, 0), (left, 1), (1, 1).
    inline void putUv(uint32_t sp, uint32_t shift, float left)
    {
        const uint32_t uv = sp + shift + kUv;
        const float values[8] = {left, 0.0f, 1.0f, 0.0f, left, 1.0f, 1.0f, 1.0f};
        for (uint32_t i = 0; i < 8u; ++i)
            store<float>(uv + 4u * i, values[i]);
    }

    // With a current model: the squares at the crossing of the beam with the plane, one for each end that is on the
    // non-negative side. False when both are, which skips the whole drawing.
    inline bool drawCrossings(uint32_t sp, uint32_t state, const Layout &at)
    {
        if (!classifyEnds(sp, state, at))
            return false;
        if (load<uint32_t>(state + at.endSide) != 0u)
        {
            clip(sp, state, at, kStartVec, kEndVec);
            drawSquare(sp, at.shift, state + at.hit);
        }
        if (load<uint32_t>(state + at.startSide) != 0u)
        {
            clip(sp, state, at, kEndVec, kStartVec);
            drawSquare(sp, at.shift, state + at.hit);
        }
        return true;
    }

    // Two caps at the start (the right half of the texture), then two bands to the end with the texture `texture()` gives.
    // An end that was clipped is replaced by the crossing point. The side offset is `axis` times `halfWidth()`.
    template <class HalfWidth, class Texture>
    inline void drawBeam(uint32_t sp, uint32_t state, const Layout &at, uint32_t axis, HalfWidth halfWidth, Texture texture)
    {
        const uint32_t shift = at.shift;
        scale4(axis, halfWidth(), sp + shift + kSide);

        putUv(sp, shift, 0.5f);
        sideCorners(sp, shift, state + at.start, kSideTurned, kSideTurnedBack);
        drawStrip(sp, shift);
        sideCorners(sp, shift, state + at.start, kEndTurned, kEndTurnedBack);
        drawStrip(sp, shift);

        putUv(sp, shift, 0.0f);
        const auto ends = [&](uint32_t first, uint32_t second)
        {
            const bool startClipped = load<uint32_t>(state + at.startSide) != 0u;
            const uint32_t base = state + (startClipped ? at.hit : at.start);
            const bool endClipped = load<uint32_t>(state + at.endSide) != 0u;
            lengthCorners(sp, shift, base, state + (endClipped ? at.hit : at.end), first, second);
        };
        ends(kEndTurned, kEndTurnedBack);
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture()), 0);
        drawStrip(sp, shift);
        ends(kSideTurned, kSideTurnedBack);
        drawStrip(sp, shift);
    }
}
GA2_END_DISC_NS
