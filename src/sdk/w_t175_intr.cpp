// Wave t175, sdk: two functions that install interrupt handlers and program the registers behind them. Names are
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t sx175i(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // the handlers' code addresses (lui / addiu of the listing)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTimerHandler = 0x00223a00u, kDmacHandler = 0x00223a38u, kGsHandler = 0x00225060u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTimerHandler = 0x0023d458u, kDmacHandler = 0x0023d490u, kGsHandler = 0x0023eab8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTimerHandler = 0x002254b0u, kDmacHandler = 0x002254e8u, kGsHandler = 0x00226b10u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTimerHandler = 0x0024a158u, kDmacHandler = 0x0024a190u, kGsHandler = 0x0024b7b8u;
#else
    constexpr uint32_t kTimerHandler = 0x0023e4c8u, kDmacHandler = 0x0023e500u, kGsHandler = 0x0023fb28u;
#endif
}

// orig zettai 0x00223630, mugen-1 0x0023d088, mugen-2 0x002250e0, eigou-1 0x00249d88, eigou-2 0x0023e0f8; cluster C04565
// descriptive name (starts what C04564 releases): self +0x00 points at a timer mode register, self +0x04 at a second word
// that is zeroed, self +0x10 is zeroed (64 bits), self +0x18 is the handler id (negative: none). The mode register has bit 7
// cleared and 0xc00 set; with `enable` the handler is installed once (cause 9 for the register 0x10000010, else 10) and
// 0xa00 is added to `value`, without it the handler is removed. The register then receives value, with 0x80 when
// `count` is non-zero. v0 is value | 0x80 in both cases. enable and count are tested as whole registers.
uint32_t Common_StartTimerInterrupt_C04565(gptr<void> self, uint32_t value, int64_t enable, uint64_t count)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t s = self.addr;
    uint32_t mode = at<uint32_t>(s + 0x00u);
    const uint32_t second = at<uint32_t>(s + 0x04u);
    const uint32_t flags = ::ga2::load<uint32_t>(mode);
    const uint32_t cause = mode != 0x10000010u ? 10u : 9u;
    ::ga2::store<uint32_t>(mode, (flags & 0xffffff7fu) | 0xc00u);
    ::ga2::store<uint32_t>(second, 0u);
    at<uint64_t>(s + 0x10u) = 0u;
    if (enable != 0)
    {
        if (at<int32_t>(s + 0x18u) < 0)
        {
            const int32_t id = AddIntcHandler2(cause, kTimerHandler, 0u, sx175i(s));
            at<int32_t>(s + 0x18u) = id;
            (void)EnableIntc(cause);
            mode = at<uint32_t>(s + 0x00u);
        }
        value |= 0xa00u;
    }
    else
    {
        const int32_t id = at<int32_t>(s + 0x18u);
        if (id >= 0)
        {
            (void)RemoveIntcHandler(cause, sx175i(static_cast<uint32_t>(id)));
            at<int32_t>(s + 0x18u) = -1;
            mode = at<uint32_t>(s + 0x00u);
        }
    }
    const uint32_t withBit = value | 0x80u;
    ::ga2::store<uint32_t>(mode, count != 0u ? withBit : value);
    return withBit;
}

// orig zettai 0x00224388, mugen-1 0x0023dde0, mugen-2 0x00225e38, eigou-1 0x0024aae0, eigou-2 0x0023ee50; cluster C04579
// descriptive name: installs, once each, the DMA channel 1 handler (id at +0x80 of the state; D_STAT is written 2 and the
// channel enabled) and the GS interrupt handler (id at +0x84; GS IMR bit 9 is cleared first, cause 0 enabled). v0 is the
// stored GS id when there was one, else EnableIntc's result.
int32_t Common_InstallDmacAndGsHandlers_C04579()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t state = kData_Obj_VideoIntrState_t175;
    if (at<int32_t>(state + 0x80u) < 0)
    {
        const int32_t id = AddDmacHandler2(1u, kDmacHandler, 0u, sx175i(state));
        at<int32_t>(state + 0x80u) = id;
        ::ga2::store<uint32_t>(0x1000e010u, 2u);
        (void)EnableDmac(1u);
    }
    const int32_t installed = at<int32_t>(state + 0x84u);
    if (installed >= 0)
        return installed;
    const uint64_t imr = Sce_GetGsImr_C05127();
    (void)Sce_SwapGsImr_C05126(imr & ~0x200ull);
    const int32_t id = AddIntcHandler(0u, kGsHandler, 0u);
    at<int32_t>(state + 0x84u) = id;
    return EnableIntc(0u);
}
GA2_END_DISC_NS
