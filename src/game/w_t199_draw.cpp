// t199: four task constructors of the battle display: a bare task (C02425), two with a draw record that keep vectors
// (C02994, C03001) and the fourteen part overlay (C02950).
#include "ga2gen.h"

#include "game/w_t199_object.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1991c0, mugen-1 0x1a7228, mugen-2 0x19ac60, eigou-1 0x1ac7c8, eigou-2 0x1a7db0; cluster C02425
// A task of group 0x82 that keeps `owner` at +0x60; with a positive game word the flag bit 0 at +0x3c is set.
// Frame 0x30: s0..s3 +0, ra +0x20.
gptr<void> Game_CreateOwnerTask_C02425(uint32_t owner)
{
    ::ga2::GuestFrame frame(0x30u);
    w199::saveRegisters(frame, 4u, 0x20u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x198f70u, 0x1a6fd8u, 0x19aa10u, 0x1ac578u, 0x1a7b60u),
                                            w199::pick(0x199390u, 0x1a73f8u, 0x19ae30u, 0x1ac998u, 0x1a7f80u));
    w199::sw(object + 0x60u, owner);
    w199::sw(object + 0x64u, 0u);
    w199::sw(object + 0x68u, 0u);
    const uint32_t game = w199::lw(kData_GamePtr_t199);
    constexpr uint32_t kCount = w199::pick(0x708u, 0xbacu, 0x708u, 0xd98u, 0xbacu);
    if (static_cast<int32_t>(w199::lw(game + kCount)) > 0)
        w199::sw(object + 0x3cu, w199::lw(object + 0x3cu) | 1u);
    return gptr<void>(object);
}

// orig zettai 0x1c1510, mugen-1 0x1c5b18, mugen-2 0x1c2fb0, eigou-1 0x1cd0e0, eigou-2 0x1c66b0; cluster C02994
// A task of group 0x91 with a draw record: +0x64 = first, +0x90 = second, the vectors a (+0x68, repeated at +0x74)
// and b (+0x80), and 0 at +0x8c. Frame 0x70: s0..s4 +0, ra +0x28, f20..f26 +0x30.
gptr<void> Game_CreateVectorTask_C02994(uint32_t first, uint32_t second, float ax, float ay, float az, float bx, float by, float bz)
{
    ::ga2::GuestFrame frame(0x70u);
    w199::saveRegisters(frame, 5u, 0x28u);
    w199::saveFloats(frame, 7u, 0x30u);
    const uint32_t object = w199::newObject(0x91u, w199::pick(0x1c0da0u, 0x1c53c8u, 0x1c2840u, 0x1cc968u, 0x1c5f60u),
                                            w199::pick(0x1c16e8u, 0x1c5cf0u, 0x1c3188u, 0x1cd2b8u, 0x1c6888u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::sw(data + 0x30u, second);
    w199::sw(data + 4u, first);
    w199::sf(data + 8u, ax);
    w199::sf(data + 0xcu, ay);
    w199::sf(data + 0x10u, az);
    w199::sf(data + 0x20u, bx);
    w199::sf(data + 0x24u, by);
    w199::sf(data + 0x28u, bz);
    w199::sf(data + 0x2cu, 0.0f);
    w199::sf(data + 0x14u, ax);
    w199::sf(data + 0x18u, ay);
    w199::sf(data + 0x1cu, az);
    w199::armRecord(record, object, w199::pick(0x1c10c8u, 0x1c56d8u, 0x1c2b68u, 0x1ccca0u, 0x1c6270u));
    return gptr<void>(object);
}

// orig zettai 0x1c20f8, mugen-1 0x1c66d0, mugen-2 0x1c3b98, eigou-1 0x1cdcc0, eigou-2 0x1c7268; cluster C03001
// A task of group 0x90 with a draw record, starting from the translation row of `matrix` (at +0x68) with the point
// matrix * (0, 0, self+0x14) + that row at +0x74. Frame 0x60: the two vectors at +0 and +0x10, s0..s5 +0x20, ra +0x50,
// f20 +0x58.
gptr<void> Game_CreateMatrixTask_C03001(gptr<void> self, uint32_t value, gptr<void> matrix)
{
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x60u);
    w199::saveRegisters(frame, 6u, 0x50u, 0x20u);
    w199::saveFloats(frame, 1u, 0x58u);
    const uint32_t object = w199::newObject(0x90u, w199::pick(0x1c1780u, 0x1c5d88u, 0x1c3220u, 0x1cd350u, 0x1c6920u),
                                            w199::pick(0x1c2338u, 0x1c6910u, 0x1c3dd8u, 0x1cdf00u, 0x1c74a8u));
    uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u, sp = frame.addr(), source = self.addr, m = matrix.addr;
    const uint32_t x = w199::lw(m + 0x30u), y = w199::lw(m + 0x34u), z = w199::lw(m + 0x38u);
    const uint32_t depth = w199::lw(source + 0x14u);
    w199::sw(record + 0x20u, w199::pick(0x1c1ab0u, 0x1c60b0u, 0x1c3550u, 0x1cd6a0u, 0x1c6c48u));
    w199::sw(record + 0x24u, object);
    w199::sw(sp, x);
    w199::sw(sp + 4u, y);
    w199::sw(sp + 8u, z);
    w199::sf(sp + 0xcu, 1.0f);
    w199::sw(sp + 0x18u, depth);
    w199::sf(sp + 0x1cu, 0.0f);
    w199::sw(data + 4u, source);
    w199::sf(sp + 0x10u, 0.0f);
    w199::sf(sp + 0x14u, 0.0f);

    vu0::Vec vf4 = vu0::lqc2(m);
    const vu0::Vec row1 = vu0::lqc2(m + 0x10u);
    const vu0::Vec row2 = vu0::lqc2(m + 0x20u);
    const vu0::Vec row3 = vu0::lqc2(m + 0x30u);
    const vu0::Vec vf8 = vu0::lqc2(sp + 0x10u);
    vu0::Vec acc = vu0::acc();
    acc = vu0::mula<vu0::XYZW>(acc, vf4, vu0::bc<vu0::x>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, row1, vu0::bc<vu0::y>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, row2, vu0::bc<vu0::z>(vf8));
    const vu0::Vec vf9 = vu0::madd<vu0::XYZW>(vu0::reg(9), acc, row3, vu0::bc<vu0::w>(vf8));
    vu0::sqc2(sp + 0x10u, vf9);
    vf4 = vu0::lqc2(sp + 0x10u);
    const vu0::Vec vf5 = vu0::lqc2(sp);
    vf4 = vu0::add<vu0::XYZ>(vf4, vf4, vf5);
    vu0::sqc2(sp + 0x10u, vf4);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, row2);
    vu0::set(7, row3);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);

    w199::sw(data + 0x2cu, 1u);
    w199::sw(data + 8u, w199::lw(sp));
    w199::sw(data + 0x28u, m);
    w199::sw(data + 0x20u, value);
    w199::sw(data + 0xcu, w199::lw(sp + 4u));
    record = w199::lw(data);
    w199::sw(data + 0x10u, w199::lw(sp + 8u));
    w199::sw(data + 0x14u, w199::lw(sp + 0x10u));
    w199::sw(data + 0x18u, w199::lw(sp + 0x14u));
    w199::sw(data + 0x1cu, w199::lw(sp + 0x18u));
    w199::sw(data + 0x24u, w199::lw(source + 0x18u));
    w199::sw(data + 0x30u, w199::lw(kData_RayWord_t199));
    w199::sw(record + 0x18u, 1u);
    w199::sw(record + 0x10u, 1u);
    w199::sw(record + 0x14u, 0u);
    return gptr<void>(object);
}

// orig zettai 0x1beed8, mugen-1 0x1c2990, mugen-2 0x1c0978, eigou-1 0x1c9f90, eigou-2 0x1c3528; cluster C02950
// A task of group 0x99 that shows `owner`: the end time of its animation at +0x68, every one of its fourteen parts
// that exists gets a callback pair (the first its own; eigou-1 only looks them up), and it is made visible.
// Frame 0x50: s0..s7 +0, fp +0x40, ra +0x48 (eigou-1: 0x40, s0..s6, ra +0x38).
gptr<void> Game_CreatePartOverlay_C02950(gptr<void> owner, uint32_t extra)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x40u);
    w199::saveRegisters(frame, 7u, 0x38u);
#else
    ::ga2::GuestFrame frame(0x50u);
    w199::saveRegisters(frame, 9u, 0x48u);
#endif
    const uint32_t object = w199::newObject(0x99u, w199::pick(0x1bed30u, 0x1c2898u, 0x1c07d0u, 0x1c9e98u, 0x1c3430u),
                                            w199::pick(0x1bf380u, 0x1c2e18u, 0x1c0e20u, 0x1ca3b8u, 0x1c39b0u));
    const uint32_t data = object + 0x60u;
    w199::sw(data, owner.addr);
    w199::sw(data + 4u, 0u);
    const auto manager = []() -> uint32_t {
        const uint32_t game = w199::lw(kData_GamePtr_t199);
#if GA2_DISC_IS(EIGOU_1)
        return w199::lw(game + 0x500u);
#elif GA2_FAMILY_IS(B)
        return w199::lw(game + 0x460u);
#else
        return Game_GetWord458(gptr<void>(game));
#endif
    };
    const uint32_t first = manager();
    const float end = Cg_GetEndTime(gptr<void>(first), gptr<void>(w199::lw(data)));
    w199::sw(data + 0xcu, extra);
    w199::sf(data + 8u, end);
    w199::sw(data + 0x18u, 0u);
    for (int32_t i = 0; i < 14; ++i)
    {
        const uint32_t part = Cg_FindPart(gptr<void>(manager()), owner, i).addr;
#if !GA2_DISC_IS(EIGOU_1)
        if (part == 0u)
            continue;
        const uint32_t callback = i == 0 ? w199::pick(0x1bf318u, 0x1c2db0u, 0x1c0db8u, 0u, 0x1c3948u)
                                         : w199::pick(0x1bea68u, 0x1c25d0u, 0x1c0508u, 0u, 0x1c3168u);
        Cg_SetPair(gptr<void>(manager()), gptr<void>(part), callback, object);
#else
        (void)part;
#endif
    }
    (void)Cg_SetVisible(gptr<void>(manager()), gptr<void>(w199::lw(data)), 1);
    return gptr<void>(object);
}
GA2_END_DISC_NS
