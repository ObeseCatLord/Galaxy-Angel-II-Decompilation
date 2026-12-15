#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t address(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(low(ctx, reg));
    }

    void put(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    void putWord(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        put(ctx, reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    template<class Call>
    R5900Context *callGuestJal(uint32_t target, uint32_t jalPc, uint32_t returnPc, Call call)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        putWord(*ctx, 31, returnPc);
        ctx->branch_pc = jalPc;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = target;
        call(*ctx);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = returnPc;
        if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        return ::ga2::g_env.ctx;
    }
}

// orig zettai 0x00229988, mugen-1 0x002433e0, mugen-2 0x0022b438, eigou-1 0x002500e0, eigou-2 0x00244450; cluster C04666
// Descriptive name: release and register a block-table range at the current
// start or the lower bound, using the requested length at object+0x12.
int32_t Axl_ReserveBlockTableRange(gptr<void> object)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Axl_ReserveBlockTableRange;
    if (ctx->pc != entry)
        putWord(*ctx, 4, object.addr);
    const uint32_t frame = address(*ctx, 29) - 0x20u;
    putWord(*ctx, 29, frame);
    at<uint64_t>(frame + 0x08u) = low(*ctx, 17);
    put(*ctx, 17, low(*ctx, 4));
    at<uint64_t>(frame + 0x10u) = low(*ctx, 18);
    putWord(*ctx, 18, kData_BlockTable_7f96e8);
    at<uint64_t>(frame) = low(*ctx, 16);
    put(*ctx, 3, low(*ctx, 18));
    at<uint64_t>(frame + 0x18u) = low(*ctx, 31);

    constexpr uint32_t kTable = kData_BlockTable_7f96e8;
    const int32_t start = at<int16_t>(kTable + 0x200cu);
    const int32_t end = at<int16_t>(kTable + 0x200au);
    const uint16_t length = at<uint16_t>(address(*ctx, 17) + 0x12u);
    putWord(*ctx, 4, static_cast<uint32_t>(start));
    put(*ctx, 5, length); // first branch delay slot
    put(*ctx, 6, length);
    putWord(*ctx, 7, static_cast<uint32_t>(end));
    const bool currentFits = end - start >= length;
    put(*ctx, 2, currentFits ? 0u : 1u);
    ctx->branch_pc = entry + 0x3cu;

    bool reserve = currentFits;
    uint32_t releaseReturn = entry + 0x4cu;
    if (!currentFits)
    {
        const uint16_t lower = at<uint16_t>(kTable + 0x2008u);
        const int32_t alternate = static_cast<int16_t>(lower);
        putWord(*ctx, 4, static_cast<uint32_t>(alternate));
        put(*ctx, 5, lower); // second branch delay slot uses LHU
        reserve = end - alternate >= length;
        put(*ctx, 2, reserve ? 0u : 1u);
        if (reserve)
        {
            at<uint16_t>(kTable + 0x200cu) = lower;
            put(*ctx, 5, at<uint16_t>(address(*ctx, 17) + 0x12u));
            ctx->branch_pc = entry + 0x74u; // second JAL has a real delay slot
            releaseReturn = entry + 0x7cu;
        }
    }

    if (reserve)
    {
        ctx = callGuestJal(kAddr_Axl_ReleaseBlockRange, entry + (currentFits ? 0x44u : 0x74u), releaseReturn, [](const R5900Context &regs) {
            Axl_ReleaseBlockRange(static_cast<int32_t>(address(regs, 4)),
                                  static_cast<int32_t>(address(regs, 5)));
        });
        // The branch delay slot reads the current start after release. The
        // range being released may itself touch this guest memory.
        putWord(*ctx, 16, static_cast<uint32_t>(at<int16_t>(address(*ctx, 18) + 0x200cu)));
        put(*ctx, 5, low(*ctx, 17));
        put(*ctx, 4, low(*ctx, 16));
        ctx = callGuestJal(kAddr_Axl_SetBlockRangeFields, entry + 0x94u, entry + 0x9cu, [](const R5900Context &regs) {
            Axl_SetBlockRangeFields(static_cast<int64_t>(low(regs, 4)), gptr<void>(address(regs, 5)));
        });
        const uint32_t liveObject = address(*ctx, 17);
        const uint32_t flags = at<uint32_t>(liveObject);
        const uint32_t shifted = address(*ctx, 16) << 5;
        putWord(*ctx, 4, shifted);
        at<uint16_t>(address(*ctx, 18) + 0x200cu) = static_cast<uint16_t>(address(*ctx, 2));
        putWord(*ctx, 3, flags | 4u);
        at<uint16_t>(liveObject + 0x10u) = static_cast<uint16_t>(shifted);
        at<uint32_t>(liveObject) = flags | 4u;
        put(*ctx, 2, low(*ctx, 16));
    }
    else
        putWord(*ctx, 2, 0xffffffffu);

    const uint32_t liveFrame = address(*ctx, 29);
    put(*ctx, 16, at<uint64_t>(liveFrame));
    put(*ctx, 17, at<uint64_t>(liveFrame + 0x08u));
    put(*ctx, 18, at<uint64_t>(liveFrame + 0x10u));
    put(*ctx, 31, at<uint64_t>(liveFrame + 0x18u));
    putWord(*ctx, 29, liveFrame + 0x20u);
    ctx->pc = address(*ctx, 31);
    ctx->branch_pc = entry + 0xc8u;
    ctx->in_delay_slot = false;
    return static_cast<int32_t>(address(*ctx, 2));
}
GA2_END_DISC_NS
