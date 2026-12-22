// t202: two task constructors of the battle display: one that keeps its owner (C02426) and one that builds a model and a
// shot object at a given position (C03009).
#include "ga2gen.h"

#include "game/w_t199_object.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00199298, mugen-1 0x001a7300, mugen-2 0x0019ad38, eigou-1 0x001ac8a0, eigou-2 0x001a7e88; cluster C02426
// The sibling of C02425: a task of group 0x82 with `owner` at +0x64 (+0x60 and +0x68 cleared); with a positive game word
// the flag bit 0 at +0x3c is set. Frame 0x30: s0..s3 +0, ra +0x20.
gptr<void> Game_CreateOwnerTask_C02426(uint32_t owner)
{
    ::ga2::GuestFrame frame(0x30u);
    w199::saveRegisters(frame, 4u, 0x20u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x198f70u, 0x1a6fd8u, 0x19aa10u, 0x1ac578u, 0x1a7b60u),
                                            w199::pick(0x199390u, 0x1a73f8u, 0x19ae30u, 0x1ac998u, 0x1a7f80u));
    w199::sw(object + 0x64u, owner);
    w199::sw(object + 0x60u, 0u);
    w199::sw(object + 0x68u, 0u);
    const uint32_t game = w199::lw(kData_GamePtr_t199);
    constexpr uint32_t kCount = w199::pick(0x708u, 0xbacu, 0x708u, 0xd98u, 0xbacu);
    if (static_cast<int32_t>(w199::lw(game + kCount)) > 0)
        w199::sw(object + 0x3cu, w199::lw(object + 0x3cu) | 1u);
    return gptr<void>(object);
}

// orig zettai 0x001c2a60, mugen-1 0x001c7048, mugen-2 0x001c4500, eigou-1 0x001ce660, eigou-2 0x001c7be0; cluster C03009
// A task of group 0x82 with a draw record. From +0x60: record, model (+4), first (+8), the position (+0xc, repeated at
// +0x18), a second vector (+0x24), 0 at +0x30, second/third/fourth at +0x34/+0x38/+0x40, the shot object (+0x3c), 1 at
// +0x44. The model gets the identity matrix at +0x10 with the position in its last row. Frame 0xc0: the shot's parameter
// block +0, s0..s7 +0x40, ra +0x80, f20..f26 +0x88.
gptr<void> Game_CreateShotTask_C03009(uint32_t first, uint32_t second, uint32_t third, uint32_t fourth, float x, float y,
                                      float z, float u, float v, float w)
{
    ::ga2::GuestFrame frame(0xc0u);
    w199::saveRegisters(frame, 8u, 0x80u, 0x40u);
    w199::saveFloats(frame, 7u, 0x88u);
    const uint32_t sp = frame.addr();
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x1c23d0u, 0x1c69a8u, 0x1c3e70u, 0x1cdf98u, 0x1c7540u),
                                            w199::pick(0x1c29e8u, 0x1c6fd0u, 0x1c4488u, 0x1ce5e8u, 0x1c7b68u));
    const uint32_t data = object + 0x60u;
    const uint32_t record = w199::newRecord(object);
    w199::sw(data + 0x40u, fourth);
    w199::sw(data + 0x44u, 1u);
    w199::armRecord(record, object, w199::pick(0x1c28c0u, 0x1c6ea8u, 0x1c4360u, 0x1ce4c0u, 0x1c7a40u));
    w199::sw(data + 8u, first);
    w199::sf(data + 0xcu, x);
    w199::sf(data + 0x10u, y);
    w199::sf(data + 0x14u, z);
    w199::sf(data + 0x24u, u);
    w199::sf(data + 0x28u, v);
    w199::sf(data + 0x2cu, w);
    w199::sw(data + 0x34u, second);
    w199::sw(data + 0x38u, third);
    w199::sf(data + 0x18u, x);
    w199::sf(data + 0x1cu, y);
    w199::sf(data + 0x20u, z);
    w199::sf(data + 0x30u, 0.0f);
    constexpr uint32_t kModelName = w199::pick(0xb4u, 0xa0u, 0xb4u, 0xa0u, 0xa0u);
    w199::sw(data + 4u, w199::cloneModel(kModelName));
    w199::startModel(data + 4u);

    const uint32_t matrix = w199::lw(data + 4u) + 0x10u;
    // the parameter block of the shot object
    w199::sw(sp, 0x41200000u); // 10.0
    w199::sw(sp + 0xcu, 0xf0u);
    w199::sw(sp + 0x18u, 0x10u);
    w199::sw(sp + 0x1cu, w199::pick(8u, 8u, 8u, 0x10u, 8u));
    w199::sw(sp + 0x20u, 0x3dccccccu);
    w199::sw(sp + 0x2cu, 0x44960000u); // 1200.0
    w199::sw(sp + 0x30u, 0x41000000u); // 8.0
#if !GA2_FAMILY_IS(A)
    w199::sw(sp + 0x34u, 1u);
#endif
    w199::sw(sp + 4u, 0xf0u);
    w199::sw(sp + 8u, 0xf0u);
    w199::sw(sp + 0x10u, 0u);
    w199::sw(sp + 0x14u, 0u);
    w199::sw(sp + 0x24u, 0u);
    w199::sw(sp + 0x28u, 1u);
    {
        namespace vu = ::ga2::vu0;
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::sqc2(matrix + 0x30u, vf4);
        vu::sqc2(matrix + 0x20u, vf5);
        vu::sqc2(matrix + 0x10u, vf6);
        vu::sqc2(matrix, vf7);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
    }
    const float rowX = w199::lf(data + 0x18u);
    const uint32_t model = w199::lw(data + 4u);
    w199::sf(model + 0x40u, rowX);
    w199::sf(model + 0x44u, w199::lf(data + 0x1cu));
    w199::sf(model + 0x48u, w199::lf(data + 0x20u));

    const uint32_t shot = C00059(w199::pick(0x240u, 0x270u, 0x240u, 0x270u, 0x270u)).addr;
    const uint32_t parent = w199::lw(data + 4u) + 0x10u;
    Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(sp), w199::sx(parent), 0u);
    w199::sw(data + 0x3cu, shot);
    Game_ResetMatrixBuffers(gptr<void>(shot));
    const uint32_t source = w199::lw(data + 4u) + 0x10u;
    Game_SetMatrixWithParent(gptr<void>(w199::lw(data + 0x3cu)), gptr<void>(source), 0.0f);
    return gptr<void>(object);
}
GA2_END_DISC_NS
