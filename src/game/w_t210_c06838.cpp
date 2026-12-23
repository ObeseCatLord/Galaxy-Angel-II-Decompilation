// t210: the older draw of a beam trail (C06838, zettai and mugen-2): like C01904 with other member offsets, the view mode
// asked through C06822, no budget, and a glow quad at the head.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kBreakDivisor210z = 0x0016d6f8u, kBreakCount210z = 0x0016e3d0u;
#else
    constexpr uint32_t kBreakDivisor210z = 0x0016f198u, kBreakCount210z = 0x0016fe70u;
#endif

    uint32_t game210z() { return load<uint32_t>(kData_Ptr_Game_t210); }
    uint32_t viewMode210() { return Game_GetWord448(gptr<void>(game210z())); }
    uint64_t sx210z(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    float loadF210z(uint32_t address) { return load<float>(address); }
    float thousandth210() { return std::bit_cast<float>(0x3a83126eu); }

    void copyRows210z(uint32_t to, uint32_t from)
    {
        const __m128i row0 = ::ga2::load128(from);
        const __m128i row1 = ::ga2::load128(from + 0x10u);
        const __m128i row2 = ::ga2::load128(from + 0x20u);
        const __m128i row3 = ::ga2::load128(from + 0x30u);
        ::ga2::store128(to, row0);
        ::ga2::store128(to + 0x10u, row1);
        ::ga2::store128(to + 0x20u, row2);
        ::ga2::store128(to + 0x30u, row3);
    }

    // x, z *= 0.001 and y = 0 (positions outside the cockpit view)
    void flatten210z(uint32_t v)
    {
        const float x = loadF210z(v) * thousandth210();
        const float z = loadF210z(v + 8u) * thousandth210();
        store<uint32_t>(v + 4u, 0u);
        store<float>(v, x);
        store<float>(v + 8u, z);
    }

    float dot210z(uint32_t a, uint32_t b)
    {
        vu::Vec vf4 = vu::lqc2(a);
        const vu::Vec vf5 = vu::lqc2(b);
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<3>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        return vu::lane<vu::x>(vf4);
    }

    float distance210z(uint32_t a, uint32_t b)
    {
        const vu::Vec vf4 = vu::lqc2(a);
        vu::Vec vf5 = vu::lqc2(b);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
        return vu::q();
    }

    // the vector at `v` through the matrix at `m`, in place: vmulax/vmadday/vmaddaz/vmaddw into vf9
    void transform210(uint32_t m, uint32_t v)
    {
        const vu::Vec vf4 = vu::lqc2(m);
        const vu::Vec vf5 = vu::lqc2(m + 0x10u);
        const vu::Vec vf6 = vu::lqc2(m + 0x20u);
        const vu::Vec vf7 = vu::lqc2(m + 0x30u);
        const vu::Vec vf8 = vu::lqc2(v);
        vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
        const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<3>(vf8));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
        vu::sqc2(v, vf9);
    }

    // vsub vf4 = vf0 - vf0; vadd.w vf4 += vf0; three vmr32: the identity matrix at `to`
    void identity210(uint32_t to)
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = _mm_shuffle_ps(vf4, vf4, _MM_SHUFFLE(0, 3, 2, 1));
        const vu::Vec vf6 = _mm_shuffle_ps(vf5, vf5, _MM_SHUFFLE(0, 3, 2, 1));
        const vu::Vec vf7 = _mm_shuffle_ps(vf6, vf6, _MM_SHUFFLE(0, 3, 2, 1));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(to + 0x30u, vf4);
        vu::sqc2(to + 0x20u, vf5);
        vu::sqc2(to + 0x10u, vf6);
        vu::sqc2(to, vf7);
    }

    uint32_t virtualWord210z(uint32_t owner, uint32_t slot)
    {
        const uint32_t object = load<uint32_t>(owner + 0x624u);
        const uint32_t entry = load<uint32_t>(object) + slot;
        const int32_t adjust = load<int16_t>(entry);
        const uint32_t function = load<uint32_t>(entry + 4u);
        return ::ga2::call<uint32_t(uint32_t)>(function, object + static_cast<uint32_t>(adjust));
    }

    void texture210(uint32_t self, uint32_t offset)
    {
        const uint32_t game = game210z();
        const uint32_t entry = load<uint32_t>(self + 0x18cu) * 8u + load<uint32_t>(game + 0x584u);
        (void)Axl_SetRasterTextureStateModified_C04712(sx210z(load<uint32_t>(entry + offset)), 0, 8u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x0016d580, mugen-2 0x0016f020; cluster C06838
// descriptive name: draws the trail of the object at a0 as a beam, with a glow quad at its head when it has an owner.
// Returns 1. Frame 0x400: s0 +0x380 .. s7 +0x3b8, fp +0x3c0, ra +0x3c8, f20 +0x3d0, f21 +0x3d8, f22 +0x3e0,
// f23 +0x3e8, f24 +0x3f0.
int32_t Game_DrawBeamTrail_C06838(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x400u);
    w114::save(frame, 0x398u, w114::kS3);
    w114::save(frame, 0x380u, w114::kS0);
    w114::save(frame, 0x388u, w114::kS1);
    w114::save(frame, 0x390u, w114::kS2);
    w114::save(frame, 0x3a0u, w114::kS4);
    w114::save(frame, 0x3a8u, w114::kS5);
    w114::save(frame, 0x3b0u, 22);
    w114::save(frame, 0x3b8u, 23);
    w114::save(frame, 0x3c0u, 30);
    w114::save(frame, 0x3c8u, w114::kRa);
    store<float>(frame.addr() + 0x3f0u, ::ga2::g_env.ctx->f[24]);
    store<float>(frame.addr() + 0x3e8u, ::ga2::g_env.ctx->f[23]);
    store<float>(frame.addr() + 0x3e0u, ::ga2::g_env.ctx->f[22]);
    store<float>(frame.addr() + 0x3d8u, ::ga2::g_env.ctx->f[21]);
    store<float>(frame.addr() + 0x3d0u, ::ga2::g_env.ctx->f[20]);
    const uint32_t sp = frame.addr();
    const uint32_t o = self.addr;

    if (load<uint32_t>(o + 0x1fcu) == 0u)
        return 1;

    // the owner is the unit the cockpit view looks from
    bool inside = false; // s4
    if (load<uint32_t>(o + 0x198u) != 0u)
    {
        if (Game_TestObjectInPlanes(gptr<void>(load<uint32_t>(o + 0x198u))) != 0)
        {
            if (load<uint32_t>(virtualWord210z(load<uint32_t>(o + 0x198u), 0x60u)) == 0u)
                return 1;
        }
        bool second = viewMode210() == 2u;
        if (!second)
            second = viewMode210() == 5u;
        if (second)
        {
            if (load<uint32_t>(virtualWord210z(load<uint32_t>(o + 0x198u), 0x60u)) == 0u)
                return 1;
        }
        const uint32_t owner = load<uint32_t>(o + 0x198u);
        if (owner != 0u)
        {
            const uint32_t game = game210z();
            if (owner == load<uint32_t>(load<uint32_t>(game + 0x514u) + 0x28u) && viewMode210() == 3u)
                inside = true;
            else
            {
                const uint32_t again = game210z();
                inside = load<uint32_t>(load<uint32_t>(o + 0x198u) + 0x168u) == load<uint32_t>(again + 0x544u) &&
                         Game_GetWord448(gptr<void>(again)) == 1u;
            }
        }
    }

    const int32_t ring = load<int32_t>(o + 0x17cu);
    const int32_t every = load<int32_t>(o + 0x180u);
    if (every == 0)
        trap::breakAt(kBreakDivisor210z, kBreakDivisor210z - 4u);
    const int32_t stride = trap::divLo(ring, every); // s7

    const auto next = [](int32_t a, int32_t b) {
        return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
    };
    const auto minus = [](int32_t a, int32_t b) {
        return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
    };

    // the bounds of every second stride of the ring: centre (+0x220) and radius (+0x230), every fourth call
    if (load<int32_t>(o + 0x21cu) >= 4)
    {
        float high[3], low[3];
        for (uint32_t axis = 0; axis < 3u; ++axis)
            high[axis] = low[axis] = loadF210z(o + 0x1e0u + 4u * axis);
        if (stride < ring)
        {
            const uint32_t head = load<uint32_t>(o + 0x1f8u);
            const uint32_t mask = static_cast<uint32_t>(ring) - 1u;
            const uint32_t history = load<uint32_t>(o + 0x1f0u);
            const uint32_t step = static_cast<uint32_t>(stride) << 1;
            uint32_t index = static_cast<uint32_t>(stride);
            do
            {
                const uint32_t row = history + (((head - index - 1u) & mask) << 6) + 0x30u;
                for (uint32_t axis = 0; axis < 3u; ++axis)
                {
                    const float value = loadF210z(row + 4u * axis);
                    if (high[axis] < value)
                        high[axis] = value;
                    else if (value < low[axis])
                        low[axis] = value;
                }
                index += step;
            } while (static_cast<int32_t>(index) < ring);
        }
        const float centreX = (high[0] + low[0]) * 0.5f;
        const float centreY = (high[1] + low[1]) * 0.5f;
        const float centreZ = (high[2] + low[2]) * 0.5f;
        store<float>(sp + 0x10u, low[0]);
        store<float>(sp + 0x14u, low[1]);
        store<float>(sp + 0x18u, low[2]);
        store<uint32_t>(sp + 0x1cu, 0u);
        store<float>(sp + 0x20u, high[0]);
        store<float>(o + 0x22cu, 1.0f);
        store<float>(o + 0x220u, centreX);
        store<float>(o + 0x224u, centreY);
        store<float>(o + 0x228u, centreZ);
        store<float>(sp + 0x24u, high[1]);
        store<float>(sp + 0x28u, high[2]);
        store<uint32_t>(sp + 0x2cu, 0u);
        vu::Vec vf4 = vu::lqc2(sp + 0x20u);
        const vu::Vec vf5 = vu::lqc2(sp + 0x10u);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
        vu::sqc2(sp, vf4);
        vf4 = vu::lqc2(sp);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
        store<float>(o + 0x230u, vu::q());
        store<uint32_t>(o + 0x21cu, 0u);
    }

    if (!inside)
    {
        const float radius = loadF210z(o + 0x230u);
        uint32_t plane = game210z() + 0x460u;
        for (int i = 0; i < 6; ++i, plane += 0x10u)
            if (radius < dot210z(plane, o + 0x220u))
                return 1;
    }

    // the newest point (stride behind the head) at +0x30, and the near plane at +0x40
    bool newestBehind = true; // the word at sp+0x354
    (void)Libc_memset(gptr<void>(sp + 0x30u), 0, 0x10u);
    {
        const uint32_t row = (load<uint32_t>(o + 0x1f8u) + static_cast<uint32_t>(stride)) &
                             (load<uint32_t>(o + 0x17cu) - 1u);
        const uint32_t from = load<uint32_t>(o + 0x1f0u) + (row << 6) + 0x30u;
        for (uint32_t i = 0; i < 4u; ++i)
            store<uint32_t>(sp + 0x30u + 4u * i, load<uint32_t>(from + 4u * i));
    }
    if (viewMode210() == 0u)
    {
        for (uint32_t i = 0; i < 4u; ++i)
            store<float>(sp + 0x30u + 4u * i, loadF210z(sp + 0x30u + 4u * i) * thousandth210());
        store<uint32_t>(sp + 0x34u, 0u);
    }
    {
        const uint32_t game = game210z();
        store<float>(sp + 0x48u, -1.0f);
        store<float>(sp + 0x4cu, 30.0f);
        store<uint32_t>(sp + 0x40u, 0u);
        store<uint32_t>(sp + 0x44u, 0u);
        const uint32_t mode = Game_GetWord448(gptr<void>(game));
        const float depth = loadF210z(sp + 0x4cu);
        if (mode == 0u)
            store<float>(sp + 0x4cu, depth * thousandth210());
        else if (viewMode210() == 1u)
            store<float>(sp + 0x4cu, 20.0f);
    }
    {
        uint32_t basis[16];
        for (uint32_t i = 0; i < 16u; ++i)
            basis[i] = load<uint32_t>(kData_Mat_BeamPlaneBasis_t210 + 4u * i);
        for (uint32_t row = 0; row < 4u; ++row)
            for (uint32_t column = 0; column < 4u; ++column)
                store<uint32_t>(sp + 0x50u + 16u * row + 4u * column, basis[column * 4u + row]);
        transform210(sp + 0x50u, sp + 0x40u);
    }
    const uint32_t plane = sp + 0x40u;
    if (0.0f <= dot210z(sp + 0x30u, plane))
        newestBehind = false;
    if (!newestBehind && !inside && 0.0f <= dot210z(o + 0x1e0u, plane))
        return 1;

    int32_t last = stride;                     // fp
    int32_t total = load<int32_t>(o + 0x17cu); // the word at sp+0x358
    bool clipped = false;                      // the word at sp+0x35c
    ::ga2::store128(sp + 0x90u, ::ga2::load128(o + 0x1e0u));
    if (viewMode210() == 0u)
        flatten210z(sp + 0x90u);
    const float width = loadF210z(o + 0x164u) * loadF210z(o + 0x20cu);
    float trail = width;                  // f24
    float alpha = loadF210z(o + 0x218u); // f23

    // the entry `index` behind the head, translation, as a point of the trail (w = 1) at sp+at
    const auto point = [&](uint32_t at, int32_t index) {
        const uint32_t row = (load<uint32_t>(o + 0x1f8u) + static_cast<uint32_t>(index)) &
                             (load<uint32_t>(o + 0x17cu) - 1u);
        const uint32_t from = load<uint32_t>(o + 0x1f0u) + (row << 6) + 0x30u;
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint32_t>(sp + at + 4u * i, load<uint32_t>(from + 4u * i));
        store<float>(sp + at + 0xcu, 1.0f);
        if (viewMode210() == 0u)
            flatten210z(sp + at);
    };
    // where the segment from the point at sp+a to the one before it (sp+b) crosses the plane, into +0x90
    const auto cut = [&](uint32_t a, uint32_t b) {
        (void)Common_SegmentPlaneIntersect_C00075(gptr<float>(sp + 0x90u), gptr<const float>(plane),
                                                  gptr<const float>(sp + a), gptr<const float>(sp + b));
    };
    if (!inside)
    {
        const int32_t count = load<int32_t>(o + 0x17cu); // s4
        bool previousBehind = false;                     // s1
        for (int32_t index = stride; index < count; index = next(index, stride)) // s0
        {
            point(0xa0u, index);
            const float side = dot210z(sp + 0xa0u, plane);
            if (newestBehind)
            {
                if (0.0f <= side)
                {
                    total = index;
                    clipped = true;
                    point(0xb0u, minus(index, stride));
                    cut(0xa0u, 0xb0u);
                    break;
                }
                const bool shrink = load<uint32_t>(o + 0x174u) != 0u;
                const bool fade = load<uint32_t>(o + 0x178u) != 0u;
                if (shrink)
                {
                    const float part = static_cast<float>(index) / static_cast<float>(count);
                    trail = (loadF210z(o + 0x164u) * loadF210z(o + 0x20cu)) * part;
                }
                if (fade)
                {
                    const float part = static_cast<float>(index) / static_cast<float>(count);
                    alpha = loadF210z(o + 0x218u) * part;
                }
            }
            else if (side < 0.0f && !previousBehind)
            {
                last = index;
                clipped = true;
                point(0xb0u, minus(index, stride));
                cut(0xa0u, 0xb0u);
            }
            previousBehind = side < 0.0f;
        }
    }
    else
    {
        const int32_t count = load<int32_t>(o + 0x17cu); // s5
        bool previousBehind = newestBehind;              // s1
        for (int32_t index = stride; index < count; index = next(index, stride))
        {
            point(0xc0u, index);
            const float side = dot210z(sp + 0xc0u, plane);
            if (side < 0.0f && !previousBehind)
            {
                last = index;
                clipped = true;
                newestBehind = false;
                point(0xd0u, minus(index, stride));
                cut(0xc0u, 0xd0u);
            }
            previousBehind = side < 0.0f;
        }
    }

    if (!(last < total))
        return 1;
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    const uint32_t identity = sp + 0xe0u;
    identity210(identity);
    AxlAddMatrix(1u, gptr<float>(identity));
    (void)Axl_SetRenderParam7_C04746(sx210z(load<uint32_t>(kData_Word_BeamRenderParam_t210)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(2);
    Axl_SetFlag(4);

    if (load<uint32_t>(o + 0x198u) != 0u)
    {
        // the glow quad at the head, facing the camera of the view mode
        const uint32_t game = game210z();
        const uint32_t record = load<uint32_t>(load<uint32_t>(kData_Ptr_GlowTable_t210) + 0xcu);
        const uint32_t x = load<uint32_t>(o + 0x1e0u), y = load<uint32_t>(o + 0x1e4u), z = load<uint32_t>(o + 0x1e8u);
        store<uint32_t>(sp + 0x120u, x);
        store<uint32_t>(sp + 0x124u, y);
        store<uint32_t>(sp + 0x128u, z);
        store<float>(sp + 0x12cu, 1.0f);
        const uint32_t mode = Game_GetWord448(gptr<void>(game));
        const uint32_t camera = load<uint32_t>(record + (mode << 2)) + 0x20u; // s5
        float size = trail * 2.5f;
        transform210(camera, sp + 0x120u);
        AxlAddMatrix(0u, gptr<float>(identity));
        float opacity = loadF210z(o + 0x218u) * 128.0f;
        const uint32_t level = virtualWord210z(load<uint32_t>(o + 0x198u), 0x68u);
        const uint32_t current = game210z();
        size = size * 0.5f;
        opacity = opacity * loadF210z(level);
        (void)Axl_SetRasterTextureState_C04711(
            sx210z(load<uint32_t>(load<uint32_t>(current + 0x584u) + 0x34u)), 0);
        const float minusSize = std::bit_cast<float>(std::bit_cast<uint32_t>(size) ^ 0x80000000u);
        store<float>(sp + 0x164u, size);
        store<float>(sp + 0x16cu, 1.0f);
        store<uint32_t>(sp + 0x138u, 0u);
        store<float>(sp + 0x150u, minusSize);
        store<float>(sp + 0x130u, minusSize);
        store<float>(sp + 0x134u, minusSize);
        store<float>(sp + 0x144u, minusSize);
        store<float>(sp + 0x13cu, 1.0f);
        store<float>(sp + 0x140u, size);
        store<uint32_t>(sp + 0x148u, 0u);
        store<float>(sp + 0x14cu, 1.0f);
        store<float>(sp + 0x154u, size);
        store<uint32_t>(sp + 0x158u, 0u);
        store<float>(sp + 0x15cu, 1.0f);
        store<float>(sp + 0x160u, size);
        store<uint32_t>(sp + 0x168u, 0u);
        identity210(sp + 0x170u);
        sceVu0TransMatrix(gptr<float>(sp + 0x170u), gptr<float>(sp + 0x170u), gptr<float>(sp + 0x120u));
        for (uint32_t i = 0; i < 4u; ++i)
            transform210(sp + 0x170u, sp + 0x130u + 0x10u * i);
        {
            const uint32_t from = kData_Uv_GlowCorners_t210;
            const uint64_t a = load<uint64_t>(from), b = load<uint64_t>(from + 8u), c = load<uint64_t>(from + 0x10u);
            store<uint64_t>(sp + 0x1b0u, a);
            store<uint64_t>(sp + 0x1b8u, b);
            store<uint64_t>(sp + 0x1c0u, c);
            store<uint64_t>(sp + 0x1c8u, load<uint64_t>(from + 0x18u));
        }
        Axl_BeginPrimitive_C04761(0x13u);
        const float red = static_cast<float>(load<uint32_t>(o + 0x168u));
        const float green = static_cast<float>(load<uint32_t>(o + 0x16cu));
        const float blue = static_cast<float>(load<uint32_t>(o + 0x170u));
        Axl_SetVec4(red, green, blue, opacity);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(loadF210z(sp + 0x1b0u + 8u * i), loadF210z(sp + 0x1b4u + 8u * i), 0u);
            const uint32_t corner = sp + 0x130u + 0x10u * i;
            (void)Axl_AddChunkPoint_C04765(loadF210z(corner), loadF210z(corner + 4u), loadF210z(corner + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
        AxlAddMatrix(0u, gptr<float>(camera));
    }
    AxlPlgSetPlugInID(0x2000u);
    ::ga2::call<void()>(load<uint32_t>(Axl_GetObjectPtr().addr + 0x1cu));
    ::ga2::call<void()>(load<uint32_t>(Axl_GetObjectPtr().addr + 0x30u));

    trail = trail * 0.5f;
    if (stride == 0)
        trap::breakAt(kBreakCount210z, kBreakCount210z - 4u);
    alpha = alpha * 128.0f;
    const int32_t points = next(trap::divLo(minus(total, last), stride), 1); // sp+0x364
    if (load<uint32_t>(o + 0x198u) != 0u)
        alpha = alpha * loadF210z(virtualWord210z(load<uint32_t>(o + 0x198u), 0x68u));
    {
        // the two colour/width keys of the beam: +0x1d0 (start) and +0x1e0 (end)
        const int32_t slots = load<int32_t>(o + 0x180u);
        const float all = static_cast<float>(slots);
        const float rest = static_cast<float>(minus(slots, points));
        const uint32_t game = game210z();
        store<float>(sp + 0x1e0u, 1.0f);
        store<uint32_t>(sp + 0x1d0u, 0u);
        const float one = 1.0f / all;
        store<float>(sp + 0x1d4u, alpha);
        store<float>(sp + 0x1e4u, trail);
        const float share = one * rest;
        const float widthPart = trail * one;
        const float alphaPart = alpha * one;
        const float widthRest = trail * share;
        const float alphaRest = alpha * share;
        store<float>(sp + 0x1e8u, widthPart);
        store<float>(sp + 0x1d8u, alphaPart);
        store<float>(sp + 0x1ecu, widthRest);
        store<float>(sp + 0x1dcu, alphaRest);
        if (Game_GetWord448(gptr<void>(game)) == 0u)
        {
            const float end = loadF210z(sp + 0x1e4u) * thousandth210();
            const float middle = loadF210z(sp + 0x1e8u) * thousandth210();
            const float tail = loadF210z(sp + 0x1ecu) * thousandth210();
            store<float>(sp + 0x1e4u, end);
            store<float>(sp + 0x1e8u, middle);
            store<float>(sp + 0x1ecu, tail);
        }
        for (uint32_t i = 0; i < 3u; ++i)
            store<float>(sp + 0x1f0u + 4u * i, static_cast<float>(load<uint32_t>(o + 0x168u + 4u * i) >> 1));
    }
    (void)Axl_SubmitBlockWith64Bytes(gptr<void>(sp + 0x1d0u));
    const uint32_t packet = Axl_FlipPacketBuffer().addr; // sp+0x368
    Axl_SetPacketBase(packet + 0x10u);
    (void)Axl_BeamBegin(points, clipped ? static_cast<int32_t>(newestBehind ? 1 : 0) : 0, 1);

    const auto ringRow = [&](uint32_t row) { return load<uint32_t>(o + 0x1f0u) + (row << 6); };
    const auto distanceAt = [&](uint32_t row) { return load<uint32_t>(o + 0x1f4u) + (row << 2); };
    const auto rowOf = [&](int32_t index) {
        return (load<uint32_t>(o + 0x1f8u) + static_cast<uint32_t>(index)) & (load<uint32_t>(o + 0x17cu) - 1u);
    };
    // the translation of entry `row` at sp+at, flattened outside the cockpit view (mode asked after the copy)
    const auto stage = [&](uint32_t at, uint32_t row) {
        const uint32_t game = game210z();
        const uint32_t from = ringRow(row) + 0x30u;
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint32_t>(sp + at + 4u * i, load<uint32_t>(from + 4u * i));
        if (Game_GetWord448(gptr<void>(game)) == 0u)
        {
            const float x = loadF210z(sp + at) * thousandth210();
            const float z = loadF210z(sp + at + 8u) * thousandth210();
            store<uint32_t>(sp + at + 4u, 0u);
            store<float>(sp + at, x);
            store<float>(sp + at + 8u, z);
        }
    };
    const auto flattenIfOutside = [&](uint32_t at) {
        if (viewMode210() == 0u)
            flatten210z(sp + at);
    };
    int32_t number = 0; // sp+0x360
    for (int32_t index = last; !(total < index); index = next(index, stride), ++number) // s2
    {
        const uint32_t row = rowOf(index); // s1
        if (number == 0)
        {
            const uint32_t matrix = sp + 0x210u;
            copyRows210z(matrix, ringRow(row));
            flattenIfOutside(0x240u);
            float t;
            if (!clipped || newestBehind)
            {
                t = loadF210z(distanceAt(row));
                t = t + loadF210z(o + 0x208u);
            }
            else
            {
                const uint32_t a1 = rowOf(next(index, stride)); // head + s2 + s7
                const uint32_t x = load<uint32_t>(sp + 0x90u), y = load<uint32_t>(sp + 0x94u),
                               z = load<uint32_t>(sp + 0x98u);
                const uint32_t distances = distanceAt(a1);
                store<uint32_t>(sp + 0x240u, x);
                store<uint32_t>(sp + 0x244u, y);
                store<uint32_t>(sp + 0x248u, z);
                const float phase = loadF210z(o + 0x208u);
                const float base = loadF210z(distances) + phase;
                if (!(points < 3))
                {
                    stage(0x250u, a1);
                    const float length = distance210z(sp + 0x90u, sp + 0x250u);
                    const float factor = loadF210z(o + 0x164u) * loadF210z(o + 0x194u);
                    t = base - ::ga2::fdivS(length, factor);
                }
                else
                {
                    copyRows210z(sp + 0x260u, o + 0x1a0u);
                    const uint32_t cx = load<uint32_t>(sp + 0x240u), cy = load<uint32_t>(sp + 0x244u),
                                   cz = load<uint32_t>(sp + 0x248u);
                    const uint32_t at = distanceAt(row);
                    store<uint32_t>(sp + 0x250u, cx);
                    store<uint32_t>(sp + 0x254u, cy);
                    store<uint32_t>(sp + 0x258u, cz);
                    float along = loadF210z(at) + loadF210z(o + 0x208u);
                    const float first = distance210z(o + 0x1e0u, sp + 0x250u);
                    const float factor = loadF210z(o + 0x164u) * loadF210z(o + 0x194u);
                    const uint32_t game = game210z();
                    const uint32_t tx = load<uint32_t>(sp + 0x290u), ty = load<uint32_t>(sp + 0x294u),
                                   tz = load<uint32_t>(sp + 0x298u);
                    store<uint32_t>(sp + 0x250u, tx);
                    store<uint32_t>(sp + 0x254u, ty);
                    store<uint32_t>(sp + 0x258u, tz);
                    along = along + ::ga2::fdivS(first, factor);
                    if (Game_GetWord448(gptr<void>(game)) == 0u)
                        flatten210z(sp + 0x250u);
                    const float second = distance210z(sp + 0x90u, sp + 0x250u);
                    const float divisor = loadF210z(o + 0x164u) * loadF210z(o + 0x194u);
                    t = along - ::ga2::fdivS(second, divisor);
                }
            }
            AxlBeamAddPoint(gptr<void>(matrix), number, t);
        }
        else if (number == minus(points, 1))
        {
            const uint32_t matrix = sp + 0x2a0u;
            float t;
            if (clipped && newestBehind)
            {
                copyRows210z(matrix, ringRow(row));
                const uint32_t s0 = rowOf(minus(index, stride));
                const uint32_t y = load<uint32_t>(sp + 0x94u), z = load<uint32_t>(sp + 0x98u),
                               x = load<uint32_t>(sp + 0x90u);
                store<uint32_t>(sp + 0x2d0u, x);
                store<uint32_t>(sp + 0x2d4u, y);
                store<uint32_t>(sp + 0x2d8u, z);
                stage(0x2e0u, s0);
                const float along = loadF210z(distanceAt(s0)) + loadF210z(o + 0x208u);
                const float length = distance210z(sp + 0x90u, sp + 0x2e0u);
                const float factor = loadF210z(o + 0x164u) * loadF210z(o + 0x194u);
                t = along + ::ga2::fdivS(length, factor);
            }
            else
            {
                const uint32_t previous = clipped ? 0x2f0u : 0x300u;
                copyRows210z(matrix, o + 0x1a0u);
                const uint32_t s0 = rowOf(minus(index, stride));
                stage(previous, s0);
                const float along = loadF210z(distanceAt(s0)) + loadF210z(o + 0x208u);
                const float length = distance210z(o + 0x1e0u, sp + previous);
                const float factor = loadF210z(o + 0x164u) * loadF210z(o + 0x194u);
                t = along + ::ga2::fdivS(length, factor);
            }
            flattenIfOutside(0x2d0u);
            AxlBeamAddPoint(gptr<void>(matrix), number, t);
        }
        else
        {
            const uint32_t matrix = sp + 0x310u;
            copyRows210z(matrix, ringRow(row));
            flattenIfOutside(0x340u);
            const float t = loadF210z(distanceAt(row)) + loadF210z(o + 0x208u);
            AxlBeamAddPoint(gptr<void>(matrix), number, t);
        }
    }
    Axl_BeamEnd();

    const uint32_t tail = Axl_FlipPacketBuffer().addr;
    store<uint32_t>(tail, 0x60000000u);
    store<uint32_t>(tail + 4u, 0u);
    store<uint32_t>(tail + 8u, 0u);
    store<uint32_t>(tail + 0xcu, 0u);
    Axl_SetPacketBase(tail + 0x10u);
    store<uint32_t>(packet, 0x20000000u);
    store<uint32_t>(packet + 4u, tail + 0x10u);
    store<uint32_t>(packet + 0xcu, 0u);
    store<uint32_t>(packet + 8u, 0u);
    texture210(o, 0x3cu);
    Axl_AddCallTag(packet + 0x10u);
    texture210(o, 0x40u);
    store<float>(sp + 0x1f8u, 128.0f);
    store<float>(sp + 0x1f0u, 128.0f);
    store<float>(sp + 0x1f4u, 128.0f);
    (void)Axl_SubmitBlockWith64Bytes(gptr<void>(sp + 0x1d0u));
    Axl_AddCallTag(packet + 0x10u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
