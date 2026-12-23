// t222: the draw of an effect model that follows its parent's matrix (C02478 and C02484, the same code twice).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/vu0.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
    uint64_t sx222m(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPosition222 = 0x180u, kMatrixAt222 = 0x710u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPosition222 = 0x190u, kMatrixAt222 = 0x870u, kViewMode222 = 0x4f0u;
#else
    constexpr uint32_t kPosition222 = 0x190u, kMatrixAt222 = 0x780u, kViewMode222 = 0x450u;
#endif

    uint32_t viewMode222()
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_Game_t222)));
#else
        return load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t222) + kViewMode222);
#endif
    }

    // vsub vf4 = vf0 - vf0; vadd.w vf4 += vf0; three vmr32: the identity matrix at `to`
    void identity222m(uint32_t to)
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

    // the four rows at `right` through the matrix at `to`, written back over it (vmulax/vmadday/vmaddaz/vmaddw into vf9)
    void multiply222(uint32_t to, uint32_t right)
    {
        const vu::Vec vf4 = vu::lqc2(to);
        const vu::Vec vf5 = vu::lqc2(to + 0x10u);
        const vu::Vec vf6 = vu::lqc2(to + 0x20u);
        const vu::Vec vf7 = vu::lqc2(to + 0x30u);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            const vu::Vec vf8 = vu::lqc2(right + 0x10u * row);
            vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
            const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<3>(vf8));
            vu::set(8, vf8);
            vu::set(9, vf9);
            vu::setAcc(acc);
            vu::sqc2(to + 0x10u * row, vf9);
        }
    }

    // self+0x64 the model (+0 clump, +8 first atomic node, +0x10 matrix), +0x68 the parent (matrix and position), +0x6c the
    // view mode the matrix was last set for. Frame 0x20: s0..s2 +0..+0x10, ra +0x18.
    int32_t drawModel222(uint32_t self)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t block = self + 0x60u;
        const uint32_t mode = viewMode222();
        if (load<uint32_t>(self + 0x6cu) != mode)
        {
            identity222m(load<uint32_t>(block + 4u) + 0x10u);
            const uint32_t now = viewMode222();
            store<uint32_t>(block + 0xcu, now);
            if (now == 0u)
            {
                const uint32_t model = load<uint32_t>(block + 4u);
                const float shrink = std::bit_cast<float>(0x3a83126eu); // 0.001
                const uint32_t parent = load<uint32_t>(block + 8u);
                store<float>(model + 0x10u, shrink);
                store<float>(model + 0x24u, shrink);
                store<float>(model + 0x38u, shrink);
                const float x = load<float>(parent + kPosition222);
                store<uint32_t>(model + 0x44u, 0u);
                store<float>(model + 0x40u, x * shrink);
                const float z = load<float>(parent + kPosition222 + 8u);
                store<float>(model + 0x48u, z * shrink);
            }
            else
            {
                const uint32_t to = load<uint32_t>(block + 4u) + 0x10u;
                const uint32_t right = load<uint32_t>(block + 8u) + kMatrixAt222;
                multiply222(to, right);
                const uint32_t from = load<uint32_t>(block + 8u) + kPosition222;
                const uint32_t model = load<uint32_t>(block + 4u);
                store<float>(model + 0x40u, load<float>(from));
                store<float>(model + 0x44u, load<float>(from + 4u));
                store<float>(model + 0x48u, load<float>(from + 8u));
            }
        }

        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        (void)Gs_SetAlphaPreset(0u, 1u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(sx222m(load<uint32_t>(kData_Word_EffectParam_t222)));
        Axl_SetFlag(4);
        {
            const uint32_t model = load<uint32_t>(block + 4u);
            (void)EffectModelClumpUpdateFrame(sx222m(load<uint32_t>(model)), gptr<float>(model + 0x10u));
        }
        const uint32_t model = load<uint32_t>(block + 4u);
        const int32_t count = load<int32_t>(load<uint32_t>(model) + 0x1cu);
        uint32_t node = load<uint32_t>(model + 8u);
        if (count > 0)
        {
            int32_t left = count;
            do
            {
                const uint32_t atomic = load<uint32_t>(node);
                (void)AxlAtomicRender(sx222m(atomic));
                left -= 1;
                node = load<uint32_t>(node + 0x18u);
            } while (left != 0);
        }
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }
}

// orig zettai 0x0019c7e0, mugen-1 0x001aa598, mugen-2 0x0019e280, eigou-1 0x001afb38, eigou-2 0x001ab120; cluster C02478
// Draws the effect's model; returns 1.
int32_t Game_DrawFollowModel_C02478(gptr<void> self)
{
    return drawModel222(self.addr);
}

// orig zettai 0x0019ce70, mugen-1 0x001aac00, mugen-2 0x0019e910, eigou-1 0x001b01a0, eigou-2 0x001ab788; cluster C02484
// Draws the effect's model; returns 1.
int32_t Game_DrawFollowModel_C02484(gptr<void> self)
{
    return drawModel222(self.addr);
}
GA2_END_DISC_NS
