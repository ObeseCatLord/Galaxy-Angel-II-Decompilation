// t248: w_t248_sound.cpp
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t per248Sound(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
    {
        const uint32_t values[]{z, m1, m2, e1, e2};
        return values[GA2_DISC];
    }
}

// orig zettai 0x215718, mugen-1 0x22ef48, mugen-2 0x2171c8, eigou-1 0x23bc48, eigou-2 0x22ffb8; cluster C04366
// Polls the pending DMA id; clears the pending word on completion.
int32_t Common_SifDmaPollOnce_C04366()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t p = per248Sound(0x2ce428u, 0x2eaa28u, 0x2cff28u, 0x2f8b28u, 0x2ebae8u);
    if (load<uint32_t>(p) != 0u) {
        if (sceSifDmaStat(load<uint32_t>(per248Sound(0x2cec6cu, 0x2eb26cu, 0x2d076cu, 0x2f936cu, 0x2ec32cu))) >= 0) return 1;
        store<uint32_t>(p, 0u);
    }
    return 0;
}

// orig zettai 0x217108, mugen-1 0x230938, mugen-2 0x218bb8, eigou-1 0x23d638, eigou-2 0x2319a8; cluster C04400
// Releases the pending sound handle under the sound lock.
int32_t Common_ClearSoundHandle_C04400()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    (void)C04410();
    const uint32_t p = per248Sound(0x2ce438u, 0x2eaa38u, 0x2cff38u, 0x2f8b38u, 0x2ebaf8u);
    const uint32_t value = load<uint32_t>(p);
    if (value != 0u) {
        (void)Libc_FreeOrCallHook_C04406(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        store<uint32_t>(p, 0u);
        (void)C04409();
        return 0;
    }
    (void)C04409();
    return -1;
}

// orig zettai 0x246f10, mugen-1 0x260b10, mugen-2 0x2489c0, eigou-1 0x26d850, eigou-2 0x261b80; cluster C05105
// Checks the MPEG word before advancing the ring.
int32_t Common_StreamStep_C05105(gptr<void> unused, gptr<void> self)
{
    
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (Common_ForwardRingTotal_C05103(unused) != 0) return 0;
    return Sce_Mpeg_IsWord4Clear(self) != 0 ? 1 : 0;
}

GA2_END_DISC_NS
