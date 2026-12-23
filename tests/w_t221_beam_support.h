// t221 test support for the three clipped beam draws (C07178, C07044, C03182). The model is the sequence of the draw
// callees written out from the listings, with the beam's vectors worked out by plain float operations on the matrices
// the quaternion routines give; the whole memory image is compared (w_t213_support.h).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t221.h"
#include "w_t213_support.h"

#include <array>
#include <bit>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace t221test
{
    using namespace t213test;

    constexpr uint32_t kShot = kSelf + 0x60u;
    constexpr uint32_t kObject = 0x00632000u, kSource = 0x00633000u, kVtable = 0x00634000u, kPointAt = 0x00635000u,
                       kPointCall = 0x002bfe20u, kM = kScratch, kQuat = kScratch + 0x40u, kTurn = kScratch + 0x80u,
                       kAxisAt = kScratch + 0xc0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSourceAt = 0x624u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSourceAt = 0x764u;
#else
    constexpr uint32_t kSourceAt = 0x684u;
#endif

    inline void pointHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        set(*ctx, 2u, kPointAt);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }

    // t213test::same with the object's point function registered as well.
    inline void beamSame(const std::function<void()> &seed, const std::function<void(Env &)> &native,
                         const std::function<void()> &modelCalls)
    {
        std::vector<uint8_t> got, want;
        size_t calls = 0;
        for (int run = 0; run < 2; ++run)
        {
            t181test::Fixture f;
            GA2T_CHECK(f.env.ok);
            if (!f.env.ok)
                return;
            GA2T_CHECK(f.env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler));
            GA2T_CHECK(f.env.scope.runtime.registerFunction(kPointCall, &pointHandler));
            seedDraw();
            seed();
            f.env.prepare();
            f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            if (run == 0)
            {
                native(f.env);
                GA2T_CHECK(f.env.preserved());
                got = image();
                calls = stubs().seen.size();
            }
            else
            {
                modelCalls();
                want = image();
                GA2T_CHECK(calls == stubs().seen.size());
            }
        }
        GA2T_CHECK(got == want);
    }

    using Vec = std::array<float, 4>;
    using Corners = std::array<std::array<float, 3>, 4>;
    using Uv = std::array<float, 8>;

    inline Vec load(uint32_t at) { return {getF(at), getF(at + 4u), getF(at + 8u), getF(at + 12u)}; }
    inline void store(uint32_t at, const Vec &v)
    {
        for (uint32_t i = 0; i < 4u; ++i)
            putF(at + 4u * i, v[i]);
    }
    inline Vec times(const Vec &v, float f) { return {v[0] * f, v[1] * f, v[2] * f, v[3] * f}; }

    // The members of the shot a beam uses, and the object's axis.
    struct Members
    {
        uint32_t start, end, object, axis, cut, crossing;
    };

    // The object the beam belongs to: its point (1, 0, 0) and its axis along z.
    inline void seedObject(const Members &m)
    {
        std::memset(mem(kObject), 0, 0x1000u);
        std::memset(mem(kSource), 0, 0x100u);
        put32(kShot + m.object, kObject);
        put32(kObject + kSourceAt, kSource);
        put32(kSource, kVtable);
        put16(kVtable + 0x78u, 0u);
        put32(kVtable + 0x7cu, kPointCall);
        store(kPointAt + 0x10u, {1.0f, 0.0f, 0.0f, 0.0f});
        put3(kObject + m.axis, 0.0f, 0.0f, 1.0f);
        const float sine[4] = {1.0f / 362880.0f, -1.0f / 5040.0f, 1.0f / 120.0f, -1.0f / 6.0f};
        for (uint32_t i = 0; i < 4u; ++i)
            putF(kData_AxlSinCoefs + 4u * i, sine[i]);
        for (uint32_t i = 0; i < 16u; ++i)
            putF(kData_Mtx_ClipView_t221 + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
    }

    // the point turned about the axis by `angle`: ((m0 x + m1 y) + m2 z) + m3 w, the matrix from the quaternion routines
    inline Vec turned(uint32_t angle)
    {
        store(kAxisAt, {0.0f, 0.0f, 1.0f, 0.0f});
        Axl_AxisAngleToQuat(gptr<float>(kQuat), gptr<float>(kAxisAt), std::bit_cast<float>(angle));
        Axl_QuatToMatrix(gptr<float>(kTurn), gptr<float>(kQuat));
        const Vec p = {1.0f, 0.0f, 0.0f, 0.0f};
        Vec out{};
        for (uint32_t lane = 0; lane < 4u; ++lane)
            out[lane] = ((getF(kTurn + 4u * lane) * p[0] + getF(kTurn + 0x10u + 4u * lane) * p[1]) +
                         getF(kTurn + 0x20u + 4u * lane) * p[2]) +
                        getF(kTurn + 0x30u + 4u * lane) * p[3];
        return out;
    }

    // The vectors of 0x001c90cc..0x001c9218: the sides +0x40..+0x70 (scaled by half the thickness) and +0xe0 / +0xf0.
    struct Sides
    {
        Vec r, s, p, q, e, f;
    };
    inline Sides sidesFor(float thickness)
    {
        const Vec r = turned(0x3f490fdau), p = turned(0xbf490fdau);
        const float half = thickness * 0.5f;
        const float wide = half * std::bit_cast<float>(0x3fb50265u);
        return {times(r, half), times(times(r, -1.0f), half), times(p, half), times(times(p, -1.0f), half),
                times(r, wide), times(p, wide)};
    }

    inline void drawQuad(const Corners &c, const Uv &uv, bool space)
    {
        Axl_BeginPrimitive_C04761(0x13u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(uv[2u * i], uv[2u * i + 1u], 0u);
            Axl_SetVec4(128.0f, 128.0f, 128.0f, 255.0f);
            if (space)
                point(c[i][0], c[i][1], c[i][2]);
            else
            {
                const float unit = std::bit_cast<float>(0x3a83126eu);
                point(c[i][0] * unit, 0.0f, c[i][2] * unit);
            }
        }
        (void)Axl_CountAndFlush_C04764();
    }

    // What the beam draws after the textures of the caps are set: `from` / `to` are the strip ends.
    struct Body
    {
        Vec start, from, to;
        Sides sides;
        float thickness;
        Uv table;
        bool space;
    };
    inline Uv tableUv(uint32_t at)
    {
        Uv uv{};
        for (uint32_t i = 0; i < 8u; ++i)
        {
            uv[i] = 0.0625f * static_cast<float>(i + 1u);
            putF(at + 4u * i, uv[i]);
        }
        return uv;
    }
    inline void cap(const Vec &c, const Sides &s, const Uv &uv, bool space)
    {
        Corners out{};
        for (uint32_t i = 0; i < 3u; ++i)
        {
            out[0][i] = c[i] + s.f[i];
            out[1][i] = c[i] - s.e[i];
            out[2][i] = c[i] + s.e[i];
            out[3][i] = c[i] - s.f[i];
        }
        drawQuad(out, uv, space);
    }
    inline void body(const Body &b, uint32_t stripTexture)
    {
        cap(b.start, b.sides, b.table, b.space);
        const Vec h = times({0.0f, 0.0f, 1.0f, 0.0f}, b.thickness * 0.5f);
        const Uv right = {0.5f, 0.0f, 1.0f, 0.0f, 0.5f, 1.0f, 1.0f, 1.0f};
        const Uv whole = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
        const auto half = [&](const Vec &p, const Vec &q) {
            Corners out{};
            for (uint32_t i = 0; i < 3u; ++i)
            {
                out[0][i] = b.start[i] + p[i];
                out[1][i] = (b.start[i] + p[i]) - h[i];
                out[2][i] = b.start[i] + q[i];
                out[3][i] = (b.start[i] + q[i]) - h[i];
            }
            drawQuad(out, right, b.space);
        };
        half(b.sides.p, b.sides.q);
        half(b.sides.r, b.sides.s);
        const auto strip = [&](const Vec &p, const Vec &q) {
            Corners out{};
            for (uint32_t i = 0; i < 3u; ++i)
            {
                out[0][i] = b.from[i] + p[i];
                out[1][i] = b.from[i] + q[i];
                out[2][i] = b.to[i] + p[i];
                out[3][i] = b.to[i] + q[i];
            }
            drawQuad(out, whole, b.space);
        };
        (void)Axl_SetRasterTextureState_C04711(uint64_t{stripTexture}, 0);
        strip(b.sides.r, b.sides.s);
        strip(b.sides.p, b.sides.q);
    }

    // the state calls of 0x001c8f34..0x001c9000
    inline void beamState()
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
        effectState(1u, kM);
        Axl_SetFlag(2);
        Axl_SetFlag(4);
    }

    // ((x px + y py) + z pz) + w pw of a point (w 1)
    inline float side(const Vec &plane, const Vec &p)
    {
        return ((p[0] * plane[0] + p[1] * plane[1]) + p[2] * plane[2]) + plane[3];
    }

    // The plane cut: an end whose dot with `plane` is 0 or more has its flag set. Writes what the cut stores (the flags,
    // the crossing point) and draws the crossing cap. Returns false when both flags are set (nothing is drawn, the
    // start's flag keeps its value). The identity matrix gives the plane (0, 0, -1, 30).
    inline bool cutModel(const Members &m, const Vec &a, const Vec &b, const Vec &plane, const Sides &s, const Uv &table,
                         bool space, Vec &from, Vec &to)
    {
        const bool startCut = 0.0f <= side(plane, a), endCut = 0.0f <= side(plane, b);
        put32(kShot + m.cut + 4u, endCut ? 1u : 0u);
        if (startCut && endCut)
            return false;
        put32(kShot + m.cut, startCut ? 1u : 0u);
        from = a;
        to = b;
        if (startCut || endCut)
        {
            // the segment starts at the end that is not cut
            const Vec &p0 = endCut ? a : b;
            const Vec &p1 = endCut ? b : a;
            const float part = side(plane, p0) / (side(plane, p0) - side(plane, p1));
            Vec x{};
            for (uint32_t i = 0; i < 3u; ++i)
                x[i] = (p1[i] - p0[i]) * part + p0[i];
            x[3] = 1.0f;
            store(kShot + m.crossing, x);
            cap(x, s, table, space);
            (endCut ? to : from) = x;
        }
        return true;
    }

    // The two ends of a case: the start at (x, 2, z), the end at (x', 6, z').
    struct Ends
    {
        float startX, startZ, endX, endZ;
    };
    inline Vec startOf(const Ends &e) { return {e.startX, 2.0f, e.startZ, 1.0f}; }
    inline Vec endOf(const Ends &e) { return {e.endX, 6.0f, e.endZ, 1.0f}; }
    inline void seedEnds(const Members &m, const Ends &e)
    {
        put3(kShot + m.start, e.startX, 2.0f, e.startZ);
        put3(kShot + m.end, e.endX, 6.0f, e.endZ);
        put32(kShot + m.cut, 7u); // neither 0 nor 1: what is not stored survives
        put32(kShot + m.cut + 4u, 9u);
    }
    // none cut, the end cut, the start cut, both, and each end exactly on the plane
    constexpr Ends kEnds[] = {{10.0f, 50.0f, 14.0f, 60.0f}, {10.0f, 50.0f, 14.0f, 10.0f},
                              {10.0f, 10.0f, 14.0f, 50.0f}, {10.0f, 10.0f, 14.0f, 20.0f},
                              {10.0f, 30.0f, 14.0f, 50.0f}, {10.0f, 50.0f, 14.0f, 30.0f}};
    constexpr Vec kIdentityPlane = {0.0f, 0.0f, -1.0f, 30.0f};
}
GA2_END_DISC_NS
