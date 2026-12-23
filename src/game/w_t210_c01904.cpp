// t210: the draw of a beam trail (C01904, only in the discs after zettai and mugen-2): culls its bounds against the view
// planes, cuts the part behind the near plane off the ring of past matrices and feeds the rest to the beam builder.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <algorithm>
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMode210 = 0x4f0u, kBeamObject210 = 0x764u, kFocus210 = 0x5c4u, kFocusUnit210 = 0x5fcu,
                       kPlanes210 = 0x510u, kTextures210 = 0x6f8u, kBreakDivisor210 = 0x0017c110u,
                       kBreakCount210 = 0x0017caa0u;
#else
    constexpr uint32_t kMode210 = 0x450u, kBeamObject210 = 0x684u, kFocus210 = 0x524u, kFocusUnit210 = 0x554u,
                       kPlanes210 = 0x470u, kTextures210 = 0x634u;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kBreakDivisor210 = 0x00178448u, kBreakCount210 = 0x00178dd8u;
#else
    constexpr uint32_t kBreakDivisor210 = 0x00178f68u, kBreakCount210 = 0x001798f8u;
#endif
#endif

    uint32_t game210() { return load<uint32_t>(kData_Ptr_Game_t210); }
    uint32_t mode210() { return load<uint32_t>(game210() + kMode210); }
    uint64_t sx210b(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    float loadF210b(uint32_t address) { return load<float>(address); }
    float word210(uint32_t bits) { return std::bit_cast<float>(bits); }

    void copyRows210(uint32_t to, uint32_t from)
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

    // outside the cockpit view (mode 0) positions are in thousandths and on the ground plane: x, z *= 0.001, y = 0
    void flatten210(uint32_t v)
    {
        const float scale = word210(0x3a83126eu);
        const float x = loadF210b(v) * scale;
        store<uint32_t>(v + 4u, 0u);
        store<float>(v, x);
        store<float>(v + 8u, loadF210b(v + 8u) * scale);
    }

    // vmul.xyzw vf4 = *a * *b; vaddy.x; vaddz.x; vaddw.x
    float dot210(uint32_t a, uint32_t b)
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

    // |*a - *b| over x, y, z: vsub.xyz vf5 = vf4 - vf5; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q, vf5x
    float distance210(uint32_t a, uint32_t b)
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

    // the object at +0x684 (+0x764) of the owner, through its virtual slot: the word the returned pointer names
    uint32_t virtualWord210(uint32_t owner, uint32_t slot)
    {
        const uint32_t object = load<uint32_t>(owner + kBeamObject210);
        const uint32_t entry = load<uint32_t>(object) + slot;
        const int32_t adjust = load<int16_t>(entry);
        const uint32_t function = load<uint32_t>(entry + 4u);
        return ::ga2::call<uint32_t(uint32_t)>(function, object + static_cast<uint32_t>(adjust));
    }
}

// orig mugen-1 0x001782f8, eigou-1 0x0017bfc0, eigou-2 0x00178e18; cluster C01904
// descriptive name: draws the trail of the object at a0 as a beam. Returns 1. The stack matrices and vectors the callees
// read keep their places. Frame 0x330: s0 +0x2c0 .. s7 +0x2f8, fp +0x300, ra +0x308, f20 +0x310, f21 +0x318, f22 +0x320.
int32_t Game_DrawBeamTrail_C01904(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x330u);
    w114::save(frame, 0x2d0u, w114::kS2);
    w114::save(frame, 0x2c0u, w114::kS0);
    w114::save(frame, 0x2c8u, w114::kS1);
    w114::save(frame, 0x2d8u, w114::kS3);
    w114::save(frame, 0x2e0u, w114::kS4);
    w114::save(frame, 0x2e8u, w114::kS5);
    w114::save(frame, 0x2f0u, 22);
    w114::save(frame, 0x2f8u, 23);
    w114::save(frame, 0x300u, 30);
    w114::save(frame, 0x308u, w114::kRa);
    store<float>(frame.addr() + 0x320u, ::ga2::g_env.ctx->f[22]);
    store<float>(frame.addr() + 0x318u, ::ga2::g_env.ctx->f[21]);
    store<float>(frame.addr() + 0x310u, ::ga2::g_env.ctx->f[20]);
    const uint32_t sp = frame.addr();
    const uint32_t o = self.addr;

    if (load<uint32_t>(o + 0x20cu) == 0u)
        return 1;
    if (mode210() == 0u && load<uint32_t>(o + 0x198u) == 0u)
        return 1;

    // t3: the owner is the unit the cockpit view looks from
    bool inside = false;
    if (load<uint32_t>(o + 0x19cu) != 0u)
    {
        if (Game_TestUnitPointAgainstPlanes(gptr<void>(load<uint32_t>(o + 0x19cu))) != 0)
        {
            if (load<uint32_t>(virtualWord210(load<uint32_t>(o + 0x19cu), 0x60u)) == 0u)
                return 1;
        }
        const uint32_t mode = mode210();
        if (mode == 2u || mode == 5u)
        {
            if (load<uint32_t>(virtualWord210(load<uint32_t>(o + 0x19cu), 0x60u)) == 0u)
                return 1;
        }
        const uint32_t game = game210();
        const uint32_t owner = load<uint32_t>(o + 0x19cu);
        if (owner == load<uint32_t>(load<uint32_t>(game + kFocus210) + 0x28u) && load<uint32_t>(game + kMode210) == 3u)
            inside = true;
        else
            inside = load<uint32_t>(owner + 0x168u) == load<uint32_t>(game + kFocusUnit210) &&
                     load<uint32_t>(game + kMode210) == 1u;
    }

    const int32_t every = load<int32_t>(o + 0x180u);
    const int32_t ring = load<int32_t>(o + 0x17cu);
    if (every == 0)
        trap::breakAt(kBreakDivisor210, kBreakDivisor210 - 4u);
    const int32_t stride = trap::divLo(ring, every); // s5

    // the bounds of every second stride of the ring, their centre (+0x230) and radius (+0x240), every fourth call
    if (mode210() != 0u && !inside)
    {
        if (load<int32_t>(o + 0x22cu) >= 4)
        {
            ::ga2::store128(sp, ::ga2::load128(o + 0x1f0u));
            ::ga2::store128(sp + 0x10u, ::ga2::load128(o + 0x1f0u));
            const uint32_t count = load<uint32_t>(o + 0x17cu);
            if (stride < static_cast<int32_t>(count))
            {
                const uint32_t head = load<uint32_t>(o + 0x208u);
                const uint32_t history = load<uint32_t>(o + 0x200u);
                const uint32_t mask = count - 1u;
                const uint32_t step = static_cast<uint32_t>(stride) << 1;
                uint32_t index = static_cast<uint32_t>(stride);
                do
                {
                    const uint32_t row = history + (((head - index - 1u) & mask) << 6) + 0x30u;
                    for (uint32_t axis = 0; axis < 3u; ++axis)
                    {
                        const uint32_t high = sp + 0x10u + 4u * axis;
                        const uint32_t low = sp + 4u * axis;
                        store<float>(high, std::max(loadF210b(high), loadF210b(row + 4u * axis)));
                        store<float>(low, std::min(loadF210b(low), loadF210b(row + 4u * axis)));
                    }
                    index += step;
                } while (static_cast<int32_t>(index) < static_cast<int32_t>(count));
            }
            {
                vu::Vec vf4 = vu::lqc2(sp + 0x10u);
                const vu::Vec vf5 = vu::lqc2(sp);
                vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
                vu::set(4, vf4);
                vu::set(5, vf5);
                vu::sqc2(o + 0x230u, vf4);
            }
            {
                vu::Vec vf4 = vu::lqc2(o + 0x230u);
                const vu::Vec vf5 = vu::qmtc2AfterMfc1(0.5f, 25);
                vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
                vu::set(4, vf4);
                vu::set(5, vf5);
                vu::sqc2(o + 0x230u, vf4);
            }
            {
                vu::Vec vf4 = vu::lqc2(sp + 0x10u);
                const vu::Vec vf5 = vu::lqc2(sp);
                vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
                vu::sqc2(sp + 0x20u, vf4);
                vf4 = vu::lqc2(sp + 0x20u);
                vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
                vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
                vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
                vu::set(4, vf4);
                vu::set(5, vf5);
                vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
                store<float>(o + 0x240u, vu::q());
                store<uint32_t>(o + 0x22cu, 0u);
            }
        }
        const float radius = loadF210b(o + 0x240u);
        uint32_t plane = game210() + kPlanes210;
        for (int i = 0; i < 6; ++i, plane += 0x10u)
            if (radius < dot210(plane, o + 0x230u))
                return 1;
    }

    // the newest point (stride behind the head) at +0x30, and the near plane at +0x40
    bool newestBehind = true; // the word at sp+0x2a4
    {
        const uint32_t count = load<uint32_t>(o + 0x17cu);
        const uint32_t head = load<uint32_t>(o + 0x208u);
        const uint32_t history = load<uint32_t>(o + 0x200u);
        const uint32_t row = (head + static_cast<uint32_t>(stride)) & (count - 1u);
        ::ga2::store128(sp + 0x30u, ::ga2::load128(history + (row << 6) + 0x30u));
    }
    if (mode210() == 0u)
    {
        const float scale = word210(0x3a83126eu);
        for (uint32_t i = 0; i < 4u; ++i)
            store<float>(sp + 0x30u + 4u * i, loadF210b(sp + 0x30u + 4u * i) * scale);
        store<uint32_t>(sp + 0x34u, 0u);
    }
    {
        const uint32_t mode = mode210();
        store<float>(sp + 0x48u, -1.0f);
        store<float>(sp + 0x4cu, 30.0f);
        store<uint32_t>(sp + 0x40u, 0u);
        store<uint32_t>(sp + 0x44u, 0u);
        if (mode == 0u)
            store<float>(sp + 0x4cu, word210(0x3cf5c28eu));
        else if (mode == 1u)
            store<float>(sp + 0x4cu, 20.0f);
    }
    {
        uint32_t basis[16];
        for (uint32_t i = 0; i < 16u; ++i)
            basis[i] = load<uint32_t>(kData_Mat_BeamPlaneBasis_t210 + 4u * i);
        for (uint32_t row = 0; row < 4u; ++row)
            for (uint32_t column = 0; column < 4u; ++column)
                store<uint32_t>(sp + 0x50u + 16u * row + 4u * column, basis[column * 4u + row]);
        const vu::Vec vf4 = vu::lqc2(sp + 0x50u);
        const vu::Vec vf5 = vu::lqc2(sp + 0x60u);
        const vu::Vec vf6 = vu::lqc2(sp + 0x70u);
        const vu::Vec vf7 = vu::lqc2(sp + 0x80u);
        const vu::Vec vf8 = vu::lqc2(sp + 0x40u);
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
        vu::sqc2(sp + 0x40u, vf9);
    }
    if (0.0f <= dot210(sp + 0x30u, sp + 0x40u))
        newestBehind = false;
    if (!newestBehind && !inside && 0.0f <= dot210(o + 0x1f0u, sp + 0x40u))
        return 1;

    int32_t last = stride;                     // s7
    int32_t total = load<int32_t>(o + 0x17cu); // the word at sp+0x2a8
    bool clipped = false;                      // the word at sp+0x2ac
    ::ga2::store128(sp + 0x90u, ::ga2::load128(o + 0x1f0u));
    if (mode210() == 0u)
        flatten210(sp + 0x90u);
    const float width = loadF210b(o + 0x164u) * loadF210b(o + 0x21cu); // f22
    float trail = width;
    float alpha = loadF210b(o + 0x228u); // f21
    const uint32_t plane = sp + 0x40u;

    // the entry `index` behind the head, translation row, as a point of the trail (w = 1) at `at`
    const auto point = [&](uint32_t at, int32_t index) {
        const uint32_t count = load<uint32_t>(o + 0x17cu);
        const uint32_t head = load<uint32_t>(o + 0x208u);
        const uint32_t history = load<uint32_t>(o + 0x200u);
        const uint32_t row = (head + static_cast<uint32_t>(index)) & (count - 1u);
        ::ga2::store128(at, ::ga2::load128(history + (row << 6) + 0x30u));
    };
    const auto next = [](int32_t a, int32_t b) {
        return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
    };
    const auto minus = [](int32_t a, int32_t b) {
        return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
    };
    // where the segment from the point at sp+a to the one before it (sp+b) crosses the plane, into +0x90
    const auto cut = [&](uint32_t a, uint32_t b) {
        (void)Common_SegmentPlaneIntersect_C00075(gptr<float>(sp + 0x90u), gptr<const float>(plane),
                                                  gptr<const float>(sp + a), gptr<const float>(sp + b));
    };
    if (!inside)
    {
        const int32_t count = load<int32_t>(o + 0x17cu); // s4
        bool previousBehind = false;                     // a2
        for (int32_t index = stride; index < count; index = next(index, stride)) // s0
        {
            point(sp + 0xa0u, index);
            store<float>(sp + 0xacu, 1.0f);
            if (mode210() == 0u)
                flatten210(sp + 0xa0u);
            const float side = dot210(sp + 0xa0u, plane);
            if (newestBehind)
            {
                if (0.0f <= side)
                {
                    total = index;
                    clipped = true;
                    point(sp + 0xb0u, minus(index, stride));
                    store<float>(sp + 0xbcu, 1.0f);
                    if (mode210() == 0u)
                        flatten210(sp + 0xb0u);
                    cut(0xa0u, 0xb0u);
                    break;
                }
                const bool shrink = load<uint32_t>(o + 0x174u) != 0u;
                const bool fade = load<uint32_t>(o + 0x178u) != 0u;
                if (shrink)
                {
                    const float part = static_cast<float>(index) / static_cast<float>(count);
                    trail = (loadF210b(o + 0x164u) * loadF210b(o + 0x21cu)) * part;
                }
                if (fade)
                {
                    const float part = static_cast<float>(index) / static_cast<float>(count);
                    alpha = loadF210b(o + 0x228u) * part;
                }
            }
            else if (side < 0.0f && !previousBehind)
            {
                last = index;
                clipped = true;
                point(sp + 0xb0u, minus(index, stride));
                store<float>(sp + 0xbcu, 1.0f);
                if (mode210() == 0u)
                    flatten210(sp + 0xb0u);
                cut(0xa0u, 0xb0u);
            }
            previousBehind = side < 0.0f;
        }
    }
    else
    {
        const int32_t count = load<int32_t>(o + 0x17cu); // s4
        bool previousBehind = newestBehind;              // a2
        for (int32_t index = stride; index < count; index = next(index, stride))
        {
            point(sp + 0xc0u, index);
            store<float>(sp + 0xccu, 1.0f);
            if (mode210() == 0u)
                flatten210(sp + 0xc0u);
            const float side = dot210(sp + 0xc0u, plane);
            if (side < 0.0f && !previousBehind)
            {
                last = index;
                clipped = true;
                point(sp + 0xd0u, minus(index, stride));
                newestBehind = false;
                store<float>(sp + 0xdcu, 1.0f);
                if (mode210() == 0u)
                    flatten210(sp + 0xd0u);
                cut(0xc0u, 0xd0u);
            }
            previousBehind = side < 0.0f;
        }
    }

    if (!(last < total))
        return 1;
    if (mode210() != 0u)
    {
        const int32_t used = load<int32_t>(kData_Word_BeamBudgetCount_t210);
        if (!(used < load<int32_t>(kData_Word_BeamBudgetLimit_t210)))
            return 1;
        store<uint32_t>(kData_Word_BeamBudgetCount_t210, static_cast<uint32_t>(used) + static_cast<uint32_t>(total));
    }
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    const uint32_t identity = sp + 0xe0u;
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = _mm_shuffle_ps(vf4, vf4, _MM_SHUFFLE(0, 3, 2, 1)); // vmr32
        const vu::Vec vf6 = _mm_shuffle_ps(vf5, vf5, _MM_SHUFFLE(0, 3, 2, 1));
        const vu::Vec vf7 = _mm_shuffle_ps(vf6, vf6, _MM_SHUFFLE(0, 3, 2, 1));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(identity + 0x30u, vf4);
        vu::sqc2(identity + 0x20u, vf5);
        vu::sqc2(identity + 0x10u, vf6);
        vu::sqc2(identity, vf7);
    }
    AxlAddMatrix(1u, gptr<float>(identity));
    (void)Axl_SetRenderParam7_C04746(sx210b(load<uint32_t>(kData_Word_BeamRenderParam_t210)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(2);
    Axl_SetFlag(4);
    if (load<uint32_t>(o + 0x19cu) != 0u && mode210() != 0u)
        Common_DrawBillboard_C01903(self, gptr<float>(identity), trail);
    AxlPlgSetPlugInID(0x2000u);
    ::ga2::call<void()>(load<uint32_t>(Axl_GetObjectPtr().addr + 0x1cu));
    ::ga2::call<void()>(load<uint32_t>(Axl_GetObjectPtr().addr + 0x30u));

    trail = trail * 0.5f;
    alpha = alpha * 128.0f;
    if (stride == 0)
        trap::breakAt(kBreakCount210, kBreakCount210 - 4u);
    const int32_t points = next(trap::divLo(minus(total, last), stride), 1); // sp+0x2b0
    if (load<uint32_t>(o + 0x19cu) != 0u)
    {
        const uint32_t scale = virtualWord210(load<uint32_t>(o + 0x19cu), 0x68u);
        alpha = alpha * loadF210b(scale);
    }
    {
        // the two colour/width keys of the beam: +0x120 (start) and +0x130 (end)
        const int32_t slots = load<int32_t>(o + 0x180u);
        const float all = static_cast<float>(slots);
        const float rest = static_cast<float>(minus(slots, points));
        store<float>(sp + 0x130u, 1.0f);
        const float one = 1.0f / all;
        store<uint32_t>(sp + 0x120u, 0u);
        store<float>(sp + 0x124u, alpha);
        store<float>(sp + 0x134u, trail);
        const float share = one * rest;
        const float widthPart = trail * one;
        const float alphaPart = alpha * one;
        const float alphaRest = alpha * share;
        const float widthRest = trail * share;
        store<float>(sp + 0x138u, widthPart);
        store<float>(sp + 0x128u, alphaPart);
        store<float>(sp + 0x12cu, alphaRest);
        store<float>(sp + 0x13cu, widthRest);
        if (mode210() == 0u)
        {
            const float scale = word210(0x3a83126eu);
            store<float>(sp + 0x13cu, widthRest * scale);
            store<float>(sp + 0x134u, trail * scale);
            store<float>(sp + 0x138u, widthPart * scale);
        }
        for (uint32_t i = 0; i < 3u; ++i)
            store<float>(sp + 0x140u + 4u * i, static_cast<float>(load<uint32_t>(o + 0x168u + 4u * i) >> 1));
    }
    (void)Axl_SubmitBlockWith64Bytes(gptr<void>(sp + 0x120u));
    const uint32_t packet = Axl_FlipPacketBuffer().addr; // s7
    Axl_SetPacketBase(packet + 0x10u);
    (void)Axl_BeamBegin(points, clipped ? static_cast<int32_t>(newestBehind ? 1 : 0) : 0, 0);

    // one control point: entry `row` of the ring, or the matrix staged at `matrix`
    const auto ringRow = [&](uint32_t row) { return load<uint32_t>(o + 0x200u) + (row << 6); };
    const auto distanceAt = [&](uint32_t row) { return load<uint32_t>(o + 0x204u) + (row << 2); };
    const auto rowOf = [&](int32_t index) {
        return (load<uint32_t>(o + 0x208u) + static_cast<uint32_t>(index)) & (load<uint32_t>(o + 0x17cu) - 1u);
    };
    const auto scaled = [&](float length) {
        const float factor = loadF210b(o + 0x164u) * loadF210b(o + 0x194u);
        return ::ga2::fdivS(length, factor);
    };
    const auto stage = [&](uint32_t at, uint32_t row) {
        const uint32_t from = ringRow(row) + 0x30u;
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint32_t>(sp + at + 4u * i, load<uint32_t>(from + 4u * i));
    };
    const float scale = word210(0x3a83126eu);
    const auto flattenBy = [&](uint32_t at) {
        store<float>(sp + at, loadF210b(sp + at) * scale);
        store<uint32_t>(sp + at + 4u, 0u);
        store<float>(sp + at + 8u, loadF210b(sp + at + 8u) * scale);
    };
    int32_t number = 0; // s1
    for (int32_t index = last; !(total < index); index = next(index, stride), ++number) // s0
    {
        const uint32_t row = rowOf(index); // a2
        if (number == 0)
        {
            const uint32_t matrix = sp + 0x160u;
            copyRows210(matrix, ringRow(row));
            if (mode210() == 0u)
                flattenBy(0x190u);
            float t;
            if (!clipped || newestBehind)
            {
                t = loadF210b(distanceAt(row));
                t = t + loadF210b(o + 0x218u);
            }
            else
            {
                const uint32_t a1 = rowOf(next(index, stride)); // head + s0 + s5
                const uint32_t x = load<uint32_t>(sp + 0x90u), y = load<uint32_t>(sp + 0x94u),
                               z = load<uint32_t>(sp + 0x98u);
                store<uint32_t>(sp + 0x190u, x);
                store<uint32_t>(sp + 0x194u, y);
                store<uint32_t>(sp + 0x198u, z);
                const float phase = loadF210b(o + 0x218u);
                const float base = loadF210b(distanceAt(a1)) + phase;
                if (!(points < 3))
                {
                    stage(0x1a0u, a1);
                    if (mode210() == 0u)
                        flattenBy(0x1a0u);
                    const float length = distance210(sp + 0x90u, sp + 0x1a0u);
                    t = base - scaled(length);
                }
                else
                {
                    copyRows210(sp + 0x1b0u, o + 0x1b0u);
                    const uint32_t cx = load<uint32_t>(sp + 0x190u), cy = load<uint32_t>(sp + 0x194u),
                                   cz = load<uint32_t>(sp + 0x198u);
                    const uint32_t distances = distanceAt(row);
                    store<uint32_t>(sp + 0x1a0u, cx);
                    store<uint32_t>(sp + 0x1a4u, cy);
                    store<uint32_t>(sp + 0x1a8u, cz);
                    float along = loadF210b(distances) + loadF210b(o + 0x218u);
                    const float first = distance210(o + 0x1f0u, sp + 0x1a0u);
                    const float factor = loadF210b(o + 0x164u) * loadF210b(o + 0x194u);
                    const uint32_t tx = load<uint32_t>(sp + 0x1e0u), ty = load<uint32_t>(sp + 0x1e4u),
                                   tz = load<uint32_t>(sp + 0x1e8u);
                    const uint32_t mode = mode210();
                    along = along + ::ga2::fdivS(first, factor);
                    store<uint32_t>(sp + 0x1a0u, tx);
                    store<uint32_t>(sp + 0x1a4u, ty);
                    store<uint32_t>(sp + 0x1a8u, tz);
                    if (mode == 0u)
                        flattenBy(0x1a0u);
                    const float second = distance210(sp + 0x90u, sp + 0x1a0u);
                    t = along - ::ga2::fdivS(second, factor);
                }
            }
            AxlBeamAddPoint(gptr<void>(matrix), number, t);
        }
        else if (number == minus(points, 1))
        {
            const uint32_t matrix = sp + 0x1f0u;
            if (clipped && newestBehind)
            {
                copyRows210(matrix, ringRow(row));
                const uint32_t a1 = rowOf(minus(index, stride));
                const uint32_t y = load<uint32_t>(sp + 0x94u), z = load<uint32_t>(sp + 0x98u),
                               x = load<uint32_t>(sp + 0x90u);
                const uint32_t from = ringRow(a1);
                store<uint32_t>(sp + 0x220u, x);
                store<uint32_t>(sp + 0x224u, y);
                store<uint32_t>(sp + 0x228u, z);
                for (uint32_t i = 0; i < 3u; ++i)
                    store<uint32_t>(sp + 0x230u + 4u * i, load<uint32_t>(from + 0x30u + 4u * i));
                if (mode210() == 0u)
                    flattenBy(0x230u);
                const float along = loadF210b(distanceAt(a1)) + loadF210b(o + 0x218u);
                const float length = distance210(sp + 0x90u, sp + 0x230u);
                const float t = along + scaled(length);
                if (mode210() == 0u)
                    flattenBy(0x220u);
                AxlBeamAddPoint(gptr<void>(matrix), number, t);
            }
            else
            {
                const uint32_t previous = clipped ? 0x240u : 0x250u;
                copyRows210(matrix, o + 0x1b0u);
                const uint32_t a2 = rowOf(minus(index, stride));
                stage(previous, a2);
                if (mode210() == 0u)
                    flattenBy(previous);
                const float along = loadF210b(distanceAt(a2)) + loadF210b(o + 0x218u);
                const float length = distance210(o + 0x1f0u, sp + previous);
                const float t = along + scaled(length);
                if (mode210() == 0u)
                    flattenBy(0x220u);
                AxlBeamAddPoint(gptr<void>(matrix), number, t);
            }
        }
        else
        {
            const uint32_t matrix = sp + 0x260u;
            copyRows210(matrix, ringRow(row));
            if (mode210() == 0u)
                flattenBy(0x290u);
            const float t = loadF210b(distanceAt(row)) + loadF210b(o + 0x218u);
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
    {
        const uint32_t game = game210();
        const uint32_t table = load<uint32_t>(o + 0x18cu) * 8u + load<uint32_t>(game + kTextures210);
        (void)Axl_SetRasterTextureStateModified_C04712(sx210b(load<uint32_t>(table + 0x28u)), 0, 8u, 0u, 0u, 0u, 0u);
    }
    Axl_AddCallTag(packet + 0x10u);
    {
        const uint32_t game = game210();
        const uint32_t table = load<uint32_t>(o + 0x18cu) * 8u + load<uint32_t>(game + kTextures210);
        (void)Axl_SetRasterTextureStateModified_C04712(sx210b(load<uint32_t>(table + 0x2cu)), 0, 8u, 0u, 0u, 0u, 0u);
    }
    store<float>(sp + 0x148u, 128.0f);
    store<float>(sp + 0x140u, 128.0f);
    store<float>(sp + 0x144u, 128.0f);
    (void)Axl_SubmitBlockWith64Bytes(gptr<void>(sp + 0x120u));
    Axl_AddCallTag(packet + 0x10u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
