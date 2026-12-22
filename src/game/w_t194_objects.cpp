// Small constructors and the per-frame update of a model object (t194).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x1d39e8, mugen-1 0x1ebc18, mugen-2 0x1d5488, eigou-1 0x1f5c08, eigou-2 0x1ec7f8; cluster C03353
// Updates a model object by dt: with the animation record of +0x54 (none when the index is negative or past the count;
// the record pointer is then 0 and low memory is read) flag bit 1 set, turns the three angles +0x48 (by rate +8),
// +0x40 (rate +0) and +0x44 (rate +4), skipping zero rates, rebuilds the matrix from them; then, when the word +0x5c is set,
// advances and applies the animation of +0x60; finally writes the matrix into the frame of the clump behind +0x58.
// Frame 0x30: s0 +0, s1 +8, ra +0x10, f20 +0x18, f21 +0x20.
int32_t Game_UpdateModelObject_C03353(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[21]);
    ::ga2::store<float>(frame.addr() + 0x18u, ::ga2::g_env.ctx->f[20]);
    const int32_t index = field<int32_t>(self, 0x54u);
    uint32_t record = 0u;
    if (index >= 0 && static_cast<uint32_t>(index) < ::ga2::load<uint32_t>(kData_Word_AnimCount_t194))
        record = ::ga2::load<uint32_t>(kData_Ptr_AnimRecords_t194) + static_cast<uint32_t>(index) * 0xa0u;
    if ((::ga2::load<uint32_t>(record + 0x98u) & 2u) != 0u)
    {
        const uint32_t at = self.addr;
        const auto turn = [&](uint32_t rateOffset, uint32_t angleOffset) {
            const float rate = ::ga2::load<float>(record + rateOffset);
            if (rate == 0.0f)
                return;
            const float step = rate * dt;
            const float wrapped = Axl_WrapAngle(::ga2::load<float>(at + angleOffset) + step);
            ::ga2::store<float>(at + angleOffset, wrapped);
        };
        turn(0x8u, 0x48u);
        turn(0x0u, 0x40u);
        turn(0x4u, 0x44u);
        const gptr<float> matrix(at);
        sceVu0UnitMatrix(matrix);
        sceVu0RotMatrixZ(matrix, matrix, ::ga2::load<float>(at + 0x48u));
        sceVu0RotMatrixX(matrix, matrix, ::ga2::load<float>(at + 0x40u));
        sceVu0RotMatrixY(matrix, matrix, ::ga2::load<float>(at + 0x44u));
    }
    if (Game_IsWord5CNonZero(self) != 0u)
    {
        AxlAnimUpdate(gptr<void>(field<uint32_t>(self, 0x60u)), dt);
        Axl_UpdateClumpFrames(gptr<void>(field<uint32_t>(self, 0x60u)));
    }
    const uint32_t model = field<uint32_t>(self, 0x58u);
    return AxlClumpUpdateFrame(gptr<void>(::ga2::load<uint32_t>(model + 4u)), gptr<float>(self.addr));
}

// orig zettai 0x1dc2a0, mugen-1 0x1f4940, mugen-2 0x1ddd48, eigou-1 0x1fec78, eigou-2 0x1f5520; cluster C03540
// Constructor (CTaskBase, group 0x18): 8 angle entries from +0x48 and 16 from +0x68 are released (-1), 16 records of
// 0x18 bytes from +0xa8 are cleared with -1.0 in the word +0xbc, and +0x228 = -1. Returns the leftover v0 (self + 0x218).
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint32_t Game_ConstructTask_C03540(gptr<void> self)
{
    const uint32_t at = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self, 0x18u, 0u);
    ::ga2::store<uint32_t>(at + 0x8u, kData_Vtbl_Obj3540_t194);
    ::ga2::store<uint32_t>(at + 0x24u, kData_Vtbl_Obj3540Second_t194);
    ::ga2::store<uint32_t>(at + 0x2cu, kData_Vtbl_Obj3540Third_t194);
    for (uint32_t i = 0; i < 8u; ++i)
        (void)Common_AcquireEntryAngle(gptr<void>(at + 0x48u + 4u * i), -1, 0x400u, 0, 0u, 0u);
    for (uint32_t i = 0; i < 16u; ++i)
        (void)Common_AcquireEntryAngle(gptr<void>(at + 0x68u + 4u * i), -1, 0x400u, 0, 0u, 0u);
    const float minusOne = -1.0f;
    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint32_t record = at + 0x18u * i;
        ::ga2::store<uint32_t>(record + 0xa8u, 0u);
        ::ga2::store<uint32_t>(record + 0xb8u, 0u);
        ::ga2::store<uint32_t>(record + 0xb0u, 0u);
        ::ga2::store<float>(record + 0xbcu, minusOne);
        ::ga2::store<uint32_t>(record + 0xb4u, 0u);
        ::ga2::store<uint32_t>(record + 0xacu, 0u);
    }
    ::ga2::store<uint32_t>(at + 0x228u, 0xffffffffu);
    return at + 0x218u;
}

// orig zettai 0x1dd200, mugen-1 0x1f5888, mugen-2 0x1deca8, eigou-1 0x1ffcd8, eigou-2 0x1f6468; cluster C03560
// Constructor (CTaskBase, group 0x19): +0x48 = the head, four 0x1c24 byte objects (C00059, C03268) stored every 0xa0
// bytes from +0x50 with the word +0x5c of each slot cleared, and a sorted node (C00551, callback C06580, key 0x5dc) in
// +0x4c. Returns that node. Frame 0x40: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, s5 +0x28, ra +0x30.
gptr<void> Game_ConstructTask_C03560(gptr<void> self, uint32_t head)
{
    const uint32_t at = self.addr;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x30, w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self, 0x19u, 0u);
    ::ga2::store<uint32_t>(at + 0x8u, kData_Vtbl_Obj3560_t194);
    ::ga2::store<uint32_t>(at + 0x24u, kData_Vtbl_Obj3560Second_t194);
    ::ga2::store<uint32_t>(at + 0x2cu, kData_Vtbl_Obj3560Third_t194);
    ::ga2::store<uint32_t>(at + 0x48u, head);
    ::ga2::store<uint32_t>(at + 0x4cu, 0u);
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const gptr<void> object = C00059(0x1c24u);
        Game_ClearResCacheAndInitPair_C03268(object);
        ::ga2::store<uint32_t>(at + 0x50u + 0xa0u * i, object.addr);
        ::ga2::store<uint32_t>(at + 0xcu + 0x50u + 0xa0u * i, 0u);
    }
    const gptr<void> node = Common_AllocSortedNode(gptr<void>(::ga2::load<uint32_t>(at + 0x48u)),
                                                   kAddr_Game_CallStaticDelegate_C06580, at, 1u, 0x5dcu);
    ::ga2::store<uint32_t>(at + 0x4cu, node.addr);
    return node;
}

// orig zettai 0x207748, mugen-1 0x220f40, mugen-2 0x2091f8, eigou-1 0x22dc40, eigou-2 0x221fb0; cluster C04212
// Constructor (CTaskBase, group 0x1a): +0x4c = the head, a sorted node (C00551, callback C06653, key 0x41a) in +0x50 and a
// buffer (C00061) in +0x58 with its size 0x40 in +0x5c. The record words per disc: two words every 0x14 / 0x1c bytes
// below +0x88 / +0x90, +0x70 and +0xa4 / +0xb4 cleared, buffer 0xe00 / 0x1000. Returns the buffer.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
gptr<void> Game_ConstructTask_C04212(gptr<void> self, uint32_t head)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTop = 0x88u, kStride = 0x14u, kSecond = 0xa4u, kSize = 0xe00u;
#else
    constexpr uint32_t kTop = 0x90u, kStride = 0x1cu, kSecond = 0xb4u, kSize = 0x1000u;
#endif
    const uint32_t at = self.addr;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self, 0x1au, 0u);
    ::ga2::store<uint32_t>(at + 0x2cu, kData_Vtbl_Obj4212Third_t194);
    ::ga2::store<uint32_t>(at + 0x4cu, head);
    ::ga2::store<uint32_t>(at + 0x48u, 0u);
    ::ga2::store<uint32_t>(at + 0x8u, kData_Vtbl_Obj4212_t194);
    ::ga2::store<uint32_t>(at + 0x24u, kData_Vtbl_Obj4212Second_t194);
    for (uint32_t i = 0; i < 2u; ++i)
        ::ga2::store<uint32_t>(at + kTop - kStride * i, 0u);
    const uint32_t list = ::ga2::load<uint32_t>(at + 0x4cu);
    ::ga2::store<uint32_t>(at + 0x70u, 0u);
    ::ga2::store<uint32_t>(at + kSecond, 0u);
    const gptr<void> node =
        Common_AllocSortedNode(gptr<void>(list), kAddr_Game_CallStaticDelegate_C06653, at, 1u, 0x41au);
    ::ga2::store<uint32_t>(at + 0x50u, node.addr);
    const gptr<void> buffer = C00061(kSize);
    ::ga2::store<uint32_t>(at + 0x58u, buffer.addr);
    ::ga2::store<uint32_t>(at + 0x5cu, 0x40u);
    ::ga2::store<uint32_t>(at + 0x54u, 0u);
    ::ga2::store<uint32_t>(at + 0x60u, 0u);
    return buffer;
}
GA2_END_DISC_NS
