// Wave t175, game: the MPEG end code feed, the two buffer usage lines and the step of a speed along a direction. Names are
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <algorithm>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t sx175m(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // cvt.s.w of an unsigned word, as the listing does it: halve (keeping the low bit) and double when bit 31 is set
    float unsignedToFloat175(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value & 1u) | (value >> 1)));
        return half + half;
    }
}

// orig zettai 0x00244118, mugen-1 0x0025dd18, mugen-2 0x00245bc8, eigou-1 0x0026aa20, eigou-2 0x0025ed88; cluster C05026
// descriptive name: in state 2 adds the 4 byte sequence end code to the MPEG stream of the decoder at state +8
// (sceMpegAddBs, tail jump); else v0 is left holding the state.
int32_t Game_AddSequenceEndInState2_C05026()
{
    const int32_t state = at<int32_t>(kData_Obj_MpegState_t175);
    if (state != 2)
        return state;
    return sceMpegAddBs(gptr<void>(kData_Obj_MpegState_t175 + 8u), kData_Str_SequenceEnd_t175, 4);
}

// orig zettai 0x001cc198, mugen-1 0x001e3ca0, mugen-2 0x001cdc38, eigou-1 0x001edbe0, eigou-2 0x001e4880; cluster C03240
// descriptive name (from the format "%-4s: N=%d BUF=%u/%u(%.1f%%)\n" and the names "FACE" and "BG"): for the two objects at
// self +0 and +4, reads the count and the two buffer words and, when the two global words are equal, appends the usage line
// to the text object. The percentage is used / total * 100 (both unsigned).
void Game_AppendBufferUsage_C03240(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x58, 23u);
    w114::save(frame, 0x60, 30u);
    ::ga2::store<float>(sp + 0x70u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x40, w114::kS4);
    w114::save(frame, 0x48, w114::kS5);
    w114::save(frame, 0x50, 22u);
    w114::save(frame, 0x68, w114::kRa);
    at<uint64_t>(sp) = at<uint64_t>(kData_Ptr_BufferNames_t175);
    for (uint32_t i = 0u; i < 2u; ++i)
    {
        const uint32_t slot = self.addr + i * 4u;
        const uint32_t count = Common_GetWord80(gptr<void>(at<uint32_t>(slot)));
        Common_GetWords34And24(gptr<void>(at<uint32_t>(slot)), gptr<uint32_t>(sp + 0x10u), gptr<uint32_t>(sp + 0x14u));
        if (at<uint32_t>(kData_Word_DebugA_t175) != at<uint32_t>(kData_Word_DebugB_t175))
            continue;
        const uint32_t used = at<uint32_t>(sp + 0x10u);
        const uint32_t total = at<uint32_t>(sp + 0x14u);
        const uint32_t name = at<uint32_t>(sp + i * 4u);
        const float percent =
            ::ga2::fdivS(unsignedToFloat175(used), unsignedToFloat175(total)) * ::ga2::floatFromBits(0x42c80000u);
        const uint64_t wide = Libgcc_extendsfdf2(percent);
        Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_DebugText_t175),
                                          gptr<const char>(kData_Str_BufferFmt_t175), sx175m(name), sx175m(count),
                                          sx175m(used), sx175m(total), wide, 0u, percent, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f);
    }
}

// orig zettai 0x00179140, mugen-1 0x00183e38, mugen-2 0x0017abe0, eigou-1 0x00187d58, eigou-2 0x00184958; cluster C02037
// descriptive name: moves the speed at self +0xf0 by rate * dt: up to `lowest` when below it, down to `highest` when above
// it, else down towards `lowest` when the dot of the direction (+0xc0) with `target` is below `brakeBelow`, up towards
// `highest` when it is at least `speedUpFrom`. Then turns the direction towards `target` by at most turnRate * dt,
// normalises it and adds direction * speed * dt to the position at +0xa0.
void Game_SteerAndAdvance_C02037(gptr<void> self, gptr<float> target, float dt, float lowest, float highest, float rate,
                                 float speedUpFrom, float brakeBelow, float turnRate)
{
    const uint32_t s = self.addr;
    const uint32_t direction = s + 0xc0u;
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x58, w114::kS1);
    ::ga2::store<float>(sp + 0x68u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x50, w114::kS0);
    w114::save(frame, 0x60, w114::kRa);
    float speed = at<float>(s + 0xf0u);
    if (speed < lowest)
    {
        speed = speed + rate * dt;
        at<float>(s + 0xf0u) = std::min(speed, lowest);
    }
    else if (highest < speed)
    {
        speed = speed - rate * dt;
        at<float>(s + 0xf0u) = std::max(speed, highest);
    }
    else
    {
        vu::Vec vf4 = vu::lqc2(direction);
        const vu::Vec vf5 = vu::lqc2(target.addr);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        const float dot = vu::lane<vu::x>(vf4);
        if (dot < brakeBelow)
        {
            speed = speed - rate * dt;
            at<float>(s + 0xf0u) = std::max(lowest, speed);
        }
        else if (speedUpFrom <= dot)
        {
            speed = speed + rate * dt;
            at<float>(s + 0xf0u) = std::min(highest, speed);
        }
    }

    t35vu::makeIdentity(sp);
    (void)Common_BuildAlignRotation_C00067(gptr<float>(sp), gptr<float>(direction), target, turnRate * dt);
    t35vu::multiplyRows(direction, sp, direction, 1);
    {
        const vu::Vec vf4 = vu::lqc2(direction);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        vf6 = t35vu::normalise(vf4, vf5, vf6);
        vu::sqc2(direction, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
    }
    const float step = at<float>(s + 0xf0u) * dt;
    vu::Vec vf4 = vu::lqc2(direction);
    const vu::Vec scale = t35vu::mfc1Qmtc2(25, step);
    vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(scale));
    vu::sqc2(sp + 0x40u, vf4);
    vf4 = vu::lqc2(s + 0xa0u);
    const vu::Vec vf5 = vu::lqc2(sp + 0x40u);
    vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::sqc2(s + 0xa0u, vf4);
}
GA2_END_DISC_NS
