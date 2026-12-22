// t168, game: two rows-times-matrix turns of an object matrix toward a target (C03070, C03129) and the search for the
// nearest object inside an angle (C03130). The VU0 macro instructions are written on the registers of the call, one helper
// call per instruction, so vf4..vf9, ACC and Q end as the original leaves them.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t168.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::field;
using ::ga2::gptr;
using vu0::Vec;
using vu0::XYZ;
using vu0::XYZW;
using vu0::x;
using vu0::y;
using vu0::z;
using vu0::w;

namespace
{
    // lqc2 / sqc2 on register n
    void load168(unsigned n, uint32_t address) { vu0::set(n, vu0::lqc2(address)); }
    void store168(uint32_t address, unsigned n) { vu0::sqc2(address, vu0::reg(n)); }
    void copy168(uint32_t to, uint32_t from) { ::ga2::store128(to, ::ga2::load128(from)); }

    // vsub.xyz vf<d>, vf<s>, vf<t>
    void sub168(unsigned d, unsigned s, unsigned t)
    {
        vu0::set(d, vu0::sub<XYZ>(vu0::reg(d), vu0::reg(s), vu0::reg(t)));
    }
    // vmul.xyz vf<d>, vf<s>, vf<t>
    void mul168(unsigned d, unsigned s, unsigned t)
    {
        vu0::set(d, vu0::mul<XYZ>(vu0::reg(d), vu0::reg(s), vu0::reg(t)));
    }
    // vaddy.x vf<n> / vaddz.x vf<n>: the sum of the three products into x
    void sumToX168(unsigned n)
    {
        vu0::set(n, vu0::add<vu0::X>(vu0::reg(n), vu0::reg(n), vu0::bc<y>(vu0::reg(n))));
        vu0::set(n, vu0::add<vu0::X>(vu0::reg(n), vu0::reg(n), vu0::bc<z>(vu0::reg(n))));
    }
    // vsqrt Q, vf<n>x; vwaitq; cfc2 $t9, Q; mtc1
    float rootOfX168(unsigned n)
    {
        vu0::setQ(vu0::sqrt(vu0::lane<x>(vu0::reg(n))));
        return vu0::q();
    }

    // The clamp of the cosine to [-1, 1] before acos, in the listing's order of compares.
    float clampCosine168(float value)
    {
        const float one = ::ga2::floatFromBits(0x3F800000u), minus = ::ga2::floatFromBits(0xBF800000u);
        if (!(value < one))
            return one;
        if (value < minus)
            return minus;
        return value;
    }

    // Normalises the xyz of the vector at address (w becomes 0): vf4 the vector, vf5 the length, vf6 the result.
    void normalize168(uint32_t address)
    {
        load168(4, address);
        mul168(5, 4, 4);
        sumToX168(5);
        vu0::setQ(vu0::sqrt(vu0::lane<x>(vu0::reg(5))));
        vu0::set(5, vu0::addq<vu0::X>(vu0::reg(5), vu0::reg(0), vu0::q()));
        vu0::setQ(vu0::div(vu0::lane<w>(vu0::reg(0)), vu0::lane<x>(vu0::reg(5))));
        vu0::set(6, vu0::sub<XYZW>(vu0::reg(6), vu0::reg(0), vu0::reg(0)));
        vu0::set(6, vu0::mulq<XYZ>(vu0::reg(6), vu0::reg(4), vu0::q()));
        store168(address, 6);
    }

    // The code C03070 and C03129 share after the angle is known: when angle > 0.001 and the cross product of the matrix's
    // third row with the difference (at sp + 0) is longer than 0.001, out = in turned by the angle about that axis, with
    // the fourth row of in kept. Stack locals: axis +0x10, quaternion +0x30, copies of in +0x40 and +0x80, matrix +0xc0.
    void turnAbout168(uint32_t sp, uint32_t out, uint32_t in, float angle)
    {
        const float small = ::ga2::floatFromBits(0x3A83126Eu);
        if (!(small < angle))
            return;
        const uint32_t axis = sp + 0x10u;
        load168(4, in + 0x20u);
        load168(5, sp);
        vu0::setAcc(vu0::opmula(vu0::acc(), vu0::reg(4), vu0::reg(5)));
        vu0::set(4, vu0::opmsub(vu0::reg(4), vu0::acc(), vu0::reg(5), vu0::reg(4)));
        store168(axis, 4);
        load168(4, axis);
        mul168(4, 4, 4);
        sumToX168(4);
        if (!(small < rootOfX168(4)))
            return;
        normalize168(axis);
        for (uint32_t row = 0; row < 4u; ++row)
            copy168(sp + 0x40u + 16u * row, in + 16u * row);
        for (uint32_t row = 0; row < 4u; ++row)
            copy168(sp + 0x80u + 16u * row, sp + 0x40u + 16u * row);
        const uint32_t quat = sp + 0x30u, matrix = sp + 0xC0u;
        store168(sp + 0xB0u, 0);
        store168(sp + 0xF0u, 0);
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(axis), angle);
        Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
        normalize168(matrix);
        normalize168(matrix + 0x10u);
        normalize168(matrix + 0x20u);
        ::ga2::store<float>(sp + 0xCCu, 0.0f);
        ::ga2::store<float>(sp + 0xECu, 0.0f);
        ::ga2::store<float>(sp + 0xDCu, 0.0f);
        for (unsigned row = 0; row < 4u; ++row)
            load168(4u + row, matrix + 16u * row);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            load168(8, sp + 0x80u + 16u * row);
            vu0::setAcc(vu0::mula<XYZW>(vu0::acc(), vu0::reg(4), vu0::bc<x>(vu0::reg(8))));
            vu0::setAcc(vu0::madda<XYZW>(vu0::acc(), vu0::reg(5), vu0::bc<y>(vu0::reg(8))));
            vu0::setAcc(vu0::madda<XYZW>(vu0::acc(), vu0::reg(6), vu0::bc<z>(vu0::reg(8))));
            vu0::set(9, vu0::madd<XYZW>(vu0::reg(9), vu0::acc(), vu0::reg(7), vu0::bc<w>(vu0::reg(8))));
            store168(out + 16u * row, 9);
        }
        copy168(out + 0x30u, sp + 0x70u);
    }

    // The shared prologue: the difference to - from at sp + 0 and sp + 0x20, the lengths of the third row and of the
    // difference. Returns through length0 and length1.
    void differenceAndLengths168(uint32_t sp, uint32_t in, uint32_t from, uint32_t to, float &length0, float &length1)
    {
        load168(4, to);
        load168(5, from);
        sub168(4, 4, 5);
        store168(sp, 4);
        load168(4, to);
        load168(5, from);
        sub168(4, 4, 5);
        store168(sp + 0x20u, 4);
        load168(4, in + 0x20u);
        mul168(4, 4, 4);
        sumToX168(4);
        length0 = rootOfX168(4);
        load168(4, sp + 0x20u);
        mul168(4, 4, 4);
        sumToX168(4);
        length1 = rootOfX168(4);
    }

    // acos of the cosine of the angle between the third row of in and the difference at sp + 0x20.
    float angleBetween168(uint32_t sp, uint32_t in, float length0, float length1)
    {
        load168(4, in + 0x20u);
        load168(5, sp + 0x20u);
        mul168(4, 4, 5);
        sumToX168(4);
        const float dot = vu0::lane<x>(vu0::reg(4));
        const float product = length0 * length1;
        return Libc_acosf_C05483(clampCosine168(::ga2::fdivS(dot, product)));
    }
}

// orig mugen-1 0x001cec70, eigou-1 0x001d6320, eigou-2 0x001cf808; cluster C03070
// descriptive name: turns the matrix at in about the axis (its third row) x (to - from) by limit radians when limit >
// 0.001, writing out. The angle between the two is computed (acos) but not used.
void Game_TurnMatrixByStep_C03070(gptr<float> out, gptr<float> in, gptr<float> from, gptr<float> to, float limit)
{
    ::ga2::GuestFrame frame(0x130u);
    const uint32_t sp = frame.addr();
    float length0, length1;
    differenceAndLengths168(sp, in.addr, from.addr, to.addr, length0, length1);
    if (0.0f < length0 && 0.0f < length1)
        (void)angleBetween168(sp, in.addr, length0, length1);
    turnAbout168(sp, out.addr, in.addr, limit);
}

// orig mugen-1 0x001d7cd8, eigou-1 0x001df5a8, eigou-2 0x001d8870; cluster C03129
// descriptive name: as C03070, but the turn is min(limit, angle between the third row and to - from), the angle being 0
// when either length is 0.
void Game_TurnMatrixToward_C03129(gptr<float> out, gptr<float> in, gptr<float> from, gptr<float> to, float limit)
{
    ::ga2::GuestFrame frame(0x130u);
    const uint32_t sp = frame.addr();
    float length0, length1;
    differenceAndLengths168(sp, in.addr, from.addr, to.addr, length0, length1);
    float angle = 0.0f;
    if (0.0f < length0 && 0.0f < length1)
        angle = angleBetween168(sp, in.addr, length0, length1);
    const float turn = limit < angle ? limit : angle;
    turnAbout168(sp, out.addr, in.addr, turn);
}

// orig mugen-1 0x001d8078, eigou-1 0x001df948, eigou-2 0x001d8c10; cluster C03130
// descriptive name: of the objects 0 .. [manager + 0x2b8] (+0x308 on eigou-1) that pass Game_IsSlotFlagA, the one nearest
// to pos (position at +0x190) whose direction from pos is within maxAngle of the third row of view. exclude is skipped and
// is the result when nothing is found. A zero length counts as angle 0.
uint64_t Game_FindNearestInCone_C03130(gptr<void> self, uint64_t exclude, gptr<float> pos, gptr<float> view, float maxAngle)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLast = 0x308u, kAlive = 0x3ECu, kCount = 0x208u;
#else
    constexpr uint32_t kLast = 0x2B8u, kAlive = 0x3BCu, kCount = 0x204u;
#endif
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    uint64_t best = exclude;
    const auto word = [](uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); };
    const uint32_t manager = word(kData_Ptr_AimManager_t168, 0);
    ::ga2::store<uint32_t>(sp + 0x10u, self.addr);
    const int32_t last = static_cast<int32_t>(word(manager, kLast));
    float bestDistance = ::ga2::floatFromBits(word(kData_Float_AimBest_t168, 0));
    if (last < 0)
        return best;
    int32_t index = 0;
    do
    {
        const int32_t current = index++;
        if (Game_IsSlotFlagA(gptr<void>(word(sp, 0x10u)), current) == 0)
            continue;
        const gptr<void> table(word(kData_Ptr_AimManager_t168, 0));
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t found = Game_GetTableWord174(table, current);
#else
        const uint32_t found = Game_GetTableWord178(table, current);
#endif
        const uint64_t wide = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(found)));
        if (exclude == wide || found == 0u)
            continue;
        if (word(found, kAlive) == 0u || static_cast<int32_t>(word(found, kCount)) <= 0)
            continue;
        const uint32_t direction = view.addr + 0x20u, position = found + 0x190u;
        load168(4, position);
        load168(5, pos.addr);
        sub168(4, 4, 5);
        store168(sp, 4);
        load168(4, direction);
        mul168(4, 4, 4);
        sumToX168(4);
        const float length0 = rootOfX168(4);
        load168(4, sp);
        mul168(4, 4, 4);
        sumToX168(4);
        const float length1 = rootOfX168(4);
        float angle = 0.0f;
        if (0.0f < length0 && 0.0f < length1)
        {
            load168(4, direction);
            load168(5, sp);
            mul168(4, 4, 5);
            sumToX168(4);
            const float dot = vu0::lane<x>(vu0::reg(4));
            const float product = length0 * length1;
            angle = Libc_acosf_C05483(clampCosine168(::ga2::fdivS(dot, product)));
        }
        if (!(angle < maxAngle))
            continue;
        load168(4, position);
        load168(5, pos.addr);
        sub168(5, 4, 5);
        mul168(5, 5, 5);
        sumToX168(5);
        const float distance = vu0::lane<x>(vu0::reg(5));
        if (!(distance < bestDistance))
            continue;
        bestDistance = distance;
        best = wide;
    } while (!(last < index));
    return best;
}
GA2_END_DISC_NS
