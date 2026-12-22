#include "ga2gen.h"

#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t179.h"
#include "ga2/data_addr_wave_t94.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "w_t152_kernel_leaf.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

namespace
{
    uint64_t readScalar(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg)));
    }
    void writeScalar(unsigned reg, int64_t value)
    {
        const auto entry = ::ga2::gpr128(reg);
        ::ga2::setGpr128(reg, _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(entry, 8)));
    }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x26ff70, mugen-1 0x28bb70, mugen-2 0x271a30, eigou-1 0x2988f0, eigou-2 0x28cbf0; cluster C05808
// _sceSDC (SDK symbol database): data cache write-back sweep over [first, last]. As its sibling _sceIDC: CACHE and SYNC
// have no effect in the runtime and TagLo is the context's register, so what is left is the registers: a3 is the tag mask,
// a2 the line index, v1 the last upper-bound comparison of each probe. A taken back edge may park with the next index in a2.
uint32_t _sceSDC(uint64_t first, uint64_t last)
{
    constexpr uint32_t cacheSize = 0x1000u;
    constexpr uint32_t lineSize = 0x40u;
    auto &context = ::ga2::cop0::context();
    const uint32_t callerPc = context.pc;

    writeScalar(4, static_cast<int64_t>(first));
    writeScalar(5, static_cast<int64_t>(last));
    writeScalar(6, 0);
    writeScalar(7, -0x1000);
    for (;;)
    {
        const uint32_t index = static_cast<uint32_t>(readScalar(6));
        // the two ways of the set: the same index is added to both tags
        for (int way = 0; way < 2; ++way)
        {
            const uint64_t tag = widen(::ga2::cop0::tagLo()) & readScalar(7);
            const uint64_t probe = widen(static_cast<uint32_t>(tag) + index);
            writeScalar(3, readScalar(5) < probe);
            writeScalar(2, probe < readScalar(4));
        }
        const int32_t nextIndex = static_cast<int32_t>(index + lineSize);
        const bool continueSweep = nextIndex < static_cast<int32_t>(cacheSize);
        writeScalar(6, nextIndex);
        writeScalar(2, continueSweep);
        if (!continueSweep)
            break;

        context.pc = kAddr__sceSDC + 0x10u;
        ::ga2::abi::spin();
    }
    context.pc = callerPc;
    return 0;
}

// orig zettai 0x2705e8, mugen-1 0x28c1e8, mugen-2 0x2720a8, eigou-1 0x298f68, eigou-2 0x28d268; cluster C05823
// iWakeupThread (SDK symbol database). The current thread id comes from the kernel (call -0x2f). Another thread's id goes
// to _iWakeupThread; the interrupted thread's own id cannot be woken from its interrupt, so the record (0, id) is pushed
// onto the ring of C05824 (the deferred wake-up queue) and its semaphore is signalled.
int32_t iWakeupThread(uint64_t id)
{
    const uint64_t self = ::ga2::t152::kernelLeaf(-0x2F, kAddr_iWakeupThread + 0x14u, {id});
    if (self != id)
        return _iWakeupThread(id);
    if (!(self < 0x100u) || at<uint32_t>(kData_Word_2d2524_t94) == 0u)
        return -1;
    const uint32_t semaphore = at<uint32_t>(kData_Word_8300a0_t94);
    const uint32_t slot = at<uint32_t>(kData_Word_8300ac_t94) & 0x1FFu;
    at<uint32_t>(kData_Word_8300ac_t94) = slot + 1u;
    at<uint8_t>(kData_Buf_8300b0_t94 + (slot << 1)) = 0u;
    at<uint8_t>(kData_Buf_8300b0_t94 + (slot << 1) + 1u) = static_cast<uint8_t>(self);
    // the kernel call is entered with the listing's a1 (the record's address - 8) and a2 (its offset in the ring)
    writeScalar(5, static_cast<int32_t>(kData_Word_8300a0_t94 + 8u + (slot << 1)));
    writeScalar(6, static_cast<int32_t>(slot << 1));
    (void)iSignalSema(widen(semaphore));
    return static_cast<int32_t>(self);
}

// orig zettai 0x27b2e0, mugen-1 0x296ee0, mugen-2 0x27cda0, eigou-1 0x2a3c60, eigou-2 0x297f60; cluster C06048
// InitTLBFunctions (SDK symbol database): installs the kernel's TLB system calls. The table holds (number, handler) pairs;
// the first three are installed as they are (the kernel code is copied in and the caches flushed after the first), the
// other five take their handler from the copied code's own entry table (GetEntryAddress of the number). Entry 3 of that
// table is then kept in the kernel argument word.
int32_t InitTLBFunctions()
{
    const auto lw = [](uint32_t address) { return widen(at<uint32_t>(address)); };
    const uint32_t table = kData_Obj_TlbSyscallTable_t179;

    {
        const uint64_t number = lw(table), handler = lw(table + 4u);
        (void)SetSyscall_C06047(number, handler);
    }
    (void)Sce_Copy_C06044(widen(0x80075000u), widen(kData_Obj_TlbKernelCode_t179), 0x330u);
    (void)FlushCache(0u);
    (void)FlushCache(2u);
    {
        const uint64_t number = lw(table + 8u), handler = lw(table + 0xCu);
        (void)SetSyscall_C06047(number, handler);
    }
    {
        const uint64_t number = lw(table + 0x10u), handler = lw(table + 0x14u);
        (void)SetSyscall_C06047(number, handler);
    }
    uint32_t pair = table + 0x18u;
    for (uint32_t i = 3u; i < 8u; ++i, pair += 8u)
    {
        const int32_t entry = GetEntryAddress_C06046(lw(pair));
        (void)SetSyscall_C06047(lw(pair), widen(static_cast<uint32_t>(entry))); // the number is loaded again
    }
    const int32_t result = GetEntryAddress_C06046(3u);
    at<uint32_t>(kData_Word_KernelArgBase_t159) = static_cast<uint32_t>(result);
    return result;
}

GA2_END_DISC_NS
