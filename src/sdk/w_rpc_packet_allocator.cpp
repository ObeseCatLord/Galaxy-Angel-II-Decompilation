#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t readScalar(const R5900Context &context, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(context.r[reg]));
    }

    uint64_t signExtendWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setWord(R5900Context &context, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(context.r[reg], signExtendWord(value));
    }

    void beginDelaySlot(R5900Context &context, uint32_t branch)
    {
        context.branch_pc = branch;
        context.pc = branch + 4u;
        context.in_delay_slot = true;
    }
}

// orig zettai 0x00272d38, mugen-1 0x0028e938, mugen-2 0x002747f8, eigou-1 0x0029b6b8, eigou-2 0x0028f9b8; cluster C05865
// SDK symbol database: _sceRpcGetFPacket. Select the next 64-byte RPC packet and advance its index.
int32_t Sce_RpcGetFPacket(uint64_t objectArg)
{
    const uint32_t object = static_cast<uint32_t>(objectArg);
    auto &context = *::ga2::g_env.ctx;
    const int32_t index = ::ga2::load<int32_t>(object + 0x24u);
    const int32_t count = ::ga2::load<int32_t>(object + 0x18u);
    setWord(context, 5, static_cast<uint32_t>(index));
    setWord(context, 3, static_cast<uint32_t>(count));

    if (count == 0)
    {
        context.lo = index < 0 ? 1u : UINT64_MAX;
        context.hi = signExtendWord(static_cast<uint32_t>(index));
        beginDelaySlot(context, kAddr_Sce_RpcGetFPacket + 0x0cu);
        ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, &context);
        context.in_delay_slot = false;
    }
    else if (count == -1 && index == std::numeric_limits<int32_t>::min())
    {
        context.lo = signExtendWord(static_cast<uint32_t>(index));
        context.hi = 0u;
    }
    else
    {
        context.lo = signExtendWord(static_cast<uint32_t>(index / count));
        context.hi = signExtendWord(static_cast<uint32_t>(index % count));
    }

    auto &returned = *::ga2::g_env.ctx;
    returned.pc = kAddr_Sce_RpcGetFPacket + 0x14u;
    const uint32_t liveObject = static_cast<uint32_t>(readScalar(returned, 4));
    const uint32_t base = ::ga2::load<uint32_t>(liveObject + 0x14u);
    const uint32_t remainder = static_cast<uint32_t>(returned.hi);
    setWord(returned, 5, base);
    setWord(returned, 3, remainder + 1u);
    returned.pc = kAddr_Sce_RpcGetFPacket + 0x24u;
    ::ga2::store<uint32_t>(liveObject + 0x24u, remainder + 1u);
    beginDelaySlot(returned, kAddr_Sce_RpcGetFPacket + 0x28u);
    const uint32_t result = base + (remainder << 6);
    setWord(returned, 2, result);
    returned.in_delay_slot = false;
    returned.pc = static_cast<uint32_t>(readScalar(returned, 31));
    return static_cast<int32_t>(result);
}

// orig zettai 0x00272d68, mugen-1 0x0028e968, mugen-2 0x00274828, eigou-1 0x0029b6e8, eigou-2 0x0028f9e8; cluster C05866
// SDK symbol database: _sceRpcGetFPacket2. Select an indexed packet or advance the alternate packet pool.
int32_t Sce_RpcGetFPacket2(uint64_t objectArg, int64_t index)
{
    const uint32_t object = static_cast<uint32_t>(objectArg);
    const uint32_t entry = kAddr_Sce_RpcGetFPacket2;
    auto &context = *::ga2::g_env.ctx;
    const uint32_t frame = static_cast<uint32_t>(readScalar(context, 29)) - 0x10u;
    setWord(context, 29, frame);
    beginDelaySlot(context, entry + 4u);
    ::ga2::store<uint64_t>(frame, readScalar(context, 31));
    context.in_delay_slot = false;

    uint32_t result;
    if (index >= 0 && index < ::ga2::load<int32_t>(object + 0x20u))
    {
        beginDelaySlot(context, entry + 0x14u);
        const uint32_t base = ::ga2::load<uint32_t>(object + 0x1cu);
        setWord(context, 3, base);
        context.in_delay_slot = false;
        result = base + (static_cast<uint32_t>(index) << 6);
    }
    else
    {
        if (index >= 0)
            setWord(context, 2, 0u);
        setWord(context, 31, entry + 0x24u);
        context.pc = kAddr_Sce_RpcGetFPacket;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        result = static_cast<uint32_t>(Sce_RpcGetFPacket(readScalar(*::ga2::g_env.ctx, 4)));
        auto &resumed = *::ga2::g_env.ctx;
        resumed.pc = entry + 0x24u;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(&resumed))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    auto &returned = *::ga2::g_env.ctx;
    setWord(returned, 2, result);
    const uint32_t liveFrame = static_cast<uint32_t>(readScalar(returned, 29));
    const uint64_t ra = ::ga2::load<uint64_t>(liveFrame);
    ::ga2::abi::setScalarReg(returned.r[31], ra);
    beginDelaySlot(returned, entry + 0x38u);
    setWord(returned, 29, liveFrame + 0x10u);
    returned.in_delay_slot = false;
    returned.pc = static_cast<uint32_t>(ra);
    return static_cast<int32_t>(result);
}

GA2_END_DISC_NS
