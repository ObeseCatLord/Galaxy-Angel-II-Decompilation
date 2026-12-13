#include "ga2gen.h"

#include "ga2/data_addr_heap_lock.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHeapSemaLabel = 0x004e5d70u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHeapSemaLabel = 0x00503940u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHeapSemaLabel = 0x004e7a10u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHeapSemaLabel = 0x005121b0u;
#else
    constexpr uint32_t kHeapSemaLabel = 0x00504dd0u;
#endif
    constexpr uint32_t kSecondSemaLabel = kHeapSemaLabel + 0x10u;
    constexpr uint32_t kSemaLui = (kData_HeapLockSema + 0x8000u) & 0xffff0000u;
    constexpr uint32_t kSemaOffset = kData_HeapLockSema - kSemaLui;

    uint64_t readReg(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t address(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(readReg(ctx, reg));
    }

    void setWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    R5900Context &createAtEdge(R5900Context &ctx)
    {
        ctx.pc = kAddr_CreateSema;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        auto &active = *::ga2::g_env.ctx;
        CreateSema(readReg(active, 4));
        return *::ga2::g_env.ctx;
    }
}

// orig zettai 0x00278d90, mugen-1 0x00294990, mugen-2 0x0027a850, eigou-1 0x002a1710, eigou-2 0x00295a10; cluster C05961
// Create the heap-lock and second startup semaphore with their original stack parameter records.
int32_t supplement_crt0()
{
    using ::ga2::load;
    using ::ga2::store;
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t entry = kAddr_supplement_crt0;
    const uint32_t frame = address(ctx, 29) - 0x50u;
    setWord(ctx, 29, frame);
    setWord(ctx, 3, 1u);
    setWord(ctx, 2, kHeapSemaLabel);
    setWord(ctx, 5, kSecondSemaLabel);

    ctx.pc = entry + 0x18u;
    store<uint64_t>(frame + 0x40u, readReg(ctx, 31));
    setWord(ctx, 4, frame);
    ctx.pc = entry + 0x20u;
    store<uint32_t>(frame + 0x14u, address(ctx, 2));
    ctx.pc = entry + 0x24u;
    store<uint32_t>(frame + 0x28u, address(ctx, 3));
    ctx.pc = entry + 0x28u;
    store<uint32_t>(frame + 0x34u, address(ctx, 5));
    ctx.pc = entry + 0x2cu;
    store<uint32_t>(frame + 4u, address(ctx, 3));
    ctx.pc = entry + 0x30u;
    store<uint32_t>(frame + 8u, address(ctx, 3));
    setWord(ctx, 31, entry + 0x3cu);
    ctx.pc = entry + 0x38u;
    ctx.branch_pc = entry + 0x34u;
    ctx.in_delay_slot = true;
    store<uint32_t>(frame + 0x24u, address(ctx, 3));
    auto &first = createAtEdge(ctx);

    setWord(first, 3, kSemaLui);
    setWord(first, 4, address(first, 29) + 0x20u);
    setWord(first, 31, entry + 0x4cu);
    first.pc = entry + 0x48u;
    first.branch_pc = entry + 0x44u;
    first.in_delay_slot = true;
    store<uint32_t>(address(first, 3) + kSemaOffset, address(first, 2));
    auto &second = createAtEdge(first);

    setWord(second, 3, kSemaLui);
    const uint32_t liveFrame = address(second, 29);
    second.pc = entry + 0x50u;
    const uint64_t ra = load<uint64_t>(liveFrame + 0x40u);
    ::ga2::abi::setScalarReg(second.r[31], ra);
    second.pc = entry + 0x54u;
    store<uint32_t>(address(second, 3) + kSemaOffset + 4u, address(second, 2));
    setWord(second, 29, liveFrame + 0x50u);
    second.branch_pc = entry + 0x58u;
    second.pc = static_cast<uint32_t>(ra);
    second.in_delay_slot = false;
    return static_cast<int32_t>(readReg(second, 2));
}

GA2_END_DISC_NS
