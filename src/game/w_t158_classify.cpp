// Wave t158, game: a bounding sphere carried into world space and classified against six planes.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t158_assert.h"
#include "ga2/data_addr_wave_t158.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x001e5460, mugen-1 0x001fdb40, mugen-2 0x001e6f08, eigou-1 0x00208378, eigou-2 0x001fe720; cluster C03686
// descriptive name: the point of the object at self +0x18 (+0x18..+0x20, radius +0x24) is transformed (w = 1) by the matrix
// at +0x70 of the node self +0x10 and classified against the six planes (C00073). The vector lives at sp +0.
int32_t Game_ClassifyWorldSphere_C03686(uint64_t self, uint64_t planes)
{
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x28, w114::kRa);
    if (self == 0u)
        w158::assertionFailed(kData_Str_AssertFmt_C03686_t158, kData_Str_AssertFile_C03686_t158, 0x266u,
                              kData_Str_AssertFunc1_C03686_t158, kData_Str_AssertExpr1_C03686_t158,
                              kAddr_Game_ClassifyWorldSphere_C03686 + 0x48u);
    const uint32_t object = load<uint32_t>(static_cast<uint32_t>(self) + 0x18u);
    const uint32_t sp = frame.addr();
    const uint32_t x = load<uint32_t>(object + 0x18u);
    const uint32_t node = load<uint32_t>(static_cast<uint32_t>(self) + 0x10u);
    store<uint32_t>(sp + 0x0u, x);
    store<uint32_t>(sp + 0x4u, load<uint32_t>(object + 0x1cu));
    const uint32_t z = load<uint32_t>(object + 0x20u);
    store<uint32_t>(sp + 0xcu, 0x3f800000u);
    store<uint32_t>(sp + 0x8u, z);
    if (node == 0u)
        w158::assertionFailed(kData_Str_AssertFmt_C03686_t158, kData_Str_AssertFile_C03686_t158, 0x225u,
                              kData_Str_AssertFunc2_C03686_t158, kData_Str_AssertExpr2_C03686_t158,
                              kAddr_Game_ClassifyWorldSphere_C03686 + 0xa4u);
    const uint32_t matrix = node + 0x70u;
    const vu0::Vec vf4 = vu0::lqc2(matrix);
    const vu0::Vec vf5 = vu0::lqc2(matrix + 0x10u);
    const vu0::Vec vf6 = vu0::lqc2(matrix + 0x20u);
    const vu0::Vec vf7 = vu0::lqc2(matrix + 0x30u);
    const vu0::Vec vf8 = vu0::lqc2(sp);
    vu0::Vec acc = vu0::mula<vu0::XYZW>(vu0::acc(), vf4, vu0::bc<vu0::x>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, vf5, vu0::bc<vu0::y>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, vf6, vu0::bc<vu0::z>(vf8));
    const vu0::Vec vf9 = vu0::madd<vu0::XYZW>(vu0::reg(9), acc, vf7, vu0::bc<vu0::w>(vf8));
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
    vu0::sqc2(sp, vf9);
    const float radius = load<float>(object + 0x24u);
    return Common_ClassifyAgainstSixPlanes_C00073(::ga2::gptr<float>(static_cast<uint32_t>(planes)), ::ga2::gptr<float>(sp), radius);
}

GA2_END_DISC_NS
