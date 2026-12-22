// t170: sceGsSyncPath (C05122, SDK symbol database match).
#include "ga2gen.h"

#include <cstdint>

#include "../common/w_t37_entry.h"
#include "ga2/data_addr_wave_t170.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::load;
    using namespace ::ga2t37;

    constexpr uint32_t kD1Chcr170 = 0x10009000u, kD2Chcr170 = 0x1000A000u, kVif1Stat170 = 0x10003C00u,
                       kGifStat170 = 0x10003020u;
    constexpr uint32_t kVif1Busy170 = 0x1F000003u, kSpinLimit170 = 0x1000000u;

    // cfc2 vi29, VPU_STAT
    uint32_t vpuStat170() { return ::ga2::g_env.ctx->vu0_vpu_stat; }

    // One of the five waits. The counter is shared by all of them: it is tested before each read and counts every read.
    template <class Busy>
    bool waitIdle170(uint32_t &counter, Busy busy)
    {
        if (!busy())
            return true;
        for (;;)
        {
            const bool expired = kSpinLimit170 < counter;
            ++counter;
            if (expired)
                return false;
            if (!busy())
                return true;
            ::ga2::abi::spin();
        }
    }

    bool print170(T37Entry &g, uint32_t site, uint32_t format, uint64_t value)
    {
        g.reg(A0, sext(format));
        g.reg(A1, value);
        const uint64_t epoch = g.begin(site, kAddr_Libc_PrintBufferedDiagnostic_C05848, site + 8u);
        (void)Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char>(format), value, 0u, 0u, 0u, 0u, 0u, 0u);
        return g.resume(epoch);
    }
}

// orig zettai 0x00247e68, mugen-1 0x00261a68, mugen-2 0x00249918, eigou-1 0x0026e7e0, eigou-2 0x00262ad8; cluster C05122
// sceGsSyncPath. mode == 0: waits in turn for DMA channel 1, channel 2, VIF1, VU1 and the GIF to become idle, with one
// limit of 0x1000000 reads over all waits; past it, the message of the unit and the registers are printed and -1 is
// returned. Otherwise nothing is waited for and the busy units are returned as bits 0..4 in that order.
int32_t sceGsSyncPath(uint64_t mode)
{
    T37Entry g(kAddr_sceGsSyncPath, 0x10);
    ::ga2::GuestFrame frame(0x10u);

    if (mode != 0u)
    {
        const uint32_t d1 = load<uint32_t>(kD1Chcr170);
        const uint32_t d2 = load<uint32_t>(kD2Chcr170);
        const uint32_t vif = load<uint32_t>(kVif1Stat170);
        uint32_t result = (d1 & 0x100u) != 0u ? 1u : 0u;
        if ((d2 & 0x100u) != 0u)
            result |= 2u;
        if ((vif & kVif1Busy170) != 0u)
            result |= 4u;
        if ((vpuStat170() & 0x100u) != 0u)
            result |= 8u;
        if ((load<uint32_t>(kGifStat170) & 0xC00u) != 0u)
            result |= 0x10u;
        g.reg(V0, result);
        g.leave(0x30cu);
        return static_cast<int32_t>(result);
    }

    uint32_t counter = 0u;
    uint32_t message = 0u;
    if (!waitIdle170(counter, [] { return (load<uint32_t>(kD1Chcr170) & 0x100u) != 0u; }))
        message = kData_Str_StuckD1_C05122;
    else if (!waitIdle170(counter, [] { return (load<uint32_t>(kD2Chcr170) & 0x100u) != 0u; }))
        message = kData_Str_StuckD2_C05122;
    else if (!waitIdle170(counter, [] { return (load<uint32_t>(kVif1Stat170) & kVif1Busy170) != 0u; }))
        message = kData_Str_StuckVif1_C05122;
    else if (!waitIdle170(counter, [] { return (vpuStat170() & 0x100u) != 0u; }))
        message = kData_Str_StuckVu1_C05122;
    else if (!waitIdle170(counter, [] { return (load<uint32_t>(kGifStat170) & 0xC00u) != 0u; }))
        message = kData_Str_StuckGif_C05122;
    else
    {
        g.reg(V0, 0u);
        g.leave(0x30cu);
        return 0;
    }

    if (!print170(g, 0x194u, message, sext(counter)))
        return 0;
    struct Line
    {
        uint32_t site, format, address;
    };
    const Line lines[] = {
        {0x1acu, kData_Str_D1Chcr_C05122, kD1Chcr170},     {0x1c4u, kData_Str_D1Tadr_C05122, 0x10009030u},
        {0x1dcu, kData_Str_D1Madr_C05122, 0x10009010u},    {0x1f4u, kData_Str_D1Qwc_C05122, 0x10009020u},
        {0x20cu, kData_Str_D2Chcr_C05122, kD2Chcr170},     {0x224u, kData_Str_D2Tadr_C05122, 0x1000A030u},
        {0x23cu, kData_Str_D2Madr_C05122, 0x1000A010u},    {0x254u, kData_Str_D2Qwc_C05122, 0x1000A020u},
        {0x26cu, kData_Str_Vif1Stat_C05122, kVif1Stat170}, {0x284u, kData_Str_GifStat_C05122, kGifStat170},
    };
    for (const Line &line : lines)
        if (!print170(g, line.site, line.format, sext(load<uint32_t>(line.address))))
            return 0;
    g.w(V0, 0xffffffffu);
    g.leave(0x30cu);
    return -1;
}
GA2_END_DISC_NS
