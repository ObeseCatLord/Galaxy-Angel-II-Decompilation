#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/ee.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1a7258, mugen-1 0x1b4b90, mugen-2 0x1a8cf8, eigou-1 0x1ba648, eigou-2 0x1b5728; cluster C02665
// Update the cockpit camera position, run its two virtual camera hooks and apply the view in game state 2.
void CCockpitViewCamera_vfn_2(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kIndex = 0x544u, kPosition = 0x180u, kCameraField = 0x624u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x5fcu, kPosition = 0x190u, kCameraField = 0x764u;
#else
    constexpr uint32_t kIndex = 0x554u, kPosition = 0x190u, kCameraField = 0x684u;
#endif

    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    auto *ctx = ::ga2::g_env.ctx;
    store<float>(sp + 0x20u, ctx->f[20]); // saved in the first call's delay slot
    struct RestoreF20
    {
        uint32_t slot;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = load<float>(slot); }
    } restore{sp + 0x20u};

    CSLGCamera_vfn_2(self);
    const uint32_t game = load<uint32_t>(kData_GamePtr_2cca6c);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t camera = Game_GetTableWord178(gptr<void>(game), static_cast<int32_t>(load<uint32_t>(game + kIndex)));
#else
    const uint32_t camera = Game_GetTableWord174(gptr<void>(game), static_cast<int32_t>(load<uint32_t>(game + kIndex)));
#endif
    const __m128i position = ::ga2::load128(camera + kPosition);
    ::ga2::store128(object, position);

    ctx->f[20] = ::ga2::floatFromBits(0x3f800000u);
    auto callSlot = [camera](uint32_t offset) -> uint32_t {
        const uint32_t field = load<uint32_t>(camera + kCameraField);
        const uint32_t table = load<uint32_t>(field);
        const uint32_t slot = table + offset;
        const int32_t adjust = static_cast<int32_t>(static_cast<int16_t>(load<uint16_t>(slot)));
        const uint32_t target = load<uint32_t>(slot + 4u);
        return ::ga2::call<gptr<void>(gptr<void>)>(target,
                    gptr<void>(field + static_cast<uint32_t>(adjust))).addr;
    };

    const uint32_t firstResult = callSlot(0x60u);
    if (load<uint32_t>(firstResult) == 0u)
    {
        const uint32_t valuePtr = callSlot(0x68u);
        if (load<uint32_t>(valuePtr) != 0x3f800000u)
        {
            const uint32_t writePtr = callSlot(0x68u);
            store<float>(writePtr, ::ga2::floatFromBits(0x3f800000u));
        }
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_GamePtr_2cca6c))) == 2u)
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x4f0u;
#else
    constexpr uint32_t kState = 0x450u;
#endif
    if (load<uint32_t>(load<uint32_t>(kData_GamePtr_2cca6c) + kState) == 2u)
#endif
        Common_ApplyViewObject_C00448(self);
}
#endif
GA2_END_DISC_NS
