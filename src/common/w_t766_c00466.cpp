// Poll the movie request, update its indexed blit addresses, and retry until the transfer window completes.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kIndexedValue[5] = {
    0x002b6638u, 0x002d2b38u, 0x002b8138u, 0x002e0bb8u, 0x002d3bb8u,
};
constexpr uint32_t kMovieManager[5] = {
    0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u,
};
}

// orig zettai 0x1196f8, mugen-1 0x119850, mugen-2 0x119778, eigou-1 0x119850, eigou-2 0x119850; cluster C00466
int32_t C00466(gptr<void> self, gptr<void> request)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);

    const uint32_t object = self.addr;
    const uint32_t managerSlot = kMovieManager[GA2_DISC];
    const uint64_t indexedValue = load<uint64_t>(kIndexedValue[GA2_DISC]);
    const auto index = load<int32_t>(object + 0x2cu);
    store<uint64_t>(object + 0x60u, indexedValue);
    Common_SetIndexedAddrA(index);

    const auto tick = [managerSlot]() {
        uint32_t manager = load<uint32_t>(managerSlot);
        if (manager == 0u) {
            manager = C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(manager));
            store<uint32_t>(managerSlot, manager);
        }
        return Timer_ElapsedSince(gptr<void>(manager));
    };

    const uint32_t start = tick();
    if (C05025() == 0) {
        Common_ReleaseMovieRequest_C00469(request);
        return 0;
    }
    const uint32_t elapsed = tick() - start;
    const uint32_t frameCount = load<uint32_t>(object + 0x50u);
    if (frameCount != 0u) {
        uint32_t maximum = load<uint32_t>(object + 0x54u);
        if (maximum < elapsed)
            maximum = elapsed;
        store<uint32_t>(object + 0x54u, maximum);
        if (elapsed >= 0x1a9u)
            store<uint32_t>(object + 0x58u, load<uint32_t>(object + 0x58u) + 1u);
    }
    store<uint32_t>(object + 0x50u, frameCount + 1u);

    const gptr<void> stateMember = Axl_GetStateMember();
    (void)Common_SetIndexedAddrB(static_cast<int64_t>(load<int32_t>(object + 0x2cu)));
    const uint32_t blit = load<uint32_t>(stateMember.addr + 0x24u) << 5u;
    (void)Gs_UploadBlitImage(blit);
    if (Axl_GetBlitModeResult() != 0u) {
        Common_ReleaseMovieRequest_C00469(request);
        return 0;
    }

    for (;;) {
        const uint32_t beforePump = tick();
        if (beforePump >= 0x1a9u || Game_PumpMovieMode3_C05020() != 1)
            break;
        const uint32_t duration = tick() - beforePump;
        if (load<uint32_t>(object + 0x50u) >= 0x65u) {
            const uint32_t maximum = load<uint32_t>(object + 0x5cu);
            store<uint32_t>(object + 0x5cu, duration > maximum ? duration : maximum);
        }
    }
    store<uint32_t>(object + 0x2cu, 0u);
    return 1;
}
GA2_END_DISC_NS
