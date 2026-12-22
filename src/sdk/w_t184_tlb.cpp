// The callable part of libkernel's TLB set-up and the Exit that re-runs it. The four call each other (InitTLB32MB ->
// Exit on a table overflow -> InitTLB -> InitTLB32MB).
//
// NOT translated: the words of cluster C06052 after InitTLB32MB's own `jr ra` (zettai 0x27b6c0 up to the next cluster at
// 0x27ba20; the same offsets on the other discs). They are the TLB exception handlers: register save and restore through
// k0, mfc0/mtc0 EPC and Status, eret, jalr through handler tables, an inline syscall -0x54 and `break 1023, 1023`. The
// kernel enters them; no call of this function reaches them, and they stay as the recompiled code has them (their entry
// points are separate functions of the port). Likewise the second routine inside C05980 (zettai 0x279328, an
// argument-copying ExecPS2 wrapper), which no code or data word of the five programs refers to.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t184.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ps2_runtime.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sxT184(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    uint64_t regT184(unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r])); }

    // mtc0 value, Wired (the translator's mask; Random restarts at 47), then sync.p
    void setWiredT184(uint32_t value)
    {
        R5900Context &ctx = ::ga2::cop0::context();
        ctx.cop0_wired = value & 0x3fu;
        ctx.cop0_random = 47u;
    }

    // jal C06049 (kernel call 0x56) with five arguments: the fifth goes in t0, which the native of the leaf does not take
    void setEntryT184(uint32_t index, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[8], t0);
        RFU086_WaitEvnetFlag(sxT184(index), a1, a2, a3);
    }

    // The overflow message has no arguments of its own; a1..t3 are whatever the registers hold.
    void overflowT184(uint32_t message)
    {
        Libc_PrintDiagnostic_C05849(gptr<const char>(message), regT184(5u), regT184(6u), regT184(7u), regT184(8u),
                                    regT184(9u), regT184(10u), regT184(11u));
        Sce_Exit_C05982(1u);
    }

    // The entries of one table (four words each) while index < end; the pointer at settings + slot is loaded even when
    // the loop does not run.
    void loadEntriesT184(uint32_t pointerWord, uint32_t &index, int32_t end)
    {
        uint32_t entry = at<uint32_t>(pointerWord);
        while (static_cast<int32_t>(index) < end)
        {
            const uint32_t a1 = at<uint32_t>(entry);
            const uint32_t a2 = at<uint32_t>(entry + 4u);
            const uint32_t a3 = at<uint32_t>(entry + 8u);
            const uint32_t t0 = at<uint32_t>(entry + 0xcu);
            setEntryT184(index, sxT184(a1), sxT184(a2), sxT184(a3), sxT184(t0));
            entry += 0x10u;
            ++index;
        }
    }
}

// orig zettai 0x27b4a8, mugen-1 0x2970a8, mugen-2 0x27cf68, eigou-1 0x2a3e28, eigou-2 0x298128; cluster C06052
// InitTLB32MB (SDK symbol database): prints the layout, loads the fixed (wired) entries of the first two tables, sets
// COP0 Wired to their number, loads the third table after them, clears the entries up to 48 and returns Wired << 13.
// A table that would pass entry 48 prints "TLB over flow" and calls Exit(1).
int32_t InitTLB32MB()
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    at<uint64_t>(sp + 0x20u) = regT184(18u);
    at<uint64_t>(sp + 0x10u) = regT184(17u);
    at<uint64_t>(sp) = regT184(16u);
    at<uint64_t>(sp + 0x30u) = regT184(31u);

    const uint32_t tables = kData_Obj_TlbEntryTables_t184;
    {
        const uint32_t first = at<uint32_t>(tables);
        const uint32_t second = at<uint32_t>(tables + 4u);
        const uint32_t third = at<uint32_t>(tables + 8u);
        const uint32_t two = first + second;
        Libc_PrintDiagnostic_C05849(gptr<const char>(kData_Str_TlbLayout_t184), sxT184(first - 1u), sxT184(first),
                                    sxT184(two - 1u), sxT184(two), sxT184(two + third - 1u), regT184(10u), regT184(11u));
    }
    setWiredT184(0u);

    const int32_t first = at<int32_t>(tables); // loaded again after the message
    uint32_t index = 0u;                       // t9
    if (!(first < 0x31))
        overflowT184(kData_Str_TlbOverflow1_t184);
    loadEntriesT184(tables + 0x10u, index, first);

    {
        const int32_t end = static_cast<int32_t>(index + at<uint32_t>(tables + 4u));
        if (!(end < 0x31))
            overflowT184(kData_Str_TlbOverflow2_t184);
        loadEntriesT184(tables + 0x14u, index, end);
    }
    at<uint32_t>(tables + 0xcu) = index;
    setWiredT184(index);
    {
        const int32_t third = at<int32_t>(tables + 8u);
        if (third > 0)
        {
            const int32_t end = static_cast<int32_t>(index + static_cast<uint32_t>(third));
            if (!(end < 0x31))
                overflowT184(kData_Str_TlbOverflow3_t184);
            loadEntriesT184(tables + 0x18u, index, end);
        }
    }

    const uint32_t shifted = index << 13u;
    if (static_cast<int32_t>(index) < 0x30)
    {
        uint32_t entryHi = shifted + 0xe0000000u;
        uint32_t entry = index;
        do
        {
            setEntryT184(entry, 0u, sxT184(entryHi), 0u, 0u);
            ++entry;
            entryHi += 0x2000u;
        } while (static_cast<int32_t>(entry) < 0x30);
    }
    return static_cast<int32_t>(shifted);
}

// orig zettai 0x27b468, mugen-1 0x297068, mugen-2 0x27cf28, eigou-1 0x2a3de8, eigou-2 0x2980e8; cluster C06051
// InitTLB (SDK symbol database): InitTLB32MB when the machine has 32 MB, else the kernel's _InitTLB; returns its v0.
int32_t InitTLB()
{
    ::ga2::GuestFrame frame(0x10u);
    at<uint64_t>(frame.addr()) = regT184(31u);
    if (GetMemorySize() == 0x2000000)
        return InitTLB32MB();
    return _InitTLB();
}

// orig zettai 0x279320, mugen-1 0x294f20, mugen-2 0x27ade0, eigou-1 0x2a1ca0, eigou-2 0x295fa0; cluster C05980
// A lone `j InitTLB` (the address the Exit and ExecPS2 wrappers call).
int32_t Sce_JumpInitTLB_C05980()
{
    return InitTLB();
}

// orig zettai 0x2793e0, mugen-1 0x294fe0, mugen-2 0x27aea0, eigou-1 0x2a1d60, eigou-2 0x296060; cluster C05982
// libkernel's Exit (descriptive name): sets the TLB up again, then _Exit(status). _Exit does not come back.
void Sce_Exit_C05982(uint64_t status)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        at<uint64_t>(frame.addr()) = regT184(16u);
        at<uint64_t>(frame.addr() + 0x10u) = regT184(31u);
        // InitTLB takes no argument, but its kernel calls receive a0 as the entry of Exit left it: the status
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4], status);
        Sce_JumpInitTLB_C05980();
    }
    _Exit(status);
}

GA2_END_DISC_NS
