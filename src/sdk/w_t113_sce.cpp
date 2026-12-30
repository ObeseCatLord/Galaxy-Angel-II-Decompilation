// Wave t113, sdk: iStartTimerCounter (C06009) and iSetTimerHandler (C06018), the libkernel timer routines next to iStopTimerCounter
// (C06011, w_t107_sdk.cpp) and iFreeTimerCounter (C06005, w_t106_sce.cpp). Like iStopTimerCounter they call register-style natives
// (iGetTimerSystemTime, SetNextComp, the alarm list routines), so they are entered through T37Entry (the original's frame, ra and
// pc as the callee expects them). The per-disc numbers are the callee addresses only (the data word is the t106 header's).
#include "ga2gen.h"

#include "../common/w_t37_entry.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using namespace ::ga2t37;

    // SetNextComp can tail-call SetT2, which copies its return address into
    // ErrorEPC. A direct native caller has no guest jal to supply that address.
    void programCompare(uint64_t now, uint32_t returnAddress)
    {
        auto &ra = ::ga2::g_env.ctx->r[31];
        const __m128i saved = ra;
        ::ga2::abi::setScalarReg(ra, returnAddress);
        SetNextComp(now);
        ::ga2::g_env.ctx->r[31] = saved;
    }

    uint32_t currentGp() { return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::gpr128(28))); }
}

// orig zettai 0x0027a1a8, mugen-1 0x00295da8, mugen-2 0x0027bc68, eigou-1 0x002a2b28, eigou-2 0x00296e28; cluster C06009
// iStartTimerCounter (SDK symbol database name). The id is a whole register (bltz and a 64 bit compare): the timer record lies at
// (low word >> 10) << 6; it must not be negative and its low ten bits must equal the word at +8, else 0x80008002; the id equal to
// the current id word (kData_Word_2d358c_t106) gives 0x80000010; a record whose mode word (+0xC) has bit 0 set (already running)
// gives 1. Otherwise the system time is read (iGetTimerSystemTime) and stored as the 64 bit start at +0x10, bit 0 of the mode word
// (read again after the call) is set, and when bit 1 is then set the record is inserted into the alarm list (InsertAlarm) and the
// next compare is set from the time (SetNextComp). Returns 0 in that case.
int32_t iStartTimerCounter(int64_t id)
{
    T37Entry g(kAddr_iStartTimerCounter, 0x30);
    const uint32_t low = static_cast<uint32_t>(id);
    const uint32_t record = (low >> 10) << 6;
    if (id < 0 || (low & 0x3ffu) != at<uint32_t>(record + 8u))
    {
        g.w(V0, 0x80008002u);
        g.leave(0xa4u);
        return static_cast<int32_t>(0x80008002u);
    }
    if (static_cast<int64_t>(at<int32_t>(kData_Word_2d358c_t106)) == id)
    {
        g.w(V0, 0x80000010u);
        g.leave(0xa4u);
        return static_cast<int32_t>(0x80000010u);
    }
    if ((at<uint32_t>(record + 0xcu) & 1u) != 0u)
    {
        g.reg(V0, 1u);
        g.leave(0xa4u);
        return 1;
    }
    uint64_t epoch = g.begin(0x60u, kAddr_iGetTimerSystemTime, 0x68u);
    const uint64_t now = iGetTimerSystemTime();
    if (!g.resume(epoch))
        return 0;
    const uint32_t mode = at<uint32_t>(record + 0xcu) | 1u;
    at<uint64_t>(record + 0x10u) = now;
    at<uint32_t>(record + 0xcu) = mode;
    if ((mode & 2u) != 0u)
    {
        g.w(A0, record);
        epoch = g.begin(0x84u, kAddr_InsertAlarm, 0x8cu);
        InsertAlarm(::ga2::gptr<void>(record));
        if (!g.resume(epoch))
            return 0;
        g.reg(A0, now);
        epoch = g.begin(0x8cu, kAddr_SetNextComp, 0x94u);
        programCompare(now, kAddr_iStartTimerCounter + 0x94u);
        if (!g.resume(epoch))
            return 0;
    }
    g.reg(V0, 0u);
    g.leave(0xa4u);
    return 0;
}

// orig zettai 0x0027a5e8, mugen-1 0x002961e8, mugen-2 0x0027c0a8, eigou-1 0x002a2f68, eigou-2 0x00297268; cluster C06018
// iSetTimerHandler (SDK symbol database name): (id, compare, handler, common). The id is checked as in iStartTimerCounter
// (0x80008002, 0x80000010). A record that has a handler (mode bit 1) is first unlinked (C05999) and the mode word re-read. The
// handler word (a2, tested as a whole register, stored as its low word) goes to +0x28. A zero handler clears bit 1 of the mode
// word; otherwise the 64 bit compare (a1) goes to +0x20, the mode word gets bit 1, the caller's gp is stored at +0x2C and the
// common argument (a3) at +0x30, and a running record (mode bit 0, read again) is inserted into the alarm list (InsertAlarm).
// Both then read the system time (iGetTimerSystemTime) and set the next compare from it (SetNextComp). Returns 0.
int32_t iSetTimerHandler(int64_t id, uint64_t compare, uint64_t handler, uint32_t common)
{
    T37Entry g(kAddr_iSetTimerHandler, 0x50);
    const uint32_t low = static_cast<uint32_t>(id);
    const uint32_t record = (low >> 10) << 6;
    if (id < 0 || (low & 0x3ffu) != at<uint32_t>(record + 8u))
    {
        g.w(V0, 0x80008002u);
        g.leave(0xecu);
        return static_cast<int32_t>(0x80008002u);
    }
    if (static_cast<int64_t>(at<int32_t>(kData_Word_2d358c_t106)) == id)
    {
        g.w(V0, 0x80000010u);
        g.leave(0xecu);
        return static_cast<int32_t>(0x80000010u);
    }
    uint32_t mode = at<uint32_t>(record + 0xcu);
    uint64_t epoch;
    if ((mode & 2u) != 0u)
    {
        g.w(A0, record);
        epoch = g.begin(0x74u, kAddr_Sce_UnlinkNodeAndClearPrev_C05999, 0x7cu);
        (void)Sce_UnlinkNodeAndClearPrev_C05999(::ga2::gptr<void>(record));
        if (!g.resume(epoch))
            return 0;
        mode = at<uint32_t>(record + 0xcu);
    }
    at<uint32_t>(record + 0x28u) = static_cast<uint32_t>(handler);
    if (handler == 0u)
        at<uint32_t>(record + 0xcu) = mode & 0xfffffffdu;
    else
    {
        at<uint64_t>(record + 0x20u) = compare;
        at<uint32_t>(record + 0xcu) = mode | 2u;
        at<uint32_t>(record + 0x2cu) = currentGp();
        const uint32_t running = at<uint32_t>(record + 0xcu) & 1u;
        at<uint32_t>(record + 0x30u) = common;
        if (running != 0u)
        {
            g.w(A0, record);
            epoch = g.begin(0xbcu, kAddr_InsertAlarm, 0xc4u);
            InsertAlarm(::ga2::gptr<void>(record));
            if (!g.resume(epoch))
                return 0;
        }
    }
    epoch = g.begin(0xc4u, kAddr_iGetTimerSystemTime, 0xccu);
    const uint64_t now = iGetTimerSystemTime();
    if (!g.resume(epoch))
        return 0;
    g.reg(A0, now);
    epoch = g.begin(0xccu, kAddr_SetNextComp, 0xd4u);
    programCompare(now, kAddr_iSetTimerHandler + 0xd4u);
    if (!g.resume(epoch))
        return 0;
    g.reg(V0, 0u);
    g.leave(0xecu);
    return 0;
}

GA2_END_DISC_NS
