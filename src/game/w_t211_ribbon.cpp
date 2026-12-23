// Wave t211, game (mugen-1 / eigou): the fading ribbon behind a model that moves over the map screen (C02407). Name
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    // vmul.xyz vf4, vf4, rhs; vaddy.x; vaddz.x: the dot product of vf4 and vf<rhs> in vf4.x
    float dot211(unsigned rhs)
    {
        vu::set(4, vu::mul<vu::XYZ>(vu::reg(4), vu::reg(4), vu::reg(rhs)));
        vu::set(4, vu::add<vu::X>(vu::reg(4), vu::reg(4), vu::bc<vu::y>(vu::reg(4))));
        vu::set(4, vu::add<vu::X>(vu::reg(4), vu::reg(4), vu::bc<vu::z>(vu::reg(4))));
        return vu::lane<vu::x>(vu::reg(4));
    }
    float lengthOf211(uint32_t vector)
    {
        vu::set(4, vu::lqc2(vector));
        vu::setQ(vu::sqrt(dot211(4u)));
        return vu::q();
    }
}

// orig mugen-1 0x001a5718, eigou-1 0x001aaca8, eigou-2 0x001a62a0; cluster C02407 (no zettai, mugen-2)
// The part at +0x60: +4 position, +0x10 three ring points, +0x40 ring index, +0x44 points so far, +0x4C width. Records
// the position (turned by the matrix at state place +0x20) and, from the second point, draws quads of the older points
// widened across the travel direction, fading with age; fades out on long steps and straight upward motion. Always 1.
// eigou-1 does nothing while the game's state word is zero.
uint32_t Game_DrawTrailRibbon_C02407(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x4f0u;
#else
    constexpr uint32_t kState = 0x450u;
#endif
    ::ga2::GuestFrame frame(0xf0u);
    w114::save(frame, 0xa0u, w114::kS4);
    w114::save(frame, 0x80u, w114::kS0);
    w114::save(frame, 0x88u, w114::kS1);
    w114::save(frame, 0x90u, w114::kS2);
    w114::save(frame, 0x98u, w114::kS3);
    w114::save(frame, 0xa8u, w114::kS5);
    w114::save(frame, 0xb0u, 22u);
    w114::save(frame, 0xb8u, 23u);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0xc8u, w114::kRa);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    for (unsigned n = 0; n < 4u; ++n) // f23..f20 at +0xE8 down to +0xD0
        ::ga2::store<float>(frame.addr() + 0xd0u + 8u * n, ctx->f[20u + n]);
    const uint32_t sp = frame.addr();
    const uint32_t part = self.addr + 0x60u;
    const auto game = [] { return ::ga2::load<uint32_t>(kData_Ptr_Game_t211); };
#if GA2_DISC_IS(EIGOU_1)
    if (::ga2::load<uint32_t>(game() + kState) == 0u)
        return 1u;
#endif
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetFrameMask(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 0u);

    // the identity matrix at sp, built from vf0
    vu::set(4, vu::sub<vu::XYZW>(vu::reg(4), vu::reg(0), vu::reg(0)));
    vu::set(4, vu::add<vu::W>(vu::reg(4), vu::reg(4), vu::reg(0)));
    vu::set(5, vu::mr32<vu::XYZW>(vu::reg(5), vu::reg(4)));
    vu::set(6, vu::mr32<vu::XYZW>(vu::reg(6), vu::reg(5)));
    vu::set(7, vu::mr32<vu::XYZW>(vu::reg(7), vu::reg(6)));
    vu::sqc2(sp + 0x30u, vu::reg(4));
    vu::sqc2(sp + 0x20u, vu::reg(5));
    vu::sqc2(sp + 0x10u, vu::reg(6));
    vu::sqc2(sp, vu::reg(7));
    AxlAddMatrix(1u, gptr<float>(sp));
    (void)Axl_SetRenderParam7_C04746(
        static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(kData_Word_RibbonTexture_t211))));
    Axl_SetFlag(1);
    for (const int32_t flag : {3, 5, 6, 7, 8, 2})
        Axl_ClearFlag(flag);
    Axl_SetFlag(4);

    // the position, turned by the place's matrix
    {
        const uint32_t px = ::ga2::load<uint32_t>(part + 4u);
        const uint32_t tableObject = ::ga2::load<uint32_t>(kData_Ptr_MapTable_t211);
        ::ga2::store<uint32_t>(sp + 0x40u, px);
        const uint32_t table = ::ga2::load<uint32_t>(tableObject + 0xcu);
        ::ga2::store<uint32_t>(sp + 0x44u, ::ga2::load<uint32_t>(part + 8u));
        const uint32_t state = ::ga2::load<uint32_t>(game() + kState);
        const uint32_t pz = ::ga2::load<uint32_t>(part + 0xcu);
        const uint32_t matrix = ::ga2::load<uint32_t>(table + (state << 2)) + 0x20u;
        ::ga2::store<float>(sp + 0x4cu, 1.0f);
        ::ga2::store<uint32_t>(sp + 0x48u, pz);
        for (unsigned r = 0; r < 4u; ++r)
            vu::set(4u + r, vu::lqc2(matrix + r * 0x10u));
        vu::set(8, vu::lqc2(sp + 0x40u));
        vu::setAcc(vu::mula<vu::XYZW>(vu::acc(), vu::reg(4), vu::bc<vu::x>(vu::reg(8))));
        vu::setAcc(vu::madda<vu::XYZW>(vu::acc(), vu::reg(5), vu::bc<vu::y>(vu::reg(8))));
        vu::setAcc(vu::madda<vu::XYZW>(vu::acc(), vu::reg(6), vu::bc<vu::z>(vu::reg(8))));
        vu::set(9, vu::madd<vu::XYZW>(vu::reg(9), vu::acc(), vu::reg(7), vu::bc<vu::w>(vu::reg(8))));
        vu::sqc2(sp + 0x40u, vu::reg(9));
    }
    AxlAddMatrix(0u, gptr<float>(sp));

    // the ring: record the position, then the step from the oldest point to it (sp+0x60), and the up axis (sp+0x70)
    uint32_t place;
    {
        const int32_t index = ::ga2::load<int32_t>(part + 0x40u);
        const uint32_t x = ::ga2::load<uint32_t>(sp + 0x40u);
        const uint32_t newer = static_cast<uint32_t>(index) * 12u + part;
        const uint32_t state = ::ga2::load<uint32_t>(game() + kState);
        ::ga2::store<uint32_t>(newer + 0x10u, x);
        const uint32_t tableObject = ::ga2::load<uint32_t>(kData_Ptr_MapTable_t211);
        const uint32_t y = ::ga2::load<uint32_t>(sp + 0x44u);
        const uint32_t table = ::ga2::load<uint32_t>(tableObject + 0xcu);
        ::ga2::store<uint32_t>(newer + 0x14u, y);
        const float z = ::ga2::load<float>(sp + 0x48u);
        ::ga2::store<float>(newer + 0x18u, z);
        const float newerX = ::ga2::load<float>(newer + 0x10u);
        place = ::ga2::load<uint32_t>(table + (state << 2));
        const auto next = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u) % 3;
        const uint32_t older = static_cast<uint32_t>(next) * 12u + part;
        ::ga2::store<float>(sp + 0x60u, newerX - ::ga2::load<float>(older + 0x10u));
        const float olderY = ::ga2::load<float>(older + 0x14u);
        ::ga2::store<float>(sp + 0x64u, ::ga2::load<float>(newer + 0x14u) - olderY);
        const float olderZ = ::ga2::load<float>(older + 0x18u);
        ::ga2::store<float>(sp + 0x6cu, 1.0f);
        const float stepZ = z - olderZ;
        ::ga2::store<uint32_t>(sp + 0x70u, 0u);
        ::ga2::store<uint32_t>(sp + 0x74u, 0u);
        ::ga2::store<float>(sp + 0x78u, 1.0f);
        ::ga2::store<uint32_t>(sp + 0x7cu, 0u);
        ::ga2::store<float>(sp + 0x68u, stepZ);
    }

    // across = step x up, at half the width
    vu::set(4, vu::lqc2(sp + 0x60u));
    vu::set(5, vu::lqc2(sp + 0x70u));
    vu::setAcc(vu::opmula(vu::acc(), vu::reg(4), vu::reg(5)));
    vu::set(4, vu::opmsub(vu::reg(4), vu::acc(), vu::reg(5), vu::reg(4)));
    vu::sqc2(sp + 0x50u, vu::reg(4));
    const float width = ::ga2::load<float>(part + 0x4cu);
    const float across = lengthOf211(sp + 0x50u);
    if (!(across == 0.0f))
    {
        const float scale = ::ga2::fdivS(width * 0.5f, across);
        vu::set(4, vu::lqc2(sp + 0x50u));
        vu::set(5, vu::qmtc2AfterMfc1(scale, 25u));
        vu::set(4, vu::mul<vu::XYZ>(vu::reg(4), vu::reg(4), vu::bc<vu::x>(vu::reg(5))));
        vu::sqc2(sp + 0x50u, vu::reg(4));
    }

    float strength = 1.0f;
    if (::ga2::load<uint32_t>(game() + kState) != 0u)
    {
        const float step = lengthOf211(sp + 0x60u);
        vu::set(4, vu::lqc2(sp + 0x60u));
        vu::set(5, vu::lqc2(sp + 0x70u));
        const float along = dot211(5u);
        const float up = lengthOf211(sp + 0x70u);
        strength = 0x1.f5c28ep-1f - ::ga2::fdivS(along, step * up); // 0x3F7AE147
        strength = strength <= 0.0f ? 0.0f : 1.0f;
        float shortness = (200.0f - step) / 100.0f;
        if (shortness < 0.0f)
            shortness = 0.0f;
        else if (1.0f < shortness)
            shortness = 1.0f;
        strength = strength * shortness;
    }

    const int32_t points = ::ga2::load<int32_t>(part + 0x44u);
    int32_t index = ::ga2::load<int32_t>(part + 0x40u);
    if (!(points < 2))
    {
        Axl_BeginPrimitive_C04761(0x13u);
        int32_t total = ::ga2::load<int32_t>(part + 0x44u);
        for (int32_t i = 0; i < total;)
        {
            const float age = static_cast<float>(total - i) / static_cast<float>(total);
            ++i;
            const uint32_t at = static_cast<uint32_t>(index) * 12u + part;
            Axl_SetVec4(255.0f, 255.0f, 255.0f, age * 64.0f * strength);
            {
                const float cx = ::ga2::load<float>(at + 0x10u);
                const float ax = ::ga2::load<float>(sp + 0x50u) * age;
                const float ay = ::ga2::load<float>(sp + 0x54u) * age;
                const float cy = ::ga2::load<float>(at + 0x14u);
                const float az = ::ga2::load<float>(sp + 0x58u) * age;
                const float cz = ::ga2::load<float>(at + 0x18u);
                (void)Axl_AddChunkPoint_C04765(cx + ax, cy + ay, cz + az);
            }
            {
                const float cx = ::ga2::load<float>(at + 0x10u);
                const float ax = ::ga2::load<float>(sp + 0x50u) * age;
                const float ay = ::ga2::load<float>(sp + 0x54u) * age;
                const float cy = ::ga2::load<float>(at + 0x14u);
                const float az = ::ga2::load<float>(sp + 0x58u) * age;
                const float cz = ::ga2::load<float>(at + 0x18u);
                (void)Axl_AddChunkPoint_C04765(cx - ax, cy - ay, cz - az);
            }
            index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u) % 3;
            total = ::ga2::load<int32_t>(part + 0x44u);
        }
        (void)Axl_CountAndFlush_C04764();
    }
    AxlAddMatrix(0u, gptr<float>(place + 0x20u));
    (void)Gs_SetAlphaPreset(0u, 0u);
    const uint32_t tableObject = ::ga2::load<uint32_t>(kData_Ptr_MapTable_t211);
    const uint32_t mask = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(tableObject + 4u) + 0x40u);
    (void)Gs_SetFrameMask(0u, mask);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1u;
}
#endif

GA2_END_DISC_NS
