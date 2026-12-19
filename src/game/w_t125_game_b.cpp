// t125, game area part B: five routines of the camera / blend family around C02748 (src/game/w_t42_vec.cpp): C02746 and C02747
// (the two ends of the blend by the float at +0x1b8), C02728 (mugen-1, eigou-1, eigou-2) and C07167 (zettai, mugen-2) which place
// the object from the manager's holder entry. All read the global manager object (kData_Ptr_Manager_2cca6c_t125).
// Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "../common/w_t115_vcall.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu = ::ga2::vu0;
using ::ga2::at;
using ::ga2::field;
using ::ga2::floatFromBits;
using ::ga2::gptr;

namespace
{
    // Holder word names the table of the manager object: +0x544 (zettai, mugen-2), +0x554 (mugen-1, eigou-2) or +0x5fc (eigou-1)
    // is the index; the entry comes from Game_GetTableWord178 on mugen-1 and eigou-2, Game_GetTableWord174 elsewhere.
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kIndex = 0x544u, kObject = 0x624u, kBlock = 0x2fcu, kFlag = 0xad0u, kFlagWord = 0x1d0u;
    constexpr uint32_t kFloatA = 0xae0u, kFloatB = 0xae4u, kVecOffset = 0x180u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kIndex = 0x554u, kObject = 0x684u, kBlock = 0x340u, kFlag = 0xca0u, kFlagWord = 0x204u;
    constexpr uint32_t kFloatA = 0xcb0u, kFloatB = 0xcb4u, kVecOffset = 0x190u;
#else // family C: eigou-1
    constexpr uint32_t kIndex = 0x5fcu, kObject = 0x764u, kBlock = 0x360u, kFlag = 0xda0u, kFlagWord = 0x208u;
    constexpr uint32_t kFloatA = 0xdb0u, kFloatB = 0xdb4u, kVecOffset = 0x190u;
#endif

    [[maybe_unused]] uint32_t holderEntry(gptr<void> manager, int32_t index)
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        return Game_GetTableWord178(manager, index);
#else
        return Game_GetTableWord174(manager, index);
#endif
    }

    // The vtable call of both C02746 and C02747: slot `slot` of the object, adjusted this in a0 and the object in a1.
    [[maybe_unused]] uint64_t callObjectSlot(uint32_t object, uint32_t slot)
    {
        const t115::Slot target = t115::slotOf(object, slot);
        return ::ga2::call<uint64_t(gptr<void>, int32_t)>(target.function, gptr<void>(target.self), static_cast<int32_t>(object));
    }
}

// orig zettai 0x001ac870, mugen-1 0x001bbf80, mugen-2 0x001ae310, eigou-1 0x001c19e8, eigou-2 0x001bcb18; cluster C02746
// Descriptive name. The manager's holder entry (Game_GetTableWord174; 178 on mugen-1 and eigou-2) of the index word (+0x544 /
// +0x554 / +0x5fc): the quadword +0x160 of self is copied to +0x180 (lq / sq, t9 holds it), the float +0x15c to +0x1b0 (raw), then
// the entry's object (+0x624 / +0x684 / +0x764) is asked through its vtable slot 0xa8 (ga2::call; a1 = the object) for a record
// whose word +0x20 points to a block with a float at +0x24: that float times 1.8 (0x3fe66666) goes to +0x1b4; then
// Game_CopyQuadFromObjectVfn_C02177(entry, self + 0x190) and the quadword at +0x190 is multiplied by -10.0 (0xc1200000, vmulx
// with the x of vf5 = qmtc2 of t9). Last, when the word +0x1d0 (+0x204 / +0x208) of the entry's block word (+0x2fc / +0x340 /
// +0x360) is not positive the word +0xad0 (+0xca0 / +0xda0) of the entry is cleared. Frame 0x20: s0, s1, s2, ra.
void Game_SnapshotBlendStart_C02746(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 31u);
    const gptr<void> manager(at<uint32_t>(kData_Ptr_Manager_2cca6c_t125));
    const gptr<void> entry(holderEntry(manager, field<int32_t>(manager, kIndex)));
    const uint32_t object = field<uint32_t>(entry, kObject);
    const __m128i quad = ::ga2::load128(self.addr + 0x160u); // lq $t9
    ::ga2::setGpr128(25u, quad);
    ::ga2::store128(self.addr + 0x180u, quad); // sq $t9
    field<uint32_t>(self, 0x1b0u) = field<uint32_t>(self, 0x15cu);
    const uint64_t record = callObjectSlot(object, 0xa8u);
    const uint32_t block = at<uint32_t>(static_cast<uint32_t>(record) + 0x20u);
    const float scaled = field<float>(gptr<void>(block), 0x24u) * floatFromBits(0x3fe66666u);
    field<float>(self, 0x1b4u) = scaled;
    Game_CopyQuadFromObjectVfn_C02177(entry, gptr<void>(self.addr + 0x190u));
    vu::Vec vf4 = vu::lqc2(self.addr + 0x190u);
    const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, floatFromBits(0xc1200000u));
    vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<vu::x>(vf5));
    vu::sqc2(self.addr + 0x190u, vf4);
    vu::set(4, vf4);
    vu::set(5, vf5);
    const uint32_t flags = field<uint32_t>(entry, kBlock);
    if (field<int32_t>(gptr<void>(flags), kFlagWord) <= 0)
        field<uint32_t>(entry, kFlag) = 0u;
}

// orig zettai 0x001ac940, mugen-1 0x001bc050, mugen-2 0x001ae3e0, eigou-1 0x001c1ab8, eigou-2 0x001bcbe8; cluster C02747
// Descriptive name. With t = the float at +0x1b8 (read again after the call): the manager's holder entry as in C02746 (index word
// +0x544; +0x554 on mugen-1 and eigou-2, +0x5fc on eigou-1); when 0.5 <= t the entry's object (+0x624; +0x684, +0x764) is asked through vtable slot 0x68 (ga2::call, a1 = the object) for a float pointer
// that receives 1 - 2 * (t - 0.5). Then +0x150 = (1 - t) * (the entry's float +0xae0, +0xcb0 on B, +0xdb0 on C; the next float +0xae4, +0xcb4, +0xdb4) + t * 0.0, +0x15c
// = (1 - t) * the float +0x1b0 + t * 0.0, +0x154 = (1 - t) * the entry's next float + t * 0.0 (t * 0.0 kept literally), and the
// quadword at +0x160 = +0x180 + (the vector at the entry's block word (+0x2fc / +0x340 / +0x360) + 0x180 (0x190 on B and C) -
// +0x180) * t on xyz (VU0, vf6 = qmtc2 of t). When 1.0 <= t Game_SetWordMember_C01697(manager, 2) follows. The original keeps 0.5
// in f20 across the call (the caller's f20 is saved at +0x20 of the 0x30 byte frame with s0..s2 and ra).
void Game_BlendCgStepToward_C02747(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    auto *const ctx = t115::context();
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 31u);
    t115::spillFloat(frame, 0x20u, 20u);
    const float savedF20 = ctx->f[20];
    const float half = floatFromBits(0x3f000000u);
    ctx->f[20] = half;
    const gptr<void> manager(at<uint32_t>(kData_Ptr_Manager_2cca6c_t125));
    const gptr<void> entry(holderEntry(manager, field<int32_t>(manager, kIndex)));
    float t = field<float>(self, 0x1b8u); // f6
    if (half <= t)
    {
        const uint64_t target = callObjectSlot(field<uint32_t>(entry, kObject), 0x68u);
        float f0 = field<float>(self, 0x1b8u);
        f0 = f0 - half;
        f0 = f0 + f0;
        const float f1 = floatFromBits(0x3f800000u) - f0;
        at<float>(static_cast<uint32_t>(target)) = f1;
        t = field<float>(self, 0x1b8u);
    }
    const float one = floatFromBits(0x3f800000u); // f5
    float f2 = field<float>(entry, kFloatA);
    const float f0 = one - t;
    float f1 = field<float>(self, 0x1b0u);
    const float zero = floatFromBits(0u);
    const uint32_t block = field<uint32_t>(entry, kBlock) + kVecOffset;
    const float tz = t * zero; // f4
    f2 = f0 * f2;
    f1 = f0 * f1;
    f2 = f2 + tz;
    f1 = f1 + tz;
    field<float>(self, 0x150u) = f2;
    float f3 = field<float>(entry, kFloatB);
    field<float>(self, 0x15cu) = f1;
    f3 = f0 * f3;
    f3 = f3 + tz;
    field<float>(self, 0x154u) = f3;
    vu::Vec vf4 = vu::lqc2(self.addr + 0x180u);
    vu::Vec vf5 = vu::lqc2(block);
    const vu::Vec vf6 = t35vu::mfc1Qmtc2(25u, t);
    vf5 = vu::sub<vu::XYZ>(vf5, vf5, vf4);
    vf5 = vu::mul<vu::XYZ>(vf5, vf5, vu::bc<vu::x>(vf6));
    vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
    vu::sqc2(self.addr + 0x160u, vf4);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    if (one <= field<float>(self, 0x1b8u))
        Game_SetWordMember_C01697(gptr<void>(at<uint32_t>(kData_Ptr_Manager_2cca6c_t125)), 2u);
    ctx->f[20] = savedF20;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bb1b8, eigou-1 0x001c0c20, eigou-2 0x001bbd50; cluster C02728 (no code on zettai and mugen-2)
// Descriptive name. The global entry object (kData_Ptr_C02728_t125) is null: nothing. Otherwise a float is taken from the
// object's word +0x684 (+0x764 on eigou-1): its +0x30 when the object's state word +0x16c is 10 (0x14 on eigou-1), else through
// vtable slot 0xa8 (ga2::call, a1 = the object) the float +0x24 of the block word +0x20 of the returned record; its negation n
// and 2n form the vector (0, n, 2n, 0), which is multiplied by the 4x4 matrix at the entry +0x780 (+0x870 on eigou-1; the matrix
// is copied to the frame first) with VU0 (vmulax / vmadday / vmaddaz / vmaddw) and added to the quadword at +0x190 of the entry; the
// sum goes to out + 0, the matrix row 1 (xyz, entry + 0x790; +0x880 on eigou-1) to out + 0x1b0 with 0 at +0x1bc and the quadword at entry + 0x190 to out + 0x1c0.
// Frame 0x70: s0 at 0x50, s1 at 0x58, ra at 0x60.
void Game_BuildEntryVectors_C02728(gptr<void> out)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14u, kObj = 0x764u, kMatrix = 0x870u;
#else
    constexpr uint32_t kState = 10u, kObj = 0x684u, kMatrix = 0x780u;
#endif
    ::ga2::GuestFrame frame(0x70u);
    t115::spill(frame, 0x50u, 16u);
    t115::spill(frame, 0x58u, 17u);
    t115::spill(frame, 0x60u, 31u);
    const gptr<void> entry(at<uint32_t>(kData_Ptr_C02728_t125));
    if (entry.addr == 0u)
        return;
    const uint32_t sp = frame.addr();
    const uint32_t object = field<uint32_t>(entry, kObj);
    float f0;
    if (field<uint32_t>(entry, 0x16cu) == kState)
        f0 = field<float>(gptr<void>(object), 0x30u);
    else
    {
        const uint64_t record = callObjectSlot(object, 0xa8u);
        const uint32_t block = at<uint32_t>(static_cast<uint32_t>(record) + 0x20u);
        f0 = field<float>(gptr<void>(block), 0x24u);
    }
    f0 = -f0;
    at<uint32_t>(sp + 0u) = 0u;
    at<uint32_t>(sp + 0xcu) = 0u;
    const uint32_t copy = sp + 0x10u;
    const float f1 = f0 + f0;
    at<float>(sp + 4u) = f0;
    at<float>(sp + 8u) = f1;
    for (uint32_t i = 0; i < 4u; ++i) // lq t0..t3 / sq: the matrix to the frame
        ::ga2::store128(copy + 0x10u * i, ::ga2::load128(entry.addr + kMatrix + 0x10u * i));
    const vu::Vec vf4 = vu::lqc2(copy + 0x00u);
    const vu::Vec vf5 = vu::lqc2(copy + 0x10u);
    const vu::Vec vf6 = vu::lqc2(copy + 0x20u);
    const vu::Vec vf7 = vu::lqc2(copy + 0x30u);
    const vu::Vec vf8 = vu::lqc2(sp);
    vu::Vec acc = vu::acc();
    acc = vu::mula<vu::XYZW>(acc, vf4, vu::bc<vu::x>(vf8));
    acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
    acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
    const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
    vu::sqc2(sp, vf9);
    const uint32_t position = entry.addr + 0x190u;
    vu::Vec sum = vu::lqc2(sp);
    const vu::Vec vf5b = vu::lqc2(position);
    sum = vu::add<vu::XYZW>(sum, sum, vf5b);
    vu::sqc2(out.addr, sum);
    vu::set(4, sum);
    vu::set(5, vf5b);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::set(8, vf8);
    vu::set(9, vf9);
    vu::setAcc(acc);
    const uint32_t row2x = at<uint32_t>(sp + 0x20u);
    const uint32_t row2y = at<uint32_t>(sp + 0x24u);
    const uint32_t row2z = at<uint32_t>(sp + 0x28u);
    at<uint32_t>(out.addr + 0x1b0u) = row2x;
    at<uint32_t>(out.addr + 0x1b4u) = row2y;
    at<uint32_t>(out.addr + 0x1b8u) = row2z;
    at<uint32_t>(out.addr + 0x1bcu) = 0u;
    ::ga2::setGpr128(25u, ::ga2::load128(position)); // lq t9
    ::ga2::store128(out.addr + 0x1c0u, ::ga2::load128(position));
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001be830, mugen-2 0x001c02d0; cluster C07167 (no code on mugen-1, eigou-1 and eigou-2)
// Descriptive name. When the word +0x160 is not negative: the manager's table entry for it (Game_GetTableWord174; null possible,
// then the matrix is read at guest 0x710 and the call arguments are 0 / 0x180 as the original does) gives the floats +0x180..+0x188 (zero
// when the entry is null) stored to +0x150, +0x154, +0x158 with 1.0 at +0x15c; the vector at +0x170 is multiplied by the 4x4 matrix at
// entry + 0x710 (VU0 vmulax / vmadday / vmaddaz / vmaddw), added to +0x150..+0x158 and stored at +0..+8; then
// Game_CopyQuadFromObjectVfn_C02177(entry, frame + 0x10) and Common_LookAtMatrix_C00076(self + 0x20, self, entry + 0x180 (0x180
// when null), frame + 0x10). Frame 0x40: s0 at 0x20, s1 at 0x28, s2 at 0x30, ra at 0x38.
void Game_PlaceFromHolderEntry_C07167(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    t115::spill(frame, 0x20u, 16u);
    t115::spill(frame, 0x28u, 17u);
    t115::spill(frame, 0x30u, 18u);
    t115::spill(frame, 0x38u, 31u);
    const int32_t index = field<int32_t>(self, 0x160u);
    if (index < 0)
        return;
    const uint32_t sp = frame.addr();
    const gptr<void> manager(at<uint32_t>(kData_Ptr_Manager_2cca6c_t125));
    const uint32_t entry = Game_GetTableWord174(manager, index);
    const uint32_t matrix = entry + 0x710u;
    uint32_t target = entry + 0x180u; // s2
    if (entry != 0u)
    {
        field<uint32_t>(self, 0x150u) = at<uint32_t>(target);
        field<uint32_t>(self, 0x154u) = at<uint32_t>(target + 4u);
        field<uint32_t>(self, 0x15cu) = 0x3f800000u;
        field<uint32_t>(self, 0x158u) = at<uint32_t>(target + 8u);
    }
    else
    {
        target = 0x180u;
        field<uint32_t>(self, 0x150u) = 0u;
        field<uint32_t>(self, 0x154u) = 0u;
        field<uint32_t>(self, 0x158u) = 0u;
        field<uint32_t>(self, 0x15cu) = 0x3f800000u;
    }
    const vu::Vec vf4 = vu::lqc2(matrix + 0x00u);
    const vu::Vec vf5 = vu::lqc2(matrix + 0x10u);
    const vu::Vec vf6 = vu::lqc2(matrix + 0x20u);
    const vu::Vec vf7 = vu::lqc2(matrix + 0x30u);
    const vu::Vec vf8 = vu::lqc2(self.addr + 0x170u);
    vu::Vec acc = vu::acc();
    acc = vu::mula<vu::XYZW>(acc, vf4, vu::bc<vu::x>(vf8));
    acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
    acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
    const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
    vu::sqc2(sp, vf9);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::set(8, vf8);
    vu::set(9, vf9);
    vu::setAcc(acc);
    const float f1 = field<float>(gptr<void>(sp), 0u);
    const float f4 = field<float>(gptr<void>(sp), 4u);
    const float f1b = field<float>(gptr<void>(sp), 8u);
    float f3 = field<float>(self, 0x150u);
    f3 = f3 + f1;
    float f2 = field<float>(self, 0x154u);
    float f0 = field<float>(self, 0x158u);
    f2 = f2 + f4;
    f0 = f0 + f1b;
    field<float>(self, 0u) = f3;
    field<float>(self, 4u) = f2;
    field<float>(self, 8u) = f0;
    const uint32_t up = sp + 0x10u; // s0
    Game_CopyQuadFromObjectVfn_C02177(gptr<void>(entry), gptr<void>(up));
    Common_LookAtMatrix_C00076(gptr<void>(self.addr + 0x20u), gptr<const void>(self.addr), gptr<const void>(target), gptr<const void>(up));
}
#endif
GA2_END_DISC_NS
