// t170: libkernel cbTimerHandler (C06000, SDK symbol database match), the Timer 2 interrupt handler of the alarm list.
// The callees are the register-style natives of the timer code, so the function is entered through T37Entry (the original's
// frame, ra and pc as they expect them), as iStartTimerCounter is.
#include "ga2gen.h"

#include <cstdint>

#include "../common/w_t37_entry.h"
#include "ga2/data_addr_wave_t27.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::load;
    using namespace ::ga2t37;

    constexpr uint32_t kCount170 = 0x10001000u, kMode170 = 0x10001010u;

    uint64_t mode170() { return sext(load<uint32_t>(kMode170)); }

    // Both overflow blocks of the listing: count the overflow and write the mode back with the compare flag's bit clear
    // (writing the set overflow flag clears it).
    bool overflow170(T37Entry &g, uint64_t mode, uint32_t site)
    {
        at<uint64_t>(kData_Data_D01288_t27) = at<uint64_t>(kData_Data_D01288_t27) + 1u;
        const uint64_t value = mode & 0xfffffffffffffbffull;
        g.reg(A0, value);
        const uint64_t epoch = g.begin(site, kAddr_Sce_SetTimer2Mode_C05991, site + 8u);
        Sce_SetTimer2Mode_C05991(value);
        return g.resume(epoch);
    }
}

// orig zettai 0x00279bd8, mugen-1 0x002957d8, mugen-2 0x0027b698, eigou-1 0x002a2558, eigou-2 0x00296858; cluster C06000
// cbTimerHandler (SDK symbol database name). While the compare flag (mode bit 10) is set, the alarm list is walked from
// its head: an entry whose time (dword +0x20 + +0x10 - +0x18) has come is unlinked (C05999) and its handler (+0x28, under
// gp = word +0x2C, which stays in gp) is called with (id, compare, now - base, common, the handler's own third argument).
// Result 0 clears bit 1 of the mode word, -1 frees the record, anything else is added to the compare value (at least
// 0x3999) and the record is inserted again. The walk stops at the first entry that is not due. Then the current id is -1
// and the next compare is set from the time (SetNextComp). Returns 0 with interrupts enabled.
int32_t cbTimerHandler(uint64_t a0, uint64_t a1, uint64_t a2)
{
    (void)a0;
    (void)a1;
    T37Entry g(kAddr_cbTimerHandler, 0x90);
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t state = kData_Data_D01288_t27;
    uint64_t epoch;

    if ((load<uint32_t>(kMode170) & 0x400u) != 0u)
    {
        uint32_t node = at<uint32_t>(state + 0x18u);
        while (node != 0u)
        {
            uint64_t count = sext(load<uint32_t>(kCount170));
            const uint64_t mode = mode170();
            const uint64_t deadline =
                at<uint64_t>(node + 0x20u) + at<uint64_t>(node + 0x10u) - at<uint64_t>(node + 0x18u);
            if ((mode & 0x800u) != 0u)
            {
                if (!overflow170(g, mode, 0xa4u))
                    return 0;
                count = sext(load<uint32_t>(kCount170));
            }
            const uint64_t high = at<uint64_t>(state);
            const uint64_t now = ((high << 16) | static_cast<uint32_t>(count)) << ((mode & 3u) * 4u);
            if (now < deadline)
                break;
            g.w(A0, node);
            epoch = g.begin(0xe0u, kAddr_Sce_UnlinkNodeAndClearPrev_C05999, 0xe8u);
            const uint32_t next = Sce_UnlinkNodeAndClearPrev_C05999(::ga2::gptr<void>(node)).addr;
            if (!g.resume(epoch))
                return 0;

            const uint64_t compareWhole = at<uint64_t>(node + 0x18u);
            const uint32_t tag = at<uint32_t>(node + 8u);
            const uint32_t shifted = node << 4;
            const uint64_t start = at<uint64_t>(node + 0x10u);
            at<uint32_t>(state + 0x1cu) = shifted | tag;
            const uint64_t elapsed = now + compareWhole - start;
            const uint32_t gp = at<uint32_t>(node + 0x2cu);
            const uint64_t id = sext(shifted) | sext(at<uint32_t>(node + 8u));
            const uint32_t handler = at<uint32_t>(node + 0x28u);
            const uint64_t compare = at<uint64_t>(node + 0x20u);
            const uint64_t common = sext(at<uint32_t>(node + 0x30u));
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[28], sext(gp));
            g.reg(A0, id);
            g.reg(A1, compare);
            g.reg(A2, elapsed);
            g.reg(A3, common);
            g.reg(T0, a2);
            epoch = g.begin(0x124u, handler, 0x12cu);
            const uint64_t result = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
                handler, id, compare, elapsed, common, a2);
            if (!g.resume(epoch))
                return 0;

            if (result == 0u)
                at<uint32_t>(node + 0xcu) = at<uint32_t>(node + 0xcu) & 0xfffffffdu;
            else if (result == ~0ull)
            {
                at<uint32_t>(node + 8u) = 0u;
                at<uint32_t>(node + 0xcu) = 0u;
                const uint32_t freeHead = at<uint32_t>(state + 0x14u);
                const uint32_t used = at<uint32_t>(state + 0x10u);
                at<uint32_t>(node) = freeHead;
                at<uint32_t>(state + 0x14u) = node;
                at<uint32_t>(state + 0x10u) = used - 1u;
            }
            else
            {
                const uint64_t old = at<uint64_t>(node + 0x20u);
                const uint64_t step = 0x3998u < result ? result : 0x3999ull;
                at<uint64_t>(node + 0x20u) = old + step;
                g.w(A0, node);
                epoch = g.begin(0x194u, kAddr_InsertAlarm, 0x19cu);
                InsertAlarm(::ga2::gptr<void>(node));
                if (!g.resume(epoch))
                    return 0;
            }
            node = next;
        }
    }

    at<uint32_t>(state + 0x1cu) = 0xffffffffu;
    uint64_t count = sext(load<uint32_t>(kCount170));
    const uint64_t mode = mode170();
    if ((mode & 0x800u) != 0u)
    {
        if (!overflow170(g, mode, 0x1f4u))
            return 0;
        count = sext(load<uint32_t>(kCount170));
    }
    const uint64_t now = ((at<uint64_t>(state) << 16) | static_cast<uint32_t>(count)) << ((mode & 3u) * 4u);
    g.reg(A0, now);
    epoch = g.begin(0x220u, kAddr_SetNextComp, 0x228u);
    SetNextComp(now);
    if (!g.resume(epoch))
        return 0;
    (void)load<uint32_t>(kCount170);
    const uint64_t after = mode170();
    if ((after & 0x800u) != 0u)
    {
        if (!overflow170(g, after, 0x258u))
            return 0;
        (void)load<uint32_t>(kCount170);
    }
    ::ga2::cop0::ei();
    g.reg(V0, 0u);
    g.leave(0x29cu);
    return 0;
}
GA2_END_DISC_NS
