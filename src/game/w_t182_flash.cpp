// t182: the two layer screen flash of a game object.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The compiler's float to u32 conversion (CVT.W.S, with 2^31 handled by hand), then the low byte.
    uint32_t byteOfFloat_C02274(float v)
    {
        const uint32_t word = 2147483648.0f <= v
                                  ? static_cast<uint32_t>(::ga2::cvtWS(v - 2147483648.0f)) | 0x80000000u
                                  : static_cast<uint32_t>(::ga2::cvtWS(v));
        return word & 0xffu;
    }
}

// orig zettai 0x00188e38, mugen-1 0x00196468, mugen-2 0x0018a8d8, eigou-1 0x0019bb18, eigou-2 0x00196fc8; cluster C02274
// Only while the word +0x448 of the game object is non-zero (mugen-1, eigou-2: +0x450, eigou-1: +0x4f0). With the Z test
// state taken off and restored from entry 0 afterwards, draws three full screen rectangles: the level is the sum of the
// floats self +0x84 and +0x8c clamped to 255 and cut to a byte; the first is white at alpha `level` (blend preset 1), then
// alpha blend 1/0/2 is set with the fixed value (level + 256) / 256 times the int self +0x64; the second is black at alpha
// 0x80, followed by blend 2/0/0; the third is the grey (level + 256) / 256 times the int self +0x68 at alpha 0x80.
// Returns 1. Descriptive name. Frame 0x30: locals sp +0, +4, +8; s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28.
int32_t Game_DrawScreenFlash_C02274(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t params = self.addr + 0x60u;
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t active = Game_GetWord448(game);
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t active = field<uint32_t>(game, 0x4f0);
#else
    const uint32_t active = field<uint32_t>(game, 0x450);
#endif
    if (active == 0u)
        return 1;

    const uint32_t sp = frame.addr();
    (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 8u), gptr<uint32_t>(sp + 4u));
    (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
    Axl_SetFlag(4);

    float sum = at<float>(params + 0x24u) + at<float>(params + 0x2cu);
    if (255.0f < sum)
        sum = 255.0f;
    const uint32_t level = byteOfFloat_C02274(sum);
    const auto scaled = [level](uint32_t word) {
        const float ratio = (static_cast<float>(static_cast<int32_t>(level)) + 256.0f) * 0.00390625f;
        return byteOfFloat_C02274(static_cast<float>(static_cast<int32_t>(word)) * ratio);
    };
    const auto rectangle = [] {
        Axl_SetRecordCentered4_2cf4e0(0u, 0u, 0x280u, 0x1e0u, 0u);
        (void)Axl_CopyFloatBlock3ToPacket();
    };

    (void)Gs_SetAlphaPreset(0u, 1u);
    Axl_SetRecordBytes_2cf4e0(0xffu, 0xffu, 0xffu, level);
    rectangle();
    (void)Gs_SetAlphaBlend(0u, 1u, 0u, 2u, 1u, scaled(at<uint32_t>(params + 4u)));

    Axl_SetRecordBytes_2cf4e0(0u, 0u, 0u, 0x80u);
    rectangle();
    const uint32_t grey = scaled(at<uint32_t>(params + 8u));
    (void)Gs_SetAlphaBlend(0u, 2u, 0u, 0u, 1u, 0u);

    Axl_SetRecordBytes_2cf4e0(grey, grey, grey, 0x80u);
    rectangle();
    (void)Gs_SetZStateContext(0u, at<uint32_t>(sp), at<uint32_t>(sp + 8u), at<uint32_t>(sp + 4u));
    return 1;
}
GA2_END_DISC_NS
