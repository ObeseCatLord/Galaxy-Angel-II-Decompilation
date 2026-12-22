// The constructor of a shot-carrying effect object (t203).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;

#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kUpdate203 = 0x194088u, kDraw203 = 0x195158u, kRecord203 = 0x194cf0u;
    constexpr uint32_t kTargets203 = 0xa64u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUpdate203 = 0x199728u, kDraw203 = 0x19a808u, kRecord203 = 0x19a3a0u;
    constexpr uint32_t kTargets203 = 0xb64u;
#else
    constexpr uint32_t kUpdate203 = 0x194be8u, kDraw203 = 0x195cb8u, kRecord203 = 0x195850u;
    constexpr uint32_t kTargets203 = 0xa64u;
#endif
}

// orig mugen-1 0x001951e0, eigou-1 0x0019a890, eigou-2 0x00195d40; cluster C02247
// Makes the 0x160-byte effect object of group 0x82 for entry `index` of `parent`'s target list: the vtables, the next
// serial number, a 0x28-byte record on the scene's list, the identity matrix in the target's +0x90 and a copy of it at
// +0xa0, the speed, and a 0x270-byte shot object built from a parameter block; counts the parent's shots. Frame 0x90:
// the block +0..+0x34, s0..s5 +0x40..+0x68, ra +0x70, f20 +0x78, f21 +0x80.
gptr<void> Game_NewShotEffect_C02247(gptr<void> parent, int32_t index, float speed)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x60u, w114::kS4);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kS3);
    w114::save(frame, 0x68u, w114::kS5);
    store<float>(frame.addr() + 0x80u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0x70u, w114::kRa);
    store<float>(frame.addr() + 0x78u, ::ga2::g_env.ctx->f[20]);
    const uint32_t owner = parent.addr;
    const uint32_t object = C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, kUpdate203, 0u);
    const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t203);
    store<uint32_t>(object + 0x8u, kData_VTab_Obj8_t203);
    store<uint32_t>(object + 0x24u, kData_VTab_Obj24_t203);
    store<uint32_t>(object + 0x2cu, kData_VTab_Obj2c_t203);
    store<uint32_t>(kData_Word_ObjSerial_t203, serial + 1u);
    store<uint32_t>(object + 0x50u, kDraw203);
    const uint32_t record = C00059(0x28u).addr;
    store<uint32_t>(record, 3u);
    store<uint32_t>(record + 8u, 0u);
    store<uint32_t>(record + 4u, 0u);
    store<uint32_t>(record + 0x1cu, kData_VTab_ShotRecord_t203);
    store<float>(record + 0xcu, 0.0f);
    const uint32_t targetAt = owner + static_cast<uint32_t>(index) * 4u + kTargets203;
    store<uint32_t>(object + 0x60u, record);
    for (const uint32_t off : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
        store<uint32_t>(record + off, 0u);
    C00422(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_Scene_t203) + 4u)), record);

    const uint32_t listed = load<uint32_t>(object + 0x60u);
    const uint32_t target = load<uint32_t>(targetAt);
    store<uint32_t>(listed + 0x18u, 1u);
    store<uint32_t>(listed + 0x10u, 1u);
    store<uint32_t>(listed + 0x14u, 0u);
    store<uint32_t>(listed + 0x20u, kRecord203);
    store<uint32_t>(listed + 0x24u, object);
    store<uint32_t>(object + 0x110u, 0u);
    const vu0::Vec zero = vu0::reg(0);
    vu0::Vec row3 = vu0::sub<vu0::XYZW>(vu0::reg(4), zero, zero);
    row3 = vu0::add<vu0::W>(row3, row3, zero);
    const vu0::Vec row2 = vu0::mr32<vu0::XYZW>(vu0::reg(5), row3);
    const vu0::Vec row1 = vu0::mr32<vu0::XYZW>(vu0::reg(6), row2);
    const vu0::Vec row0 = vu0::mr32<vu0::XYZW>(vu0::reg(7), row1);
    vu0::set(4, row3);
    vu0::set(5, row2);
    vu0::set(6, row1);
    vu0::set(7, row0);
    vu0::sqc2(target + 0x90u + 0x30u, row3);
    vu0::sqc2(target + 0x90u + 0x20u, row2);
    vu0::sqc2(target + 0x90u + 0x10u, row1);
    vu0::sqc2(target + 0x90u, row0);
    store<uint32_t>(object + 0x70u, owner);
    store<uint32_t>(object + 0x74u, 0u);
    vu0::sqc2(object + 0x80u, zero);
    const uint32_t matrix = load<uint32_t>(targetAt) + 0x90u;
    store<float>(object + 0x94u, speed);
    store<uint32_t>(object + 0x98u, 0x417fae14u); // 15.98
    store<float>(object + 0x90u, speed);
    __m128i rows[4];
    for (uint32_t i = 0; i < 4u; ++i)
        rows[i] = ::ga2::load128(matrix + 0x10u * i);
    for (uint32_t i = 0; i < 4u; ++i)
        ::ga2::store128(object + 0xa0u + 0x10u * i, rows[i]);
    vu0::sqc2(object + 0xd0u, zero);
    store<int32_t>(object + 0xe0u, index);
    store<float>(object + 0x118u, static_cast<float>(index) + 0.0f);
    vu0::sqc2(object + 0x120u, zero);
    store<float>(object + 0x124u, 1.0f);

    const uint32_t block = frame.addr();
    store<uint32_t>(block + 0x0cu, 0x80u);
    store<uint32_t>(block + 0x18u, 0x40u);
    store<uint32_t>(block + 0x28u, 3u);
    store<uint32_t>(block + 0x34u, 1u);
    store<uint32_t>(block + 0x04u, 0x80u);
    store<uint32_t>(block + 0x10u, 1u);
    store<uint32_t>(block + 0x14u, 1u);
    store<uint32_t>(block + 0x1cu, 0x40u);
    store<float>(block + 0x20u, 0.0f);
    store<uint32_t>(block + 0x24u, 1u);
    store<float>(block + 0x00u, 15.0f);
    store<uint32_t>(block + 0x08u, 0xffu);
    store<float>(block + 0x2cu, 3000.0f);
    store<float>(block + 0x30u, 50.0f);
    const uint32_t shot = C00059(0x270u).addr;
    const uint64_t second =
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(targetAt) + 0x90u)));
    Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(block), second, 0u);
    store<uint32_t>(object + 0x114u, shot);
    store<float>(shot + 0x250u, 0.0f);
    store<float>(shot + 0x248u, 0.0f);
    store<uint32_t>(object + 0x68u, load<uint32_t>(kData_Word_ShotPair_t203));
    store<uint32_t>(object + 0x6cu, load<uint32_t>(kData_Word_ShotPair_t203));
    const uint32_t shots = load<uint32_t>(owner + kTargets203 + 0x30u);
    store<uint32_t>(owner + kTargets203 + 0x34u, 0u);
    store<uint32_t>(owner + kTargets203 + 0x2cu, 0u);
    store<uint32_t>(owner + kTargets203 + 0x30u, shots + 1u);
    return gptr<void>(object);
}
GA2_END_DISC_NS
#endif
