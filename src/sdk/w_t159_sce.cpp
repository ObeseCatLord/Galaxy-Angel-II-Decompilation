// Wave t159, sce: small routines over kernel leaves: the GS interrupt mask wrappers, the installer of the kernel argument
// copy, the result poll of the RPC and the RPC idle test of SCREAM. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    uint32_t word(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    uint64_t sext(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x248a60, mugen-1 0x262660, mugen-2 0x24a510, eigou-1 0x26f3d8, eigou-2 0x2636d0; cluster C05126
// Sets the GS interrupt mask to `imr` and returns the previous one.
uint64_t Sce_SwapGsImr_C05126(uint64_t imr)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    const uint64_t previous = GsGetIMR();
    GsPutIMR(imr);
    return previous;
}

// orig zettai 0x248aa0, mugen-1 0x2626a0, mugen-2 0x24a550, eigou-1 0x26f418, eigou-2 0x263710; cluster C05127
// Returns the GS interrupt mask.
uint64_t Sce_GetGsImr_C05127()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return GsGetIMR();
}

// orig zettai 0x279208, mugen-1 0x294e08, mugen-2 0x27acc8, eigou-1 0x2a1b88, eigou-2 0x295e88; cluster C05979
// Installs the system call of the two words at Syscall_CopyPatch, then copies a name and up to 15 argument strings behind a
// pointer table into the kernel area (at most 16 pointers: the name, then the arguments); returns the area's string start
// (area + 0x40). `count` is compared as a whole 64-bit register.
int32_t Sce_CopyArgsToKernel_C05979(uint64_t name, int64_t count, ::ga2::gptr<void> argv)
{
    ::ga2::GuestFrame frame(0x80u);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 0x10u + 0x10u * i, w114::kS0 + i);
    w114::save(frame, 0x70u, w114::kRa);
    const uint32_t area = word(kData_Word_KernelArgBase_t159);
    const uint32_t result = area + 0x40u;
    ::ga2::store<uint32_t>(sp, result);
    SetSyscall_C05978(sext(word(kData_Syscall_CopyPatch_t159)), sext(word(kData_Syscall_CopyPatch_t159 + 4u)));
    if (!(count < 16))
        count = 15;
    Sce_Copy_C05976(sext(area), sext(sp), 4u);
    uint32_t slot = area + 4u;
    uint32_t length = Libc_strlen(gptr<const char>(static_cast<uint32_t>(name))) + 1u;
    Sce_Copy_C05976(sext(word(sp)), name, sext(length));
    ::ga2::store<uint32_t>(sp, word(sp) + length);
    if (count > 0)
    {
        uint32_t next = argv.addr;
        do
        {
            Sce_Copy_C05976(sext(slot), sext(sp), 4u);
            slot += 4u;
            count = static_cast<int32_t>(static_cast<uint32_t>(count) - 1u);
            length = Libc_strlen(gptr<const char>(word(next))) + 1u;
            const uint32_t source = word(next);
            Sce_Copy_C05976(sext(word(sp)), sext(source), sext(length));
            next += 4u;
            ::ga2::store<uint32_t>(sp, word(sp) + length);
        } while (count != 0);
    }
    return static_cast<int32_t>(result);
}

// orig zettai 0x259680, mugen-1 0x273280, mugen-2 0x25b130, eigou-1 0x280000, eigou-2 0x2742f0; cluster C05352
// Takes the pending result: -1 when nothing is pending. Polls the semaphore of the result; with `poll` zero it waits when
// the poll fails. Stores the pending word at `pendingOut`; on success clears it, stores the result value at `valueOut` and
// signals the owner semaphore. Returns 1 when the semaphore was taken, else 0. All three arguments are tested whole.
int32_t Sce_TakePendingResult_C05352(uint64_t poll, uint64_t pendingOut, uint64_t valueOut)
{
    ::ga2::GuestFrame frame(0x70u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 0x10u * i, w114::kS0 + i);
    w114::save(frame, 0x60u, w114::kRa);
    if (word(kData_Word_ResultPending_t159) == 0u)
        return -1;
#if GA2_DISC_IS(EIGOU_2)
    const int32_t polled = PollSema_C07394(sext(word(kData_Word_ResultSema_t159)));
#else
    const int32_t polled = PollSema_C05772(sext(word(kData_Word_ResultSema_t159)));
#endif
    bool failed = polled < 0;
    if (poll == 0u && failed)
    {
        WaitSema(sext(word(kData_Word_ResultSema_t159)));
        failed = false;
    }
    const int32_t taken = failed ? 0 : 1;
    if (pendingOut != 0u)
        ::ga2::store<uint32_t>(static_cast<uint32_t>(pendingOut), word(kData_Word_ResultPending_t159));
    if (taken != 0)
    {
        ::ga2::store<uint32_t>(kData_Word_ResultPending_t159, 0u);
        if (valueOut != 0u)
            ::ga2::store<uint32_t>(static_cast<uint32_t>(valueOut), word(kData_Word_ResultValue_t159));
        SignalSema(sext(word(kData_Word_ResultSemaOwner_t159)));
    }
    return taken;
}

// orig zettai 0x25afe8, mugen-1 0x274be8, mugen-2 0x25ca98, eigou-1 0x281968, eigou-2 0x275c58; cluster C05379
// 1 when no call of SCREAM's RPC is outstanding. An outstanding record (pointer word) is finished when the RPC is idle and
// its first word and the word at +4 + 4*index are both -1; an idle RPC without that is reported (unless quiet) and gives 0.
int32_t Sce_ScreamRpcDone_C05379()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    FlushCache(0u);
    if (word(kData_Word_RpcPending_t159) == 0u)
        return 1;
    if (sceSifCheckStatRpc(gptr<void>(kData_Sif_ClientData_t159)) != 0)
        return 0;
    const uint32_t record = word(kData_Word_RpcPending_t159);
    const uint32_t head = word(record);
    if (head == 0xFFFFFFFFu)
    {
        const uint32_t index = word(kData_Word_RpcIndex_t159);
        if (word((index << 2) + record + 4u) == head)
        {
            ::ga2::store<uint32_t>(kData_Word_RpcPending_t159, 0u);
            return 1;
        }
    }
    if (word(kData_Word_RpcQuiet_t159) == 0u)
        Libc_printf(gptr<const char>(kData_Str_RpcNotBusy_t159), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                    0.0f, 0.0f);
    return 0;
}
GA2_END_DISC_NS
