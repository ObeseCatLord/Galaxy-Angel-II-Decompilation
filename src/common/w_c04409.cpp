#include "ga2gen.h"

#include <type_traits>

GA2_BEGIN_DISC_NS
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kQueueIndex = 0x2ce419u;
    constexpr uint32_t kQueueCount = 0x2ce418u;
    constexpr uint32_t kQueueThreads = 0x7edfc8u;
    constexpr uint32_t kQueueResult = 0x2ce414u;
    constexpr uint32_t kFinalV1 = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kQueueIndex = 0x2eaa19u;
    constexpr uint32_t kQueueCount = 0x2eaa18u;
    constexpr uint32_t kQueueThreads = 0x50bb08u;
    constexpr uint32_t kQueueResult = 0x2eaa14u;
    constexpr uint32_t kFinalV1 = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kQueueIndex = 0x2cff19u;
    constexpr uint32_t kQueueCount = 0x2cff18u;
    constexpr uint32_t kQueueThreads = 0x7efc48u;
    constexpr uint32_t kQueueResult = 0x2cff14u;
    constexpr uint32_t kFinalV1 = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kQueueIndex = 0x2f8b19u;
    constexpr uint32_t kQueueCount = 0x2f8b18u;
    constexpr uint32_t kQueueThreads = 0x51a388u;
    constexpr uint32_t kQueueResult = 0x2f8b14u;
    constexpr uint32_t kFinalV1 = 0x00300000u;
#else
    constexpr uint32_t kQueueIndex = 0x2ebad9u;
    constexpr uint32_t kQueueCount = 0x2ebad8u;
    constexpr uint32_t kQueueThreads = 0x50cf88u;
    constexpr uint32_t kQueueResult = 0x2ebad4u;
    constexpr uint32_t kFinalV1 = 0x002f0000u;
#endif

    // This ABI assertion also keeps thunkgen's checkpoint-fiber dependency on the registered WakeupThread target.
    static_assert(std::is_same_v<decltype(&WakeupThread), int32_t (*)(uint64_t)>);
    static_assert(std::is_same_v<decltype(&DIntr), int32_t (*)()>);
    static_assert(std::is_same_v<decltype(&EIntr), int32_t (*)()>);

    struct GuestCallCheckpoint
    {
        EeScheduler *scheduler = nullptr;
        uint64_t epoch = 0u;
        bool inFiber = false;
    };

    GuestCallCheckpoint beginGuestCall(uint32_t targetPc, uint32_t sourcePc, uint32_t returnPc)
    {
        auto &ctx = *::ga2::g_env.ctx;
        auto &runtime = *::ga2::g_env.runtime;
        auto &scheduler = runtime.eeScheduler();
        ctx.pc = sourcePc;
        ::ga2::abi::setScalarReg(ctx.r[31], returnPc);
        ctx.pc = targetPc;
        GuestCallCheckpoint checkpoint;
        checkpoint.scheduler = &scheduler;
        checkpoint.inFiber = scheduler.fiberBoundaries(&ctx);
        checkpoint.epoch = checkpoint.inFiber ? scheduler.fiberEpoch() : 0u;
        // dispatchGuestBranch's live JAL safe point charges exactly one guest dispatch quantum (8 cycles).
        ::ga2::abi::spin(8u);
        return checkpoint;
    }

    void finishGuestCall(const GuestCallCheckpoint &checkpoint, uint32_t targetPc, uint32_t returnPc, bool restoreContinuation)
    {
        auto &ctx = *::ga2::g_env.ctx;
        auto &runtime = *::ga2::g_env.runtime;
        EeScheduler &scheduler = *checkpoint.scheduler;
        // DIntr/EIntr's Wave 12 bodies publish the real JR return PC through r31. WakeupThread restores its
        // entry PC after syscall 0x33, so that wrapper still needs the caller's continuation installed here.
        const uint32_t expectedPc = restoreContinuation ? targetPc : returnPc;
        if (runtime.isStopRequested() || ctx.pc == 0u || ctx.pc != expectedPc)
            throw EeDispatcherTransfer{};
        if (restoreContinuation)
            ctx.pc = returnPc;
        runtime.observeGuestReturn(&ctx, returnPc);
        if (checkpoint.inFiber && scheduler.fiberEpoch() != checkpoint.epoch && !scheduler.fiberVirtualPass(&ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

}

// orig zettai 0x2177f0, mugen-1 0x231020, mugen-2 0x2192a0, eigou-1 0x23dd20, eigou-2 0x232090; cluster C04409
// Unnamed owner/function: checks the event queue, advances its byte index under DIntr/EIntr, wakes the selected thread,
// and sets the queue result word to -1. Each typed callee has the generated JAL's 8-cycle checkpoint and epoch pass.
int32_t C04409()
{
    const uint32_t entryPc = ::ga2::g_env.ctx->pc;
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t entryStack = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29]));
    const uint32_t stack = entryStack - 0x20u; // addiu sp,sp,-0x20 preserves the entry stack's low four bits

    // addiu sp,-0x20; sd s1,8(sp); form s1; lui v1; load the queue-index and count bytes.
    ctx.pc = entryPc;
    ::ga2::abi::setScalarReg(ctx.r[29], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(stack))));
    ctx.pc = entryPc + 0x08u;
    ::ga2::store<uint64_t>(stack + 0x08u, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[17])));
    ctx.pc = entryPc + 0x0cu;
    ::ga2::abi::setScalarReg(ctx.r[17], kQueueIndex);
    ctx.pc = entryPc + 0x10u;
    ::ga2::abi::setScalarReg(ctx.r[3], kFinalV1);
    ctx.pc = entryPc + 0x14u;
    const uint32_t firstIndex = ::ga2::load<uint8_t>(kQueueIndex);
    ::ga2::abi::setScalarReg(ctx.r[2], firstIndex);
    ctx.pc = entryPc + 0x18u;
    const uint32_t queueCount = ::ga2::load<uint8_t>(kQueueCount);
    ::ga2::abi::setScalarReg(ctx.r[4], queueCount);
    ctx.pc = entryPc + 0x1cu;
    ::ga2::store<uint64_t>(stack, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[16])));

    // beq count,index; sd ra is its physical delay-slot store. The emitted target is entry + 0x58,
    // where the common epilogue begins with ld s0.
    ctx.pc = entryPc + 0x20u;
    const bool empty = queueCount == firstIndex;
    const uint64_t entryRa = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[31]));
    ctx.pc = entryPc + 0x24u;
    ctx.in_delay_slot = true;
    ctx.branch_pc = entryPc + 0x20u;
    ::ga2::store<uint64_t>(stack + 0x10u, entryRa);
    ctx.in_delay_slot = false;

    if (!empty)
    {
        // jal DIntr at +0x28 has a NOP delay. The lbu is at the continuation +0x30, after DIntr returns.
        const uint32_t dIntrPc = entryPc + 0x28u;
        const uint32_t dIntrReturn = entryPc + 0x30u;
        const GuestCallCheckpoint dIntrCheckpoint = beginGuestCall(kAddr_DIntr, dIntrPc, dIntrReturn);
        const int32_t disabled = DIntr();
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], static_cast<uint64_t>(static_cast<int64_t>(disabled)));
        finishGuestCall(dIntrCheckpoint, kAddr_DIntr, dIntrReturn, false);

        ctx.pc = entryPc + 0x30u;
        const uint32_t indexAfterDisable = ::ga2::load<uint8_t>(kQueueIndex);
        ::ga2::abi::setScalarReg(ctx.r[3], indexAfterDisable);
        ctx.pc = entryPc + 0x34u;
        const uint32_t tableIndex = indexAfterDisable << 2;
        ::ga2::abi::setScalarReg(ctx.r[2], tableIndex);
        ctx.pc = entryPc + 0x38u;
        const uint32_t nextIndex = indexAfterDisable + 1u;
        ::ga2::abi::setScalarReg(ctx.r[3], nextIndex);
        ctx.pc = entryPc + 0x3cu;
        ::ga2::abi::setScalarReg(ctx.r[16], 0x007f0000u);
        ctx.pc = entryPc + 0x40u;
        ::ga2::abi::setScalarReg(ctx.r[16], static_cast<uint32_t>(0x007f0000u + tableIndex));
        ctx.pc = entryPc + 0x44u;
        const int32_t signedThreadId = ::ga2::load<int32_t>(kQueueThreads + tableIndex);
        const uint64_t threadId = static_cast<uint64_t>(static_cast<int64_t>(signedThreadId));
        ::ga2::abi::setScalarReg(ctx.r[16], threadId);

        // jal EIntr at +0x48; sb v1,0(s1) is the live delay-slot operation at +0x4c.
        const uint32_t eIntrPc = entryPc + 0x48u;
        const uint32_t eIntrReturn = entryPc + 0x50u;
        ctx.pc = eIntrPc;
        ::ga2::abi::setScalarReg(ctx.r[31], eIntrReturn);
        ctx.pc = entryPc + 0x4cu;
        ctx.in_delay_slot = true;
        ctx.branch_pc = eIntrPc;
        ::ga2::store<uint8_t>(kQueueIndex, static_cast<uint8_t>(nextIndex));
        ctx.in_delay_slot = false;
        const GuestCallCheckpoint eIntrCheckpoint = beginGuestCall(kAddr_EIntr, eIntrPc, eIntrReturn);
        const int32_t restored = EIntr();
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], static_cast<uint64_t>(static_cast<int64_t>(restored)));
        finishGuestCall(eIntrCheckpoint, kAddr_EIntr, eIntrReturn, false);

        // jal WakeupThread at +0x50; daddu a0,s0,zero is its live delay-slot operation at +0x54.
        const uint32_t wakeupPc = entryPc + 0x50u;
        const uint32_t wakeupReturn = entryPc + 0x58u;
        ctx.pc = wakeupPc;
        ::ga2::abi::setScalarReg(ctx.r[31], wakeupReturn);
        ctx.pc = entryPc + 0x54u;
        ctx.in_delay_slot = true;
        ctx.branch_pc = wakeupPc;
        ::ga2::abi::setScalarReg(ctx.r[4], static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[16])));
        ctx.in_delay_slot = false;
        const GuestCallCheckpoint wakeupCheckpoint = beginGuestCall(kAddr_WakeupThread, wakeupPc, wakeupReturn);
        // The helper consumes the live context at its own entry, then restores that entry PC after syscall 0x33.
        (void)WakeupThread(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[4])));
        finishGuestCall(wakeupCheckpoint, kAddr_WakeupThread, wakeupReturn, true);
    }
    else
    {
        ctx.pc = entryPc + 0x58u;
    }

    // ld s0,0(sp); lui v1; ld s1,8(sp); addiu v0,zero,-1; ld ra,0x10(sp); sw v0,result.
    ctx.pc = entryPc + 0x58u;
    ::ga2::abi::setScalarReg(ctx.r[16], ::ga2::load<uint64_t>(stack));
    ctx.pc = entryPc + 0x5cu;
    ::ga2::abi::setScalarReg(ctx.r[3], kFinalV1);
    ctx.pc = entryPc + 0x60u;
    ::ga2::abi::setScalarReg(ctx.r[17], ::ga2::load<uint64_t>(stack + 0x08u));
    ctx.pc = entryPc + 0x64u;
    ::ga2::abi::setScalarReg(ctx.r[2], 0xffffffffffffffffull);
    ctx.pc = entryPc + 0x68u;
    ::ga2::abi::setScalarReg(ctx.r[31], ::ga2::load<uint64_t>(stack + 0x10u));
    ctx.pc = entryPc + 0x6cu;
    ::ga2::store<uint32_t>(kQueueResult, 0xffffffffu);

    // jr ra; addiu sp,sp,0x20 is the live delay slot at +0x74.
    const uint32_t jumpTarget = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[31]));
    ctx.pc = entryPc + 0x70u;
    ctx.pc = entryPc + 0x74u;
    ctx.in_delay_slot = true;
    ctx.branch_pc = entryPc + 0x70u;
    ::ga2::abi::setScalarReg(ctx.r[29], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(entryStack))));
    ctx.in_delay_slot = false;
    ctx.pc = jumpTarget;
    return -1;
}

GA2_END_DISC_NS
