#include "ga2gen.h"

#include "ga2/data_addr_heap_lock.h"
#include "ps2_syscalls.h"
#include "runtime/ee_scheduler.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kHeapLockLui = (kData_HeapLockOwner + 0x8000u) & 0xffff0000u;

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t address(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(low(ctx, reg));
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void put(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    void putWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        put(ctx, reg, signWord(value));
    }

    void finishReturn(R5900Context &ctx, uint32_t jr, uint32_t frame, uint32_t frameSize)
    {
        putWord(ctx, 29, frame + frameSize);
        ctx.branch_pc = jr;
        ctx.in_delay_slot = false;
        ctx.pc = address(ctx, 31);
    }
}

// orig zettai 0x002674b8, mugen-1 0x002830c0, mugen-2 0x00268f68, eigou-1 0x0028fe40, eigou-2 0x00284130; cluster C05644
// Newlib __malloc_lock acquires the heap semaphore once per owner and counts recursive entries.
void Libc_MallocLock(gptr<void> reent)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Libc_MallocLock;
    if (ctx->pc != entry)
        putWord(*ctx, 4, reent.addr);
    const uint32_t frame = address(*ctx, 29) - 0x20u;
    putWord(*ctx, 29, frame);
    ctx->pc = entry + 4u;
    store<uint64_t>(frame, low(*ctx, 16));
    ctx->pc = entry + 8u;
    store<uint64_t>(frame + 8u, low(*ctx, 17));
    ctx->pc = entry + 0xcu;
    store<uint64_t>(frame + 0x10u, low(*ctx, 31));

    // The GetThreadId JAL has a NOP delay. Its stock dispatch inherits branch_pc.
    putWord(*ctx, 31, entry + 0x18u);
    ctx->pc = kAddr_GetThreadId;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    GetThreadId();
    ctx = ::ga2::g_env.ctx;

    putWord(*ctx, 3, kHeapLockLui);
    put(*ctx, 16, low(*ctx, 2));
    putWord(*ctx, 17, kData_HeapLockOwner);
    putWord(*ctx, 4, kData_HeapLockDepth);
    ctx->pc = entry + 0x2cu;
    const uint32_t owner = load<uint32_t>(address(*ctx, 17));
    putWord(*ctx, 2, kHeapLockLui);
    ctx->branch_pc = entry + 0x30u;

    if (signWord(owner) == low(*ctx, 16))
    {
        ctx->pc = entry + 0x38u;
        const uint32_t nesting = load<uint32_t>(address(*ctx, 4)) + 1u;
        putWord(*ctx, 2, nesting);
        ctx->pc = entry + 0x44u;
        ctx->branch_pc = entry + 0x40u;
        ctx->in_delay_slot = true;
        store<uint32_t>(address(*ctx, 4), nesting);
        ctx->in_delay_slot = false;
    }
    else
    {
        putWord(*ctx, 31, entry + 0x50u);
        ctx->pc = entry + 0x4cu;
        ctx->branch_pc = entry + 0x48u;
        ctx->in_delay_slot = true;
        putWord(*ctx, 4, load<uint32_t>(kData_HeapLockSema));
        ctx->pc = kAddr_WaitSema;
        ctx->in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t callEpoch = inFiber ? scheduler.fiberEpoch() : 0u;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        WaitSema(low(*ctx, 4));
        ctx = ::ga2::g_env.ctx;

        // After the generated JAL parks, returning to its caller incurs a
        // dispatcher pass at the instruction after the WaitSema delay slot.
        ctx->pc = entry + 0x50u;
        if (inFiber && scheduler.fiberEpoch() != callEpoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }

        putWord(*ctx, 3, kHeapLockLui);
        ctx->pc = entry + 0x54u;
        store<uint32_t>(address(*ctx, 17), address(*ctx, 16));
        putWord(*ctx, 3, kData_HeapLockDepth);
        ctx->pc = entry + 0x5cu;
        const uint32_t nesting = load<uint32_t>(address(*ctx, 3)) + 1u;
        putWord(*ctx, 2, nesting);
        ctx->pc = entry + 0x64u;
        store<uint32_t>(address(*ctx, 3), nesting);
    }

    const uint32_t liveFrame = address(*ctx, 29);
    ctx->pc = entry + 0x68u;
    put(*ctx, 16, load<uint64_t>(liveFrame));
    ctx->pc = entry + 0x6cu;
    put(*ctx, 17, load<uint64_t>(liveFrame + 8u));
    ctx->pc = entry + 0x70u;
    put(*ctx, 31, load<uint64_t>(liveFrame + 0x10u));
    finishReturn(*ctx, entry + 0x74u, liveFrame, 0x20u);
}

// orig zettai 0x00267538, mugen-1 0x00283140, mugen-2 0x00268fe8, eigou-1 0x0028fec0, eigou-2 0x002841b0; cluster C05645
// Newlib __malloc_unlock decrements the recursion count. The last release tail-dispatches SignalSema.
void Libc_MallocUnlock(gptr<void> reent)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Libc_MallocUnlock;
    if (ctx->pc != entry)
        putWord(*ctx, 4, reent.addr);
    const uint32_t frame = address(*ctx, 29) - 0x10u;
    putWord(*ctx, 29, frame);
    putWord(*ctx, 3, kHeapLockLui);
    ctx->pc = entry + 8u;
    store<uint64_t>(frame, low(*ctx, 31));
    putWord(*ctx, 3, kData_HeapLockDepth);
    ctx->pc = entry + 0x10u;
    const uint32_t count = load<uint32_t>(kData_HeapLockDepth) - 1u;
    putWord(*ctx, 2, count);
    ctx->pc = entry + 0x1cu;
    ctx->branch_pc = entry + 0x18u;
    ctx->in_delay_slot = true;
    store<uint32_t>(kData_HeapLockDepth, count);
    ctx->in_delay_slot = false;

    if (count != 0u)
    {
        ctx->pc = entry + 0x40u;
        put(*ctx, 31, load<uint64_t>(frame));
        finishReturn(*ctx, entry + 0x44u, frame, 0x10u);
        return;
    }

    putWord(*ctx, 2, kHeapLockLui);
    ctx->pc = entry + 0x24u;
    put(*ctx, 31, load<uint64_t>(frame));
    ctx->pc = entry + 0x28u;
    putWord(*ctx, 4, load<uint32_t>(kData_HeapLockSema));
    putWord(*ctx, 5, kHeapLockLui);
    putWord(*ctx, 3, 0xffffffffu);
    ctx->pc = entry + 0x34u;
    store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);

    putWord(*ctx, 29, frame + 0x10u);
    // The generated tail calls the named syscall wrapper directly. That wrapper
    // sets the return PC before signaling, which can wake a higher-priority waiter.
    ctx->branch_pc = entry + 0x38u;
    ctx->pc = address(*ctx, 31);
    const auto &env = ::ga2::g_env;
    ps2_syscalls::SignalSema(env.rdram, ctx, env.runtime);
}

GA2_END_DISC_NS
