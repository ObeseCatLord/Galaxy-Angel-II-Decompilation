#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x134278, mugen-1 0x134cd0, mugen-2 0x134938, eigou-1 0x134e30, eigou-2 0x134cd0; cluster C00944
// No owner or symbol known. Waits until the flag word is zero, stores 2 there, wakes the thread whose id is in the id
// word and sets the id word to -1. Returns what WakeupThread returned (v0 is not touched after the call). The cluster's
// range also holds an unreferenced getter (flag != 0) at entry + 0x60; no call or pointer in any program reaches it.
int32_t Common_AwaitFlagWakeThread_C00944()
{
    while (::ga2::at<uint32_t>(kData_Flag_C00944) != 0u)
        ::ga2::abi::spin();
    ::ga2::at<uint32_t>(kData_Flag_C00944) = 2u;
    const int32_t id = ::ga2::at<int32_t>(kData_Id_C00944);
    const int32_t result = WakeupThread(static_cast<uint64_t>(static_cast<int64_t>(id)));
    ::ga2::at<int32_t>(kData_Id_C00944) = -1;
    return result;
}

// orig zettai 0x223a00, mugen-1 0x23d458, mugen-2 0x2254b0, eigou-1 0x24a158, eigou-2 0x23e4c8; cluster C04572
// A DMA handler (C04565 registers it with the state block as its argument): if bit 0x800 of the word the block points to
// is set, counts it in the block's doubleword at +0x10; writes the word back either way, then SYNC and EI.
int32_t Common_DmaTagInterrupt_C04572(uint32_t channel, gptr<void> self)
{
    (void)channel; // a0 is overwritten by the first load
    uint32_t reg = ::ga2::field<uint32_t>(self, 0x0);
    uint32_t value = ::ga2::load<uint32_t>(reg);
    uint64_t next = 0;
    if ((value & 0x800u) != 0u)
    {
        const uint64_t count = ::ga2::field<uint64_t>(self, 0x10);
        value |= 0x800u;
        next = count + 1u;
        ::ga2::field<uint64_t>(self, 0x10) = next;
    }
    // The final store and EI start a separate block. A live invocation crosses
    // the dispatcher here. During effect replay the original owns scheduling.
    auto *ctx = ::ga2::g_env.ctx;
    auto *rt = ::ga2::g_env.runtime;
    if (ctx && rt && ctx->pc == kAddr_Common_DmaTagInterrupt_C04572 &&
        rt->eeScheduler().fiberBoundaries(ctx) && (ga2::diff::g_effectMode & 3u) != 2u)
    {
        ctx->pc = kAddr_Common_DmaTagInterrupt_C04572 + 0x24u;
        ctx->in_delay_slot = false;
        ::ga2::abi::setScalarReg(ctx->r[4], static_cast<int32_t>(reg));
        ::ga2::abi::setScalarReg(ctx->r[3], static_cast<int32_t>(value));
        ::ga2::abi::setScalarReg(ctx->r[2], next);
        if (!rt->eeScheduler().fiberVirtualPass(ctx))
        {
            rt->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
        reg = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[4]));
        value = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[3]));
    }
    ::ga2::store<uint32_t>(reg, value);
    ::ga2::cop0::ei();
    if (ctx && ctx->pc == kAddr_Common_DmaTagInterrupt_C04572 + 0x24u)
        ctx->branch_pc = kAddr_Common_DmaTagInterrupt_C04572 + 0x30u;
    return 0;
}

GA2_END_DISC_NS
