// t182: two render parameter setters (on C04723) and the counted flush of one object's packet.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00230630, mugen-1 0x0024a090, mugen-2 0x002320e0, eigou-1 0x00256d90, eigou-2 0x0024b100; cluster C04747
// Sets render parameter 7 from `data` with its float at +0xc multiplied by `scale` for the duration of the call: the
// product is stored in the call's delay slot and the old value restored afterwards. Returns the setter's v0. Descriptive
// name. Frame 0x20: s0 +0, ra +8, f20 +0x10.
uint64_t Axl_SetScaledParam7_C04747(gptr<void> data, float scale)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (const R5900Context *ctx = ::ga2::g_env.ctx)
        ::ga2::store<float>(frame.addr() + 0x10u, ctx->f[20]);
    const float original = at<float>(data.addr + 0xcu);
    at<float>(data.addr + 0xcu) = original * scale;
    const uint64_t result =
        Axl_SetRenderParam_C04723(7u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(data.addr))));
    at<float>(data.addr + 0xcu) = original;
    return result;
}

// orig zettai 0x00230580, mugen-1 0x00249fe0, mugen-2 0x00232030, eigou-1 0x00256ce0, eigou-2 0x0024b050; cluster C04745
// Fills the projection object from four floats (f12 .. f15 = a, b, c, d): +0x1e4 .. +0x1f0 keep a, b, c, d, the quadword at
// +0x1d0 is { (((a - b) * (d + c)) / (d - c) + (a + b)) * 0.5, 0, 0, (d * c * (b - a)) / (d - c) }, and that quadword is
// render parameter 2 (the tail call's v0 is returned). Descriptive name; single precision steps in the listing's order.
uint64_t Axl_SetDepthParams_C04745(float a, float b, float c, float d)
{
    const float sumDC = d + c;
    const float differenceAB = a - b;
    const float differenceDC = d - c;
    const float productDC = d * c;
    const float differenceBA = b - a;
    const float numerator = differenceAB * sumDC;
    const float sumAB = a + b;
    const float second = productDC * differenceBA;
    const uint32_t object = kData_Obj_ProjectionParams_t182;
    at<float>(object + 0x1f0u) = d;
    at<float>(object + 0x1ecu) = c;
    const float quotient = ::ga2::fdivS(numerator, differenceDC);
    at<float>(object + 0x1e8u) = b;
    at<float>(object + 0x1e4u) = a;
    at<uint32_t>(object + 0x1d4u) = 0u;
    at<uint32_t>(object + 0x1d8u) = 0u;
    const float slope = ::ga2::fdivS(second, differenceDC);
    const float offset = (quotient + sumAB) * 0.5f;
    at<float>(object + 0x1dcu) = slope;
    at<float>(object + 0x1d0u) = offset;
    return Axl_SetRenderParam_C04723(2u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object + 0x1d0u))));
}

// orig zettai 0x00231780, mugen-1 0x0024b1e0, mugen-2 0x00233230, eigou-1 0x00257ee0, eigou-2 0x0024c250; cluster C04764
// Counts a call in the flush object (+0x14). While the count is below the limit at +0xc (unsigned) it returns 1 (the
// comparison's v0); otherwise it flushes the object's packet to the current renderer object and returns that result.
// Descriptive name.
uint64_t Axl_CountAndFlush_C04764()
{
    const uint32_t object = kData_Obj_AxlFlush_t182;
    const uint32_t count = at<uint32_t>(object + 0x14u) + 1u;
    const uint32_t limit = at<uint32_t>(object + 0xcu);
    at<uint32_t>(object + 0x14u) = count;
    if (count < limit)
        return 1u;
    const uint64_t renderer = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(Axl_GetObjectPtr().addr)));
    return Axl_FlushObjectPacket_C04735(gptr<void>(object), renderer);
}
GA2_END_DISC_NS
