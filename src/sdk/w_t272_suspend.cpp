#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t94.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t signedWord272(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x00270700, mugen-1 0x0028c300, mugen-2 0x002721c0, eigou-1 0x00299080, eigou-2 0x0028d380; cluster C05825
// SDK symbol match: iSuspendThread. The kernel returns the current thread ID;
// a different ID goes to _iSuspendThread. For the current ID the enabled ring
// receives (2, id) before its semaphore is signaled.
int64_t iSuspendThread(uint64_t id)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    auto &env = ::ga2::g_env;
    auto &ctx = *env.ctx;
    const uint64_t savedS0 = w114::reg(w114::kS0), savedRa = w114::reg(w114::kRa);
    const uint32_t entryPc = ctx.pc;
    ::ga2::abi::setScalarReg(ctx.r[4], id);
    ::ga2::abi::setScalarReg(ctx.r[3], static_cast<uint64_t>(int64_t{-0x2f}));
    ctx.pc = kAddr_iSuspendThread + 0x14u;
    env.runtime->handleSyscall(env.rdram, &ctx);
    ctx.pc = entryPc;
    const uint64_t current = w114::reg(2u);
    ::ga2::abi::setScalarReg(ctx.r[16], current);
    ::ga2::abi::setScalarReg(ctx.r[2], current < 0x100u ? 1u : 0u);
    int64_t result;
    if (current != id)
    {
        ::ga2::abi::setScalarReg(ctx.r[31], kAddr_iSuspendThread + 0x28u);
        result = _iSuspendThread(id);
    }
    else if (current >= 0x100u)
        result = -1;
    else
    {
        const uint32_t enabled = ::ga2::load<uint32_t>(kData_Word_2d2524_t94);
        // The branch delay slot loads the queue's adjusted upper half even when disabled.
        constexpr uint32_t queueUpper = (kData_Buf_8300b0_t94 - 8u + 0x8000u) & 0xffff0000u;
        ::ga2::abi::setScalarReg(ctx.r[3], signedWord272(queueUpper));
        if (enabled == 0u)
            result = -1;
        else
        {
            const uint32_t semaphore = ::ga2::load<uint32_t>(kData_Word_8300a0_t94);
            const uint32_t slot = ::ga2::load<uint32_t>(kData_Word_8300ac_t94) & 0x1ffu;
            const uint32_t offset = slot << 1;
            ::ga2::store<uint32_t>(kData_Word_8300ac_t94, slot + 1u);
            ::ga2::store<uint8_t>(kData_Buf_8300b0_t94 + offset, 2u);
            ::ga2::store<uint8_t>(kData_Buf_8300b0_t94 + offset + 1u, static_cast<uint8_t>(current));
            ::ga2::abi::setScalarReg(ctx.r[2], slot + 1u);
            ::ga2::abi::setScalarReg(ctx.r[5], signedWord272(kData_Buf_8300b0_t94 - 8u + offset));
            ::ga2::abi::setScalarReg(ctx.r[6], offset);
            ::ga2::abi::setScalarReg(ctx.r[7], 2u);
            ::ga2::abi::setScalarReg(ctx.r[31], kAddr_iSuspendThread + 0x84u);
            (void)iSignalSema(signedWord272(semaphore));
            result = static_cast<int64_t>(current);
        }
    }
    ::ga2::abi::setScalarReg(ctx.r[16], savedS0);
    ::ga2::abi::setScalarReg(ctx.r[31], savedRa);
    ::ga2::abi::setScalarReg(ctx.r[2], static_cast<uint64_t>(result));
    return result;
}
GA2_END_DISC_NS
