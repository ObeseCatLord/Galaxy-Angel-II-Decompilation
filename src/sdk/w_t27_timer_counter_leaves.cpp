#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kTimerState = kData_Data_D01288_t27;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTimerStateLui = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTimerStateLui = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTimerStateLui = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTimerStateLui = 0x00300000u;
#else
    constexpr uint32_t kTimerStateLui = 0x002f0000u;
#endif

    uint64_t low64(R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setU64(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        if (ctx != nullptr)
            ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

    void setS32(R5900Context *ctx, unsigned reg, int32_t value)
    {
        setU64(ctx, reg, static_cast<uint64_t>(static_cast<int64_t>(value)));
    }

    void finish(R5900Context *ctx, uint32_t entry, uint32_t jrOffset)
    {
        if (ctx == nullptr)
            return;
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(low64(ctx, 31u));
    }

    void setPc(R5900Context *ctx, uint32_t entry, uint32_t offset)
    {
        if (ctx != nullptr)
            ctx->pc = entry + offset;
    }
}

// orig zettai 0x00279f50, mugen-1 0x00295b50, mugen-2 0x0027ba10, eigou-1 0x002a28d0, eigou-2 0x00296bd0; cluster C06003
// SDK symbol database match: iAllocTimerCounter. Pops the head timer slot and assigns its generation handle.
int32_t iAllocTimerCounter()
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_iAllocTimerCounter;
    if (ctx != nullptr)
        ctx->pc = entry;

    setS32(ctx, 2u, static_cast<int32_t>(kTimerStateLui)); // lui v0, segment
    setS32(ctx, 7u, static_cast<int32_t>(kTimerState));    // addiu a3, v0, signed displacement

    setPc(ctx, entry, 0x08u); // lw a2, 0x14(a3)
    const int32_t freeHead = ::ga2::load<int32_t>(kTimerState + 0x14u);
    setS32(ctx, 6u, freeHead); // lw a2, 0x14(a3)
    if (freeHead == 0)
    {
        setS32(ctx, 2u, static_cast<int32_t>(0x80000000u)); // lui v0, 0x8000
        if (ctx != nullptr)
            setU64(ctx, 2u, low64(ctx, 2u) | 0x8005u); // ori v0, v0, 0x8005 in JR delay slot
        finish(ctx, entry, 0x18u);
        return static_cast<int32_t>(0x80008005u);
    }

    const uint32_t object = static_cast<uint32_t>(freeHead);
    setPc(ctx, entry, 0x20u); // lw v0, 0x10(a3)
    const int32_t allocationCount = ::ga2::load<int32_t>(kTimerState + 0x10u);
    setS32(ctx, 2u, allocationCount); // lw v0, 0x10(a3)

    const uint32_t shiftedObjectBits = object << 4u;
    const uint64_t shiftedObjectLane = sign32(shiftedObjectBits);
    setS32(ctx, 5u, static_cast<int32_t>(shiftedObjectBits)); // sll a1, a2, 4

    setPc(ctx, entry, 0x28u); // lw a0, 0(a2)
    const int32_t nextFree = ::ga2::load<int32_t>(object);
    setS32(ctx, 4u, nextFree); // lw a0, 0(a2)

    const uint32_t nextAllocationBits = static_cast<uint32_t>(allocationCount) + 1u;
    setS32(ctx, 2u, static_cast<int32_t>(nextAllocationBits)); // addiu v0, v0, 1
    setPc(ctx, entry, 0x30u); // sw zero, 0x28(a2)
    ::ga2::store<uint32_t>(object + 0x28u, 0u);
    setPc(ctx, entry, 0x34u); // sw v0, 0x10(a3)
    ::ga2::store<uint32_t>(kTimerState + 0x10u, nextAllocationBits);
    setPc(ctx, entry, 0x38u); // sw zero, 0xC(a2)
    ::ga2::store<uint32_t>(object + 0x0cu, 0u);
    setPc(ctx, entry, 0x3cu); // sw a0, 0x14(a3)
    ::ga2::store<uint32_t>(kTimerState + 0x14u, static_cast<uint32_t>(nextFree));

    setPc(ctx, entry, 0x40u); // lw v1, 0xC(a3)
    const int32_t serialBeforeIncrement = ::ga2::load<int32_t>(kTimerState + 0x0cu);
    setS32(ctx, 3u, serialBeforeIncrement); // lw v1, 0xC(a3)
    setPc(ctx, entry, 0x44u); // sd zero, 0x18(a2)
    ::ga2::store<uint64_t>(object + 0x18u, 0u);

    const uint32_t serialNextBits = static_cast<uint32_t>(serialBeforeIncrement) + 1u;
    setS32(ctx, 3u, static_cast<int32_t>(serialNextBits)); // addiu v1, v1, 1
    setPc(ctx, entry, 0x4cu); // sw v1, 0xC(a3)
    ::ga2::store<uint32_t>(kTimerState + 0x0cu, serialNextBits);

    setPc(ctx, entry, 0x50u); // lw v0, 0xC(a3)
    const int32_t serialForGeneration = ::ga2::load<int32_t>(kTimerState + 0x0cu);
    setS32(ctx, 2u, serialForGeneration); // lw v0, 0xC(a3)
    const uint32_t generation = ((static_cast<uint32_t>(serialForGeneration) << 1u) & 0x3feu) | 1u;
    setU64(ctx, 2u, generation); // sll/andi/ori v0
    setPc(ctx, entry, 0x60u); // sw v0, 8(a2)
    ::ga2::store<uint32_t>(object + 8u, generation);

    setPc(ctx, entry, 0x64u); // lw v0, 8(a2)
    const int32_t reloadedGeneration = ::ga2::load<int32_t>(object + 8u);
    setS32(ctx, 2u, reloadedGeneration); // lw v0, 8(a2)
    const uint64_t resultLane = shiftedObjectLane | sign32(static_cast<uint32_t>(reloadedGeneration));
    // or v0, a1, v0 in JR delay slot
    setU64(ctx, 2u, resultLane);
    finish(ctx, entry, 0x68u);
    return static_cast<int32_t>(static_cast<uint32_t>(resultLane));
}

// orig zettai 0x0027a0f8, mugen-1 0x00295cf8, mugen-2 0x0027bbb8, eigou-1 0x002a2a78, eigou-2 0x00296d78; cluster C06007
// SDK symbol database match: iGetTimerUsedUnusedCounters. Optional outputs use full-width zero tests and are written in order.
int32_t iGetTimerUsedUnusedCounters(int64_t usedOut, int64_t unusedOut)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_iGetTimerUsedUnusedCounters;
    if (ctx != nullptr)
        ctx->pc = entry;

    setS32(ctx, 2u, static_cast<int32_t>(kTimerStateLui)); // lui v0, segment
    setS32(ctx, 3u, static_cast<int32_t>(kTimerState));    // addiu v1, v0, signed displacement
    setPc(ctx, entry, 0x08u); // lw v0, 8(v1)
    const int32_t state = ::ga2::load<int32_t>(kTimerState + 8u);
    setS32(ctx, 2u, state); // lw v0, 8(v1)
    if (state < 0)
    {
        setS32(ctx, 2u, static_cast<int32_t>(0x80000000u)); // lui v0, 0x8000
        if (ctx != nullptr)
            setU64(ctx, 2u, low64(ctx, 2u) | 0x8001u); // ori v0, v0, 0x8001 in JR delay slot
        finish(ctx, entry, 0x18u);
        return static_cast<int32_t>(0x80008001u);
    }

    // beqz a0 tests the entire guest lane; the address used by SW is its low word.
    if (usedOut != 0)
    {
        setPc(ctx, entry, 0x28u); // lw v0, 0x10(v1)
        const int32_t used = ::ga2::load<int32_t>(kTimerState + 0x10u);
        setS32(ctx, 2u, used); // lw v0, 0x10(v1)
        setPc(ctx, entry, 0x2cu); // sw v0, 0(a0)
        ::ga2::store<uint32_t>(static_cast<uint32_t>(usedOut), static_cast<uint32_t>(used));
    }

    // Reload after the first optional output: it may alias the state storage.
    if (unusedOut != 0)
    {
        setPc(ctx, entry, 0x38u); // lw v1, 0x10(v1)
        const int32_t used = ::ga2::load<int32_t>(kTimerState + 0x10u);
        setS32(ctx, 3u, used); // lw v1, 0x10(v1)
        setS32(ctx, 2u, 0x80); // addiu v0, zero, 0x80
        const uint32_t unusedBits = 0x80u - static_cast<uint32_t>(used);
        setS32(ctx, 2u, static_cast<int32_t>(unusedBits)); // subu v0, v0, v1
        setPc(ctx, entry, 0x44u); // sw v0, 0(a1)
        ::ga2::store<uint32_t>(static_cast<uint32_t>(unusedOut), unusedBits);
    }

    setU64(ctx, 2u, 0u); // daddu v0, zero, zero in the final JR delay slot
    finish(ctx, entry, 0x48u);
    return 0;
}

// orig zettai 0x00279fc0, mugen-1 0x00295bc0, mugen-2 0x0027ba80, eigou-1 0x002a2940, eigou-2 0x00296c40; cluster C06004
// SDK symbol database match: AllocTimerCounter. Disables interrupts, allocates a counter, and restores interrupts iff DIntr returned nonzero.
int32_t AllocTimerCounter()
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_AllocTimerCounter;
    const auto low = [&ctx](unsigned reg) { return low64(ctx, reg); };
    const auto put = [&ctx](unsigned reg, uint64_t value) { setU64(ctx, reg, value); };
    const auto callEdge = [&](uint32_t offset, uint32_t target, bool activeDelaySlot)
    {
        put(31u, entry + offset + 8u);
        if (activeDelaySlot)
            ctx->branch_pc = entry + offset;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };

    ctx->pc = entry;
    const uint32_t frame = static_cast<uint32_t>(low(29u)) - 0x30u;
    put(29u, sign32(frame));
    ::ga2::store<uint64_t>(frame + 0x10u, low(17u));
    ::ga2::store<uint64_t>(frame, low(16u));
    ::ga2::store<uint64_t>(frame + 0x20u, low(31u));

    callEdge(0x10u, kAddr_DIntr, false); // JAL DIntr, NOP delay slot.
    (void)DIntr();
    ctx = ::ga2::g_env.ctx;

    // The JAL's delay slot captures DIntr's result before the allocator runs.
    put(16u, low(2u));
    callEdge(0x18u, kAddr_iAllocTimerCounter, true);
    (void)iAllocTimerCounter();
    ctx = ::ga2::g_env.ctx;

    // beqz s0, +0x30; daddu s1,v0,zero is its active delay slot on both paths.
    ctx->pc = entry + 0x24u;
    ctx->branch_pc = entry + 0x20u;
    ctx->in_delay_slot = true;
    put(17u, low(2u));
    ctx->in_delay_slot = false;

    if (low(16u) != 0u)
    {
        callEdge(0x28u, kAddr_EIntr, false); // JAL EIntr, NOP delay slot.
        (void)EIntr();
        ctx = ::ga2::g_env.ctx;
    }

    // Restore the saved allocation result at the shared branch target and JAL continuation.
    ctx->pc = entry + 0x30u;
    put(2u, low(17u));
    const uint32_t liveFrame = static_cast<uint32_t>(low(29u));
    put(31u, ::ga2::load<uint64_t>(liveFrame + 0x20u));
    put(17u, ::ga2::load<uint64_t>(liveFrame + 0x10u));
    put(16u, ::ga2::load<uint64_t>(liveFrame));
    const uint64_t returnAddress = low(31u);
    put(29u, sign32(static_cast<uint32_t>(liveFrame + 0x30u)));
    ctx->branch_pc = entry + 0x40u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(returnAddress);
    return static_cast<int32_t>(low(2u));
}

// orig zettai 0x0027a148, mugen-1 0x00295d48, mugen-2 0x0027bc08, eigou-1 0x002a2ac8, eigou-2 0x00296dc8; cluster C06008
// SDK symbol database match: GetTimerUsedUnusedCounters. Preserves both full-width output pointers across DIntr before forwarding them.
int32_t GetTimerUsedUnusedCounters(int64_t usedOut, int64_t unusedOut)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_GetTimerUsedUnusedCounters;
    const auto low = [&ctx](unsigned reg) { return low64(ctx, reg); };
    const auto put = [&ctx](unsigned reg, uint64_t value) { setU64(ctx, reg, value); };
    const auto callEdge = [&](uint32_t offset, uint32_t target, bool activeDelaySlot)
    {
        put(31u, entry + offset + 8u);
        if (activeDelaySlot)
            ctx->branch_pc = entry + offset;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };

    ctx->pc = entry;
    const uint32_t frame = static_cast<uint32_t>(low(29u)) - 0x40u;
    put(29u, sign32(frame));
    ::ga2::store<uint64_t>(frame + 0x10u, low(17u));
    ::ga2::store<uint64_t>(frame, low(16u));
    put(17u, low(5u));
    ::ga2::store<uint64_t>(frame + 0x20u, low(18u));
    ::ga2::store<uint64_t>(frame + 0x30u, low(31u));

    // The JAL delay slot preserves a0 before DIntr writes its result there.
    put(16u, low(4u));
    callEdge(0x18u, kAddr_DIntr, true);
    (void)DIntr();
    ctx = ::ga2::g_env.ctx;
    put(4u, low(16u)); // daddu a0,s0,zero
    put(18u, low(2u)); // daddu s2,v0,zero

    // Forward the live registers after the checkpoint; a1 is assigned in the JAL delay slot.
    put(5u, low(17u));
    callEdge(0x28u, kAddr_iGetTimerUsedUnusedCounters, true);
    (void)iGetTimerUsedUnusedCounters(static_cast<int64_t>(low(4u)), static_cast<int64_t>(low(5u)));
    ctx = ::ga2::g_env.ctx;

    // beqz s2, +0x40; daddu s0,v0,zero is the active delay slot on either path.
    ctx->pc = entry + 0x34u;
    ctx->branch_pc = entry + 0x30u;
    ctx->in_delay_slot = true;
    put(16u, low(2u));
    ctx->in_delay_slot = false;
    if (low(18u) != 0u)
    {
        callEdge(0x38u, kAddr_EIntr, false); // JAL EIntr, NOP delay slot.
        (void)EIntr();
        ctx = ::ga2::g_env.ctx;
    }

    ctx->pc = entry + 0x40u;
    put(2u, low(16u));
    const uint32_t liveFrame = static_cast<uint32_t>(low(29u));
    put(31u, ::ga2::load<uint64_t>(liveFrame + 0x30u));
    put(18u, ::ga2::load<uint64_t>(liveFrame + 0x20u));
    put(17u, ::ga2::load<uint64_t>(liveFrame + 0x10u));
    put(16u, ::ga2::load<uint64_t>(liveFrame));
    const uint64_t returnAddress = low(31u);
    put(29u, sign32(static_cast<uint32_t>(liveFrame + 0x40u)));
    ctx->branch_pc = entry + 0x54u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(returnAddress);
    return static_cast<int32_t>(low(2u));
}

GA2_END_DISC_NS
