// t178: release of a render object's records, placement and aim of a camera object, a random-state step and the turning of an
// object's matrix toward a target. Descriptive names (the program gives none).
#include "ga2gen.h"

#include <cstdint>

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t178.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t sext178g(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
}

// orig zettai 0x001f4900, mugen-1 0x0020dd40, mugen-2 0x001f63b8, eigou-1 0x0021a368, eigou-2 0x0020eaa0; cluster C03916
// Releases the four tree entries at self +4 and, for each of the sixteen records at self +0x18, the record's twelve objects
// (+0x58, destructor through the table at +8 with flag 3) and twelve animations (+0x88, AxlAnimDestroy) and the record
// itself; then the render arrays (C03910). With bit 0 of flags the object itself is released and v0 is that call's, else 0.
uint64_t Game_ReleaseRenderRecords_C03916(gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x38, w114::kRa);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x30, 22u);
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t slot = self.addr + 4u + i * 4u;
        const uint32_t entry = at<uint32_t>(slot);
        if (entry != 0u)
        {
            Game_RemoveTreeEntryAndMaybeFree_C03689(gptr<void>(entry), 3u);
            at<uint32_t>(slot) = 0u;
        }
    }
    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint32_t slot = self.addr + 0x18u + i * 4u;
        const uint32_t record = at<uint32_t>(slot);
        if (record == 0u)
            continue;
        for (uint32_t k = 0; k < 12u; ++k)
        {
            const uint32_t object = at<uint32_t>(record + 0x58u + k * 4u);
            if (object != 0u)
            {
                const uint32_t entry = at<uint32_t>(object + 8u) + 8u;
                const uint32_t adjusted = object + static_cast<uint32_t>(static_cast<int32_t>(::ga2::load<int16_t>(entry)));
                ::ga2::call<void(gptr<void>, uint32_t, gptr<void>)>(at<uint32_t>(entry + 4u), gptr<void>(adjusted), 3u,
                                                                    gptr<void>(object));
            }
            (void)AxlAnimDestroy(sext178g(at<uint32_t>(record + 0x88u + k * 4u)));
        }
        (void)C00060(gptr<void>(record));
        at<uint32_t>(slot) = 0u;
    }
    (void)Game_ReleaseRenderArrays_C03910();
    if ((flags & 1u) == 0u)
        return 0u;
    return C00060(self);
}
GA2_END_DISC_NS

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
// orig mugen-1 0x001c22f8, eigou-1 0x001c98f8, eigou-2 0x001c2e90; cluster C02941
// For a non-negative index at +0x160: looks the object up in the holder's table (+0x174 on eigou-1, else +0x178), takes its
// position +0x190 (zero when absent, and the address 0x190 is then the look-at target) as the base at +0x150, steps the polar
// offset while +0x1a0 is positive, puts the base plus the offset (+0x170) turned by the object's matrix (+0x780, +0x870 on
// eigou-1) into +0, and builds the look-at matrix at +0x20 with the object's up vector.
void Game_PlaceAndAimAtObject_C02941(gptr<void> self)
{
    namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMatrix = 0x870u;
#else
    constexpr uint32_t kMatrix = 0x780u;
#endif
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x40, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t obj = self.addr;
    const int32_t index = field<int32_t>(self, 0x160);
    if (index < 0)
        return;
    const gptr<void> holder(at<uint32_t>(kData_Ptr_Holder_C02941));
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t found = Game_GetTableWord174(holder, index);
#else
    const uint32_t found = Game_GetTableWord178(holder, index);
#endif
    const uint32_t target = found + 0x190u;
    if (found != 0u)
    {
        at<uint32_t>(obj + 0x150u) = at<uint32_t>(target);
        at<uint32_t>(obj + 0x154u) = at<uint32_t>(target + 4u);
        const uint32_t z = at<uint32_t>(target + 8u);
        field<float>(self, 0x15c) = 1.0f;
        at<uint32_t>(obj + 0x158u) = z;
    }
    else
    {
        at<uint32_t>(obj + 0x150u) = 0u;
        field<float>(self, 0x15c) = 1.0f;
        at<uint32_t>(obj + 0x154u) = 0u;
        at<uint32_t>(obj + 0x158u) = 0u;
    }
    const uint32_t lookTarget = found != 0u ? target : 0x190u;
    if (field<int32_t>(self, 0x1a0) > 0)
        Game_StepPolarOffset_C02940(self);
    const uint32_t matrix = found + kMatrix;
    const vu::Vec vf4 = vu::lqc2(matrix), vf5 = vu::lqc2(matrix + 0x10u), vf6 = vu::lqc2(matrix + 0x20u),
                  vf7 = vu::lqc2(matrix + 0x30u), vf8 = vu::lqc2(obj + 0x170u);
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
    vu::sqc2(sp, vf9);
    const uint32_t up = sp + 0x10u;
    const float x = field<float>(self, 0x150) + ::ga2::load<float>(sp);
    const float turnedY = ::ga2::load<float>(sp + 4u);
    const float turnedZ = ::ga2::load<float>(sp + 8u);
    const float y = field<float>(self, 0x154) + turnedY;
    const float z = field<float>(self, 0x158) + turnedZ;
    field<float>(self, 0) = x;
    field<float>(self, 4) = y;
    field<float>(self, 8) = z;
    Game_CopyQuadFromObjectVfn_C02177(gptr<void>(found), gptr<void>(up));
    Common_LookAtMatrix_C00076(gptr<void>(obj + 0x20u), gptr<const void>(obj), gptr<const void>(lookTarget),
                               gptr<const void>(up));
}

// orig mugen-1 0x001ba4d8, eigou-1 0x001bff40, eigou-2 0x001bb070; cluster C02720
// With an entry from C02719: stores it in a global; when its word +0x2f4 kind is 2 or 3 and the distance C02719 wrote is above
// 5000.0 the state at +0x18c is taken at random from three start states. Then the states 0..4 are run in turn (C02722, C02724,
// C02731, C02726, C02732; the state advances modulo 5 after each, also for a state outside 0..4) until one answers non-zero,
// and +0x194 becomes 4.0.
void Game_StepUntilStateAccepts_C02720(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t entry = Game_FindNextEntry_C02719(self, gptr<float>(sp)).addr;
    if (entry == 0u)
        return;
    at<uint32_t>(kData_Word_Entry_C02720) = entry;
    const uint32_t kind = Game_GetWord2F4(gptr<void>(entry));
    if (kind - 2u < 2u && 5000.0f < ::ga2::load<float>(sp))
    {
        const uint32_t copy = sp + 0x10u;
        const uint64_t low = ::ga2::load<uint64_t>(kData_Tbl_States_C02720);
        const uint32_t high = ::ga2::load<uint32_t>(kData_Tbl_States_C02720 + 8u);
        ::ga2::store<uint64_t>(copy, low);
        ::ga2::store<uint32_t>(copy + 8u, high);
        const int32_t pick = static_cast<int32_t>(Common_RandomNext31()) % 3;
        field<uint32_t>(self, 0x18c) = ::ga2::load<uint32_t>(copy + static_cast<uint32_t>(pick) * 4u);
    }
    for (;;)
    {
        uint32_t state = field<uint32_t>(self, 0x18c);
        uint32_t accepted = 0u;
        if (state < 5u)
        {
            switch (state)
            {
            case 0:
                accepted = static_cast<uint32_t>(Game_SetupRandomBurst_C02722(self));
                break;
            case 1:
                accepted = static_cast<uint32_t>(Game_RandomOffsetAroundModel_C02724(self));
                break;
            case 2:
                accepted = Game_UpdateSlot190ByState_C02731(self);
                break;
            case 3:
                accepted = Game_PickRandomOffsetNearLink_C02726(self);
                break;
            default:
                accepted = Game_C02732(self);
                break;
            }
            state = field<uint32_t>(self, 0x18c);
        }
        const int32_t next = static_cast<int32_t>(state + 1u);
        field<int32_t>(self, 0x18c) = next;
        field<int32_t>(self, 0x18c) = next % 5;
        if (accepted != 0u)
            break;
    }
    field<float>(self, 0x194) = 4.0f;
}
GA2_END_DISC_NS
#endif

GA2_BEGIN_DISC_NS
// orig zettai 0x00178738, mugen-1 0x001834b0, mugen-2 0x0017a1d8, eigou-1 0x001873d0, eigou-2 0x00183fd0; cluster C02025
// Turns the object's four matrix rows at +0x70 by the alignment rotation C00067, limited to the program's factor times dt,
// keeping the position row +0xa0. With a target object (C02026) the rotation goes from +0x90 to the unit direction toward the
// target's position (+0x180 in family A, else +0x190); without one, from +0x90 to the vector at +0x190 (+0x1a0 outside family
// A) of the object at +0x54.
void Game_TurnTowardTarget_C02025(gptr<void> self, float dt)
{
    namespace vu = ::ga2::vu0;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kTargetPos = 0x180u, kOwnerDir = 0x190u;
#else
    constexpr uint32_t kTargetPos = 0x190u, kOwnerDir = 0x1a0u;
#endif
    ::ga2::GuestFrame frame(0x100u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    w114::save(frame, 0xd8, w114::kS1);
    w114::save(frame, 0xe0, w114::kS2);
    ::ga2::store<float>(frame.addr() + 0xf0u, ctx->f[20]);
    w114::save(frame, 0xd0, w114::kS0);
    w114::save(frame, 0xe8, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t obj = self.addr;
    const uint32_t found = C02026(self).addr;
    const uint32_t position = obj + 0xa0u;
    const uint32_t rows = obj + 0x70u;

    const auto quadCopy = [ctx](uint32_t to, uint32_t from) { // lq $t9 / sq $t9
        ctx->r[25] = ::ga2::load128(from);
        ::ga2::store128(to, ctx->r[25]);
    };
    const auto identity = [](uint32_t matrix) {
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vu::reg(0), vu::reg(0));
        vf4 = vu::add<vu::W>(vf4, vf4, vu::reg(0));
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(matrix + 0x30u, vf4);
        vu::sqc2(matrix + 0x20u, vf5);
        vu::sqc2(matrix + 0x10u, vf6);
        vu::sqc2(matrix, vf7);
    };
    // rows := matrix applied to each of the four rows (vf4..vf7 are loaded once)
    const auto transform = [rows](uint32_t matrix) {
        const vu::Vec vf4 = vu::lqc2(matrix), vf5 = vu::lqc2(matrix + 0x10u), vf6 = vu::lqc2(matrix + 0x20u),
                      vf7 = vu::lqc2(matrix + 0x30u);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            const vu::Vec vf8 = vu::lqc2(rows + row * 0x10u);
            vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
            const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<3>(vf8));
            vu::set(8, vf8);
            vu::set(9, vf9);
            vu::setAcc(acc);
            vu::sqc2(rows + row * 0x10u, vf9);
        }
    };

    if (found != 0u)
    {
        vu::Vec vf4 = vu::lqc2(found + kTargetPos);
        const vu::Vec target = vu::lqc2(position);
        vf4 = vu::sub<vu::XYZ>(vf4, vf4, target);
        vu::sqc2(sp, vf4);
        vf4 = vu::lqc2(sp);
        vu::Vec vf5 = vu::mul<vu::XYZ>(target, vf4, vf4);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        const float length = vu::sqrt(vu::lane<vu::x>(vf5));
        vf5 = vu::addq<vu::X>(vf5, vu::reg(0), length);
        const float inverse = vu::div(vu::lane<vu::w>(vu::reg(0)), vu::lane<vu::x>(vf5));
        vu::Vec vf6 = vu::sub<vu::XYZW>(vu::reg(6), vu::reg(0), vu::reg(0));
        vf6 = vu::mulq<vu::XYZ>(vf6, vf4, inverse);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::setQ(inverse);
        vu::sqc2(sp, vf6);
        const float factor = ::ga2::load<float>(kData_F32_Turn_C02025);
        quadCopy(sp + 0x50u, obj + 0x90u);
        const uint32_t matrix = sp + 0x10u;
        identity(matrix);
        (void)Common_BuildAlignRotation_C00067(gptr<float>(matrix), gptr<float>(sp + 0x50u), gptr<float>(sp), factor * dt);
        quadCopy(sp + 0x60u, position);
        vu::sqc2(position, vu::reg(0));
        transform(matrix);
        quadCopy(position, sp + 0x60u);
    }
    else
    {
        const uint32_t owner = field<uint32_t>(self, 0x54);
        const float factor = ::ga2::load<float>(kData_F32_Turn_C02025);
        const uint32_t toward = owner + kOwnerDir;
        quadCopy(sp + 0xb0u, obj + 0x90u);
        const uint32_t matrix = sp + 0x70u;
        identity(matrix);
        (void)Common_BuildAlignRotation_C00067(gptr<float>(matrix), gptr<float>(sp + 0xb0u), gptr<float>(toward),
                                               factor * dt);
        quadCopy(sp + 0xc0u, position);
        vu::sqc2(position, vu::reg(0));
        transform(matrix);
        quadCopy(position, sp + 0xc0u);
    }
}
GA2_END_DISC_NS
