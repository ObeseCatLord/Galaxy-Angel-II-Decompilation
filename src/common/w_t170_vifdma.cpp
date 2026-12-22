// t170: the VIF1 (channel 1) DMA tag interrupt of the common library (C04573). Descriptive name.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t170.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::load;
    using ::ga2::store;
    using namespace ::ga2t37;

    constexpr uint32_t kChcr170 = 0x10009000u, kMadr170 = 0x10009010u, kQwc170 = 0x10009020u, kTadr170 = 0x10009030u,
                       kAsr0170 = 0x10009040u, kAsr1170 = 0x10009050u, kDStat170 = 0x1000E010u;

    uint64_t io170(uint32_t address) { return sext(load<uint32_t>(address)); }

    // one of the printf calls (C05848); the arguments the format does not read are zero
    bool print170(T37Entry &g, uint32_t site, uint32_t format, uint64_t a1, uint64_t a2 = 0u, uint64_t a3 = 0u,
                  uint64_t t0 = 0u, uint64_t t1 = 0u, uint64_t t2 = 0u)
    {
        g.reg(A0, sext(format));
        g.reg(A1, a1);
        g.reg(A2, a2);
        g.reg(A3, a3);
        g.reg(T0, t0);
        g.reg(T1, t1);
        g.reg(T2, t2);
        const uint64_t epoch = g.begin(site, kAddr_Libc_PrintBufferedDiagnostic_C05848, site + 8u);
        (void)Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char>(format), a1, a2, a3, t0, t1, t2, 0u);
        return g.resume(epoch);
    }

    // the register dump of both stack messages; asp is the printed CHCR.ASP
    bool dump170(T37Entry &g, uint32_t site, uint64_t asp)
    {
        const uint64_t stat = io170(kDStat170);
        const uint64_t chcr = io170(kChcr170);
        const uint64_t tadr = io170(kTadr170);
        const uint64_t madr = io170(kMadr170);
        const uint64_t qwc = io170(kQwc170);
        return print170(g, site, kData_Str_Status_C04573, stat, chcr, asp, tadr, madr, qwc);
    }

    bool dumpStack170(T37Entry &g, uint32_t site)
    {
        const uint64_t asr0 = io170(kAsr0170);
        const uint64_t asr1 = io170(kAsr1170);
        return print170(g, site, kData_Str_Asr_C04573, asr0, asr1);
    }

    // the first of the two 16 byte entries at state + 0xc whose word is 3 is cleared
    void clearEntry170(uint32_t state)
    {
        const uint32_t entries = state + 0xcu;
        for (uint32_t i = 0; i < 2u; ++i)
        {
            if (at<uint32_t>(entries + i * 16u) == 3u)
            {
                at<uint32_t>(entries + i * 16u) = 0u;
                return;
            }
        }
    }

    // the tag has just been read: it ends where the transfer address is and it is the one in CHCR
    bool atTag170(uint32_t tagHigh)
    {
        const uint32_t tadr = load<uint32_t>(kTadr170);
        const uint32_t madr = load<uint32_t>(kMadr170);
        if (tadr + 0x10u != madr)
            return false;
        return (load<uint32_t>(kTadr170) >> 16) == tagHigh;
    }
}

// orig zettai 0x00223a38, mugen-1 0x0023d490, mugen-2 0x002254e8, eigou-1 0x0024a190, eigou-2 0x0023e500; cluster C04573
// The tag interrupt of DMA channel 1 (argument 1, chain mode, stopped; nothing happens while state +0x48 is set or on a bus
// error in D_STAT). By the tag id in CHCR: refe/end (0, 7) may take the elapsed time and release the first entry marked 3;
// call (5) with a full address stack and ret (6) with an empty one print the channel registers and release such an entry.
// Then +0x90 or +0x8c counts the interrupt. A tag with the interrupt bit that is neither refe, end nor a stack fault runs
// its callback (quadword before TADR: word +4) with (tag - word +0, or 0 when that word is 0; word +8); the answer 1 starts
// the channel again, anything else records its registers at +0x4c..+0x5c and sets +0x48. v0 = 0, interrupts enabled.
// The "INVALID TAG ID" message of the listing needs a tag id above 7 of a three bit field: it cannot be reached.
int32_t Common_Vif1TagInterrupt_C04573(uint64_t channel)
{
    T37Entry g(kAddr_Common_Vif1TagInterrupt_C04573, 0x30);
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t state = kData_Obj_Dma_C04573;
    const auto done = [&g]() {
        ::ga2::cop0::ei();
        g.reg(V0, 0u);
        g.leave(0x500u);
        return 0;
    };

    const uint32_t interrupts = at<uint32_t>(state + 0x88u);
    const uint32_t chcr = load<uint32_t>(kChcr170);
    const uint32_t held = at<uint32_t>(state + 0x48u);
    at<uint32_t>(state + 0x88u) = interrupts + 1u;
    const uint32_t tagHigh = chcr >> 16;
    const uint32_t id = (tagHigh >> 12) & 7u;
    const bool irq = (tagHigh & 0x8000u) != 0u;
    const uint32_t status = load<uint32_t>(kDStat170);
    if (held != 0u || ((status >> 15) & 1u) != 0u || channel != 1u || (chcr & 0x10cu) != 4u)
        return done();

    bool fault = false;
    if (id == 7u || id == 0u)
    {
        if ((at<uint32_t>(state) & 4u) != 0u && at<int32_t>(state + 0x94u) >= 0)
        {
            g.reg(A0, sext(state + 0x98u));
            const uint64_t epoch = g.begin(0xc0u, kAddr_Timer_ReadTicks, 0xc8u);
            const uint64_t now = Timer_ReadTicks(::ga2::gptr<void>(state + 0x98u));
            if (!g.resume(epoch))
                return 0;
            at<uint64_t>(state + 0xc0u) = now - at<uint64_t>(state + 0xb8u);
        }
        clearEntry170(state);
    }
    else if (id == 5u)
    {
        if (((chcr >> 4) & 3u) == 2u && atTag170(tagHigh))
        {
            fault = true;
            if (!print170(g, 0x178u, kData_Str_Overflow_C04573, channel) || !dump170(g, 0x1c0u, 2u) ||
                !dumpStack170(g, 0x1e8u))
                return 0;
            store<uint32_t>(kChcr170, load<uint32_t>(kChcr170) & 0xffffffcfu);
            clearEntry170(state);
        }
    }
    else if (id == 6u)
    {
        if (((chcr >> 4) & 3u) == 0u && atTag170(tagHigh))
        {
            fault = true;
            if (!print170(g, 0x2a4u, kData_Str_Underflow_C04573, channel) || !dump170(g, 0x2ecu, 0u) ||
                !dumpStack170(g, 0x314u))
                return 0;
            clearEntry170(state);
        }
    }

    if (!irq || fault)
        at<uint32_t>(state + 0x90u) = at<uint32_t>(state + 0x90u) + 1u;
    else
        at<uint32_t>(state + 0x8cu) = at<uint32_t>(state + 0x8cu) + 1u;
    if (!irq || id == 7u || id == 0u || fault)
        return done();

    const uint32_t tag = load<uint32_t>(kTadr170) - 0x10u;
    const uint32_t callback = at<uint32_t>(tag + 4u);
    uint64_t answer = 1u;
    if (callback != 0u)
    {
        const uint32_t offset = at<uint32_t>(tag);
        const uint64_t word8 = sext(at<uint32_t>(tag + 8u));
        const uint64_t object = offset == 0u ? 0u : sext(tag - offset);
        g.reg(A0, object);
        g.reg(A1, word8);
        const uint64_t epoch = g.begin(0x44cu, callback, 0x454u);
        answer = ::ga2::call<uint64_t(uint64_t, uint64_t)>(callback, object, word8);
        if (!g.resume(epoch))
            return 0;
    }
    if (answer == 1u)
    {
        at<uint32_t>(state + 0x48u) = 0u;
        store<uint32_t>(kChcr170, load<uint32_t>(kChcr170) | 0x100u);
    }
    else
    {
        at<uint32_t>(state + 0x48u) = 1u;
        at<uint32_t>(state + 0x4cu) = load<uint32_t>(kChcr170);
        at<uint32_t>(state + 0x50u) = load<uint32_t>(kMadr170);
        at<uint32_t>(state + 0x54u) = load<uint32_t>(kTadr170);
        at<uint32_t>(state + 0x58u) = load<uint32_t>(kAsr0170);
        at<uint32_t>(state + 0x5cu) = load<uint32_t>(kAsr1170);
    }
    return done();
}
GA2_END_DISC_NS
