// t208: task constructors with a draw record that shows a clone of one of the game's models, and one that moves a point
// by a matrix for a part of a ship.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x19ca90, mugen-1 0x1aa838, mugen-2 0x19e530, eigou-1 0x1afdd8, eigou-2 0x1ab3c0; cluster C02480
// A task of group 0x82 for the ship `owner`: the game's ship count at +0x6c, the clone of a model at +0x64, placed by the
// matrix that the owner's ship object returns (virtual slot at table +0x78). Frame 0x40: s0..s4 +0, ra +0x28, f20 +0x30.
gptr<void> Game_CreateShipModelTask_C02480(uint32_t owner)
{
    ::ga2::GuestFrame frame(0x40u);
    w208::saveRegisters(frame, 5u, 0x28u);
    w208::saveFloats(frame, 1u, 0x30u);
    const uint32_t object = w208::newObject(0x82u, w208::pick(0x19c640u, 0x1aa408u, 0x19e0e0u, 0x1af9a8u, 0x1aaf90u),
                                            w208::pick(0x19ca20u, 0x1aa7c8u, 0x19e4c0u, 0x1afd68u, 0x1ab350u));
    const uint32_t record = w208::newRecord(object);
    const uint32_t data = object + 0x60u;
    w208::armRecord(record, object, w208::pick(0x19c7e0u, 0x1aa598u, 0x19e280u, 0x1afb38u, 0x1ab120u));
    w208::sw(data + 8u, owner);
#if GA2_FAMILY_IS(A)
    const uint32_t count = Game_GetWord448(w208::ptr(w208::lw(kData_GamePtr_t208)));
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t count = w208::lw(w208::lw(kData_GamePtr_t208) + 0x4f0u);
#else
    const uint32_t count = w208::lw(w208::lw(kData_GamePtr_t208) + 0x450u);
#endif
    w208::sw(data + 0xcu, count);
    const uint32_t model = w208::cloneModel(w208::pick(0xc8u, 0xb4u, 0xc8u, 0xb4u, 0xb4u));
    w208::sw(data + 4u, model);
    w208::buildUnitMatrix();
    w208::storeUnitMatrix(model + 0x10u);
    const uint32_t ship = w208::lw(data + 8u);
    const uint32_t matrix = w208::lw(data + 4u) + 0x10u;
    const uint32_t self = w208::lw(ship + w208::kShipSlot);
    const uint32_t table = w208::lw(self) + 0x78u;
    const int16_t adjust = ::ga2::load<int16_t>(table);
    const uint32_t method = w208::lw(table + 4u);
    const uint32_t result = static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t)>(
        method, w208::sx(self + static_cast<uint32_t>(static_cast<int32_t>(adjust)))));
    w208::copyMatrix(matrix, result);
    w208::startModel(data + 4u);
    return gptr<void>(object);
}

// orig zettai 0x19dfd8, mugen-1 0x1abd40, mugen-2 0x19fa78, eigou-1 0x1b12e0, eigou-2 0x1ac8c8; cluster C02503
// The same task for another model, at +0x64, placed by the given matrix (kept at +0x68).
// Frame 0x30: s0..s3 +0, ra +0x20, f20 +0x28.
gptr<void> Game_CreatePlacedModelTask_C02503(gptr<void> placement)
{
    ::ga2::GuestFrame frame(0x30u);
    w208::saveRegisters(frame, 4u, 0x20u);
    w208::saveFloats(frame, 1u, 0x28u);
    const uint32_t object = w208::newObject(0x82u, w208::pick(0x19e1c0u, 0x1abf28u, 0x19fc60u, 0x1b14c8u, 0x1acab0u),
                                            w208::pick(0x19df68u, 0x1abcd0u, 0x19fa08u, 0x1b1270u, 0x1ac858u));
    const uint32_t record = w208::newRecord(object);
    const uint32_t data = object + 0x60u;
    w208::armRecord(record, object, w208::pick(0x19de68u, 0x1abbd0u, 0x19f908u, 0x1b1170u, 0x1ac758u));
    w208::sw(data + 8u, placement.addr);
    const uint32_t model = w208::cloneModel(w208::pick(0xe0u, 0xccu, 0xe0u, 0xccu, 0xccu));
    w208::sw(data + 4u, model);
    w208::buildUnitMatrix();
    w208::storeUnitMatrix(model + 0x10u);
    w208::copyMatrix(w208::lw(data + 4u) + 0x10u, placement.addr);
    w208::startModel(data + 4u);
    return gptr<void>(object);
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x1c9ea8, mugen-2 0x1cb948; cluster C07179
// A task of group 0x82 for a part of `source`: the point (0, 0, source +0xc) moved by the matrix (rotation and
// translation) is kept in the record's data with pointers into a frame copy, and the source's size (+0x1c) is taken from
// the count at value +0x1dc. Frame 0x60: the point before +0, after +0x10, s0..s5 +0x20, ra +0x50, f20 +0x58.
gptr<void> Game_CreatePartTask_C07179(gptr<void> source, gptr<void> value, gptr<void> matrix)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x60u);
    w208::saveRegisters(frame, 6u, 0x50u, 0x20u);
    w208::saveFloats(frame, 1u, 0x58u);
    const uint32_t sp = frame.addr();
    const uint32_t object = w208::newObject(0x82u, w208::pick(0x1c8cd0u, 0u, 0x1ca770u, 0u, 0u),
                                            w208::pick(0x1ca108u, 0u, 0x1cbba8u, 0u, 0u));
    (void)w208::newRecord(object);
    const uint32_t data = object + 0x60u;
    const uint32_t record = w208::lw(data);
    const float x = w208::lf(matrix.addr + 0x30u);
    const float y = w208::lf(matrix.addr + 0x34u);
    const float z = w208::lf(matrix.addr + 0x38u);
    const float forward = w208::lf(source.addr + 0xcu);
    w208::sw(record + 0x20u, w208::pick(0x1c8ef0u, 0u, 0x1ca990u, 0u, 0u));
    w208::sw(record + 0x24u, object);
    w208::sf(sp, x);
    w208::sf(sp + 4u, y);
    w208::sf(sp + 8u, z);
    w208::sf(sp + 0xcu, 1.0f);
    w208::sf(sp + 0x18u, forward);
    w208::sf(sp + 0x1cu, 0.0f);
    w208::sw(data + 4u, source.addr);
    w208::sf(sp + 0x10u, 0.0f);
    w208::sf(sp + 0x14u, 0.0f);
    vu::set(4u, vu::lqc2(matrix.addr));
    vu::set(5u, vu::lqc2(matrix.addr + 0x10u));
    vu::set(6u, vu::lqc2(matrix.addr + 0x20u));
    vu::set(7u, vu::lqc2(matrix.addr + 0x30u));
    vu::set(8u, vu::lqc2(sp + 0x10u));
    vu::setAcc(vu::mula<vu::XYZW>(vu::acc(), vu::reg(4u), vu::bc<0>(vu::reg(8u))));
    vu::setAcc(vu::madda<vu::XYZW>(vu::acc(), vu::reg(5u), vu::bc<1>(vu::reg(8u))));
    vu::setAcc(vu::madda<vu::XYZW>(vu::acc(), vu::reg(6u), vu::bc<2>(vu::reg(8u))));
    vu::set(9u, vu::madd<vu::XYZW>(vu::reg(9u), vu::acc(), vu::reg(7u), vu::bc<3>(vu::reg(8u))));
    vu::sqc2(sp + 0x10u, vu::reg(9u));
    vu::set(4u, vu::lqc2(sp + 0x10u));
    vu::set(5u, vu::lqc2(sp));
    vu::set(4u, vu::add<vu::XYZ>(vu::reg(4u), vu::reg(4u), vu::reg(5u)));
    vu::sqc2(sp + 0x10u, vu::reg(4u));
    w208::sw(data + 0x28u, matrix.addr);
    w208::sf(data + 8u, w208::lf(sp));
    w208::sw(data + 0x20u, value.addr);
    w208::sw(data + 0x2cu, 1u);
    w208::sf(data + 0xcu, w208::lf(sp + 4u));
    w208::sf(data + 0x10u, w208::lf(sp + 8u));
    w208::sf(data + 0x14u, w208::lf(sp + 0x10u));
    w208::sf(data + 0x18u, w208::lf(sp + 0x14u));
    w208::sf(data + 0x1cu, w208::lf(sp + 0x18u));
    w208::sf(data + 0x24u, w208::lf(source.addr + 0x18u));
    const uint32_t light = w208::lw(kData_CraftLight_t208);
    w208::sw(data + 0x34u, 0u);
    w208::sw(data + 0x30u, light);
    w208::sw(data + 0x38u, 0u);
    vu::sqc2(object + 0xa0u, vu::reg(0u));
    const uint32_t taken = w208::lw(source.addr + 0x1cu);
    const uint32_t left = w208::lw(value.addr + 0x1dcu);
    const uint32_t linked = w208::lw(data);
    w208::sw(value.addr + 0x1dcu, left - taken);
    w208::sw(linked + 0x18u, 1u);
    w208::sw(linked + 0x10u, 1u);
    w208::sw(linked + 0x14u, 0u);
    return gptr<void>(object);
}
#endif
GA2_END_DISC_NS
