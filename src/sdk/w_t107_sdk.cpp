// Wave t107, sdk: iStopTimerCounter (C06011), the CD command semaphore initializer cmd_sem_init (C05200) and _sceFsWaitS (C05891).
// All three call register-style natives (SetNextComp, iGetTimerSystemTime, SceFsSemInit_C05890) or pass a stack descriptor to
// CreateSema, so they are entered through T37Entry (the frame of the original, ra and pc as the callee expects them).
#include "ga2gen.h"

#include "../common/w_t37_entry.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using namespace ::ga2t37;

    uint32_t guestSp()
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29]));
    }

    // A JAL to a libkernel semaphore leaf (CreateSema, WaitSema). The leaf restores ctx->pc to the value it was entered with, so,
    // as the other callers of these leaves (SceFsSemInit_C05890, w_semaphore_wait_callers.cpp), the pc is put at the JAL's
    // return address before the check of the scheduler epoch: when the call parked the fiber, the stock dispatcher enters the
    // caller continuation once more before its first instruction.
    struct KernelCall
    {
        bool inFiber;
        uint64_t epoch;
    };

    KernelCall beginKernel(T37Entry &g, uint32_t site, uint32_t target, uint32_t ret)
    {
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        KernelCall call{scheduler.fiberBoundaries(::ga2::g_env.ctx), 0u};
        if (call.inFiber)
            call.epoch = scheduler.fiberEpoch();
        (void)g.begin(site, target, ret);
        return call;
    }

    void finishKernel(uint32_t returnPc, const KernelCall &call)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        ctx->pc = returnPc;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        // UNVERIFIED: the parked branch (no test parks the fiber); it is the sequence of the sibling callers.
        if (call.inFiber && scheduler.fiberEpoch() != call.epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
}

// orig zettai 0x0027a2a8, mugen-1 0x00295ea8, mugen-2 0x0027bd68, eigou-1 0x002a2c28, eigou-2 0x00296f28; cluster C06011
// iStopTimerCounter (SDK symbol database). The id is a whole register (bltz and a 64 bit compare): the timer record lies at
// (low word >> 10) << 6; it must not be negative and its low ten bits must equal the word at +8, else 0x80008002; the id equal to
// the current id word (kData_Word_TimerSysCur_t107) gives 0x80000010; a record whose mode word (+0xC) has bit 0 clear gives 0.
// Otherwise the system time is read (iGetTimerSystemTime), the 64 bit total at +0x18 grows by (now - the 64 bit start at +0x10),
// bit 0 of the mode word (read again after the call) is cleared, and when bit 1 was set the record is unlinked (C05999) and the
// next compare is set from the time (SetNextComp). Returns 1.
int32_t iStopTimerCounter(int64_t id)
{
    T37Entry g(kAddr_iStopTimerCounter, 0x30);
    const uint32_t low = static_cast<uint32_t>(id);
    const uint32_t record = (low >> 10) << 6;
    constexpr int32_t kBadId = static_cast<int32_t>(0x80008002u);
    if (id < 0 || (low & 0x3ffu) != at<uint32_t>(record + 8u))
    {
        g.w(V0, 0x80008002u);
        g.leave(0xbcu);
        return kBadId;
    }
    if (static_cast<int64_t>(at<int32_t>(kData_Word_TimerSysCur_t107)) == id)
    {
        g.w(V0, 0x80000010u);
        g.leave(0xbcu);
        return static_cast<int32_t>(0x80000010u);
    }
    if ((at<uint32_t>(record + 0xcu) & 1u) == 0u)
    {
        g.reg(V0, 0u);
        g.leave(0xbcu);
        return 0;
    }
    uint64_t epoch = g.begin(0x60u, kAddr_iGetTimerSystemTime, 0x68u);
    const uint64_t now = iGetTimerSystemTime();
    if (!g.resume(epoch))
        return 0;
    const uint32_t mode = at<uint32_t>(record + 0xcu);
    const uint64_t start = at<uint64_t>(record + 0x10u);
    at<uint64_t>(record + 0x18u) = at<uint64_t>(record + 0x18u) + (now - start);
    at<uint32_t>(record + 0xcu) = mode & 0xfffffffeu;
    if ((mode & 2u) != 0u)
    {
        g.w(A0, record);
        epoch = g.begin(0x9cu, kAddr_Sce_UnlinkNodeAndClearPrev_C05999, 0xa4u);
        (void)Sce_UnlinkNodeAndClearPrev_C05999(::ga2::gptr<void>(record));
        if (!g.resume(epoch))
            return 0;
        g.reg(A0, now);
        epoch = g.begin(0xa4u, kAddr_SetNextComp, 0xacu);
        SetNextComp(now);
        if (!g.resume(epoch))
            return 0;
    }
    g.reg(V0, 1u);
    g.leave(0xbcu);
    return 1;
}

// orig zettai 0x0024bb80, mugen-1 0x00265780, mugen-2 0x0024d630, eigou-1 0x002724f8, eigou-2 0x002667f0; cluster C05200
// cmd_sem_init (SDK symbol database): when any of the three semaphore id words (Ncmd, Scmd, Rcmd) is -1, four semaphores are
// created with CreateSema from a descriptor on the stack at entry sp - 0x60: +4 = 1 (initial count), +8 = 1 (maximum; 0 for the
// fourth), +0x14 = the name string (SceCdNcmdSema, SceCdScmdSema, SceCdRcmdSema, SceCdCallbackSema; names from the program's
// strings); the ids go to the three words and the callback semaphore word, and the word kData_Word_CdSemaFlag_t107 is cleared
// last. The descriptor words +0, +0xC and +0x10 are not written.
void cmd_sem_init()
{
    T37Entry g(kAddr_cmd_sem_init, 0x60);
    const uint32_t frame = guestSp() - 0x60u;
    if (at<int32_t>(kData_Word_CdNcmdSema_t107) != -1 && at<int32_t>(kData_Word_CdScmdSema_t107) != -1 &&
        at<int32_t>(kData_Word_CdRcmdSema_t107) != -1)
    {
        g.leave(0xdcu);
        return;
    }
    const uint32_t wordFor[3] = {kData_Word_CdNcmdSema_t107, kData_Word_CdScmdSema_t107, kData_Word_CdRcmdSema_t107};
    const uint32_t nameFor[4] = {kData_Str_CdNcmdSema_t107, kData_Str_CdScmdSema_t107, kData_Str_CdRcmdSema_t107,
                                 kData_Str_CdCallbackSema_t107};
    const uint32_t site[4] = {0x68u, 0x80u, 0x98u, 0xb4u};
    for (unsigned i = 0; i < 4u; ++i)
    {
        if (i == 0u)
        {
            at<uint32_t>(frame + 4u) = 1u;
            at<uint32_t>(frame + 0x14u) = nameFor[0];
            at<uint32_t>(frame + 8u) = 1u;
        }
        else if (i < 3u)
        {
            at<uint32_t>(frame + 0x14u) = nameFor[i];
        }
        else
        {
            at<uint32_t>(frame + 0x14u) = nameFor[3];
            at<uint32_t>(frame + 8u) = 0u;
        }
        g.w(A0, frame);
        const KernelCall call = beginKernel(g, site[i], kAddr_CreateSema, site[i] + 8u);
        const int32_t id = CreateSema(static_cast<uint64_t>(frame));
        finishKernel(kAddr_cmd_sem_init + site[i] + 8u, call);
        if (i < 3u)
            at<int32_t>(wordFor[i]) = id;
        else
            at<int32_t>(kData_Word_CdCallbackSema_t107) = id;
    }
    at<uint32_t>(kData_Word_CdSemaFlag_t107) = 0u;
    g.leave(0xdcu);
}

// orig zettai 0x00274248, mugen-1 0x0028fe48, mugen-2 0x00275d08, eigou-1 0x0029cbc8, eigou-2 0x00290ec8; cluster C05891
// _sceFsWaitS (SDK symbol database): makes sure the FIO semaphore exists (C05890) and waits for it (WaitSema on the id word
// kData_Word_FsSema_t107, a sign-extended word). Returns 0.
int32_t _sceFsWaitS()
{
    T37Entry g(kAddr__sceFsWaitS, 0x10);
    uint64_t epoch = g.begin(0x08u, kAddr_SceFsSemInit_C05890, 0x10u);
    SceFsSemInit_C05890();
    if (!g.resume(epoch))
        return 0;
    const int32_t id = at<int32_t>(kData_Word_FsSema_t107);
    g.w(A0, static_cast<uint32_t>(id));
    const KernelCall call = beginKernel(g, 0x14u, kAddr_WaitSema, 0x1cu);
    (void)WaitSema(static_cast<uint64_t>(static_cast<int64_t>(id)));
    finishKernel(kAddr__sceFsWaitS + 0x1cu, call);
    g.reg(V0, 0u);
    g.leave(0x24u);
    return 0;
}
GA2_END_DISC_NS
