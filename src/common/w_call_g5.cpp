#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // The original returns to the dispatcher between separately registered blocks.
    void dispatchBlock(R5900Context *ctx, uint32_t pc)
    {
        ctx->pc = pc;
        ctx->in_delay_slot = false;
        auto *rt = ::ga2::g_env.runtime;
        if (!rt) return;
        auto &scheduler = rt->eeScheduler();
        if (scheduler.fiberBoundaries(ctx) && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    uint32_t low(unsigned reg)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[reg]));
    }

    void set32(R5900Context *ctx, unsigned reg, uint32_t value)
    {
        const uint64_t signExtended = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        ::ga2::abi::setScalarReg(ctx->r[reg], signExtended);
    }

    R5900Context *atEntry(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }

    // Literal transcription of the descending store/branch/delay-slot loop shared by these leaves.
    void clearDescending(::ga2::gptr<void> self, uint32_t entry, uint32_t offset, uint32_t initial,
                         uint32_t stride, uint32_t loopOffset, uint32_t branchOffset)
    {
        auto *ctx = atEntry(entry);
        if (!ctx)
        {
            const uint32_t start = self.addr + offset;
            for (uint32_t n = 0; n <= initial; ++n)
                ::ga2::store<uint32_t>(start - n * stride, 0u);
            return;
        }

        const uint32_t start = low(4u) + offset;
        set32(ctx, 4u, start);
        set32(ctx, 2u, initial);
        for (;;)
        {
            ctx = ::ga2::g_env.ctx;
            set32(ctx, 2u, low(2u) - 1u);
            ::ga2::store<uint32_t>(low(4u), 0u);
            // The branch delay instruction updates a0 even on the exiting iteration.
            set32(ctx, 4u, low(4u) - stride);
            ctx->branch_pc = entry + branchOffset;
            ctx->in_delay_slot = false;
            if (static_cast<int32_t>(low(2u)) < 0)
                break;
            ctx->pc = entry + loopOffset;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        }
        ctx->in_delay_slot = false;
        ctx->pc = low(31u); // The final JR has a NOP delay slot and preserves the last bgez branch_pc.
    }
} // namespace

// orig zettai 0x165c98, mugen-1 0x170298, mugen-2 0x167738, eigou-1 0x173f68, eigou-2 0x170db8; cluster 1744
// Clears the descending word range, including the final store and delay-slot pointer update.
void Game_ClearMapAttributeRecords_C01744(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0x7a0u, initial = 0x21u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset = 0xe44u, initial = 0x26u;
#else
    constexpr uint32_t offset = 0xc58u, initial = 0x26u;
#endif
    clearDescending(self, kAddr_Game_ClearMapAttributeRecords_C01744, offset, initial, 4u, 0x08u, 0x1cu);
}

// orig zettai 0x165dd8, mugen-1 0x1703d8, mugen-2 0x167878, eigou-1 0x1740a8, eigou-2 0x170ef8; cluster 1748
// Clears four descending words, retaining the final counter and delay-slot pointer update.
void Game_ClearMapAttributeTail_C01748(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0x7b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset = 0xe54u;
#else
    constexpr uint32_t offset = 0xc68u;
#endif
    clearDescending(self, kAddr_Game_ClearMapAttributeTail_C01748, offset, 3u, 4u, 0x08u, 0x1cu);
}

// orig zettai 0x1d4148, mugen-1 0x1ec378, mugen-2 0x1d5be8, eigou-1 0x1f6368, eigou-2 0x1ecf58; cluster 3368
// Clears five words at the observed 0x14-byte descending stride.
void Game_ClearAdveffectRecords_C03368(::ga2::gptr<void> self)
{
    clearDescending(self, kAddr_Game_ClearAdveffectRecords_C03368, 0x50u, 4u, 0x14u, 0x08u, 0x1cu);
}


// orig zettai 0x21c1c8, mugen-1 0x235bb8, mugen-2 0x21dc78, eigou-1 0x2428b8, eigou-2 0x236c28; cluster C04482
// Sets the in-memory flag once; the return and register effects continue through the split JR fragment.
uint64_t Common_AsnSetMemory_C04482(::ga2::gptr<void> self, uint64_t value)
{
    const uint32_t entry = kAddr_Common_AsnSetMemory_C04482;
    const uint32_t object = self.addr;
    const uint32_t loaded = ::ga2::load<uint32_t>(object + 0x0cu);
    const uint64_t v1 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(loaded)));
    const uint64_t a2 = v1 | 2u;
    const uint32_t flag = loaded & 2u;
    uint64_t result;
    if (flag)
    {
        result = UINT64_MAX;
    }
    else
    {
        ::ga2::store<uint32_t>(object + 0x0cu, static_cast<uint32_t>(a2));
        result = value;
        ::ga2::store<uint32_t>(object + 0x1cu, static_cast<uint32_t>(value));
    }

    if (auto *const ctx = atEntry(entry))
    {
        set32(ctx, 3u, flag);
        ::ga2::abi::setScalarReg(ctx->r[6], a2);
        ::ga2::abi::setScalarReg(ctx->r[2], result);
        ctx->branch_pc = entry + 0x0cu; // bnez's branch PC survives the continuation JR with its NOP slot.
        ctx->in_delay_slot = false;
        dispatchBlock(ctx, entry + 0x20u);
        ::ga2::g_env.ctx->pc = low(31u);
    }
    return result;
}

// orig zettai 0x230c98, mugen-1 0x24a6f8, mugen-2 0x232748, eigou-1 0x2573f8, eigou-2 0x24b768; cluster C04759
// Sets the Axl path utility bit in the disc-specific global, then falls through to its registered JR fragment.
void Axl_SetPathUtilFlag_C04759()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t base = 0x007fbaf0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t base = 0x00519630u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t base = 0x007fd770u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0x00527eb0u;
#else
    constexpr uint32_t base = 0x0051aab0u;
#endif
    const uint32_t address = base + 0x1d90u;
    const uint64_t updated = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(::ga2::load<uint32_t>(address)))) | 0x400u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(updated));
    if (auto *const ctx = atEntry(kAddr_Axl_SetPathUtilFlag_C04759))
    {
        set32(ctx, 3u, base);
        ::ga2::abi::setScalarReg(ctx->r[2], updated);
        ctx->in_delay_slot = false;
        dispatchBlock(ctx, kAddr_Axl_SetPathUtilFlag_C04759 + 0x14u);
        ::ga2::g_env.ctx->pc = low(31u); // The registered JR has a NOP delay slot.
    }
}

// orig zettai 0x241df8, mugen-1 0x25b9f8, mugen-2 0x2438a8, eigou-1 0x2686f8, eigou-2 0x25ca68; cluster C04988
// Initializes the two-word skin-clump record and returns zero through the split continuation's JR delay store.
uint64_t Axl_InitSkinClump_C04988(uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t base = 0x002cf8c0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t base = 0x002ebec0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t base = 0x002d13c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0x002f9fc0u;
#else
    constexpr uint32_t base = 0x002ecf80u;
#endif
    ::ga2::store<uint32_t>(base + 8u, 1u);
    ::ga2::store<uint32_t>(base + 4u, value);
    if (auto *const ctx = atEntry(kAddr_Axl_InitSkinClump_C04988))
    {
        set32(ctx, 3u, base);
        set32(ctx, 5u, 1u);
        ::ga2::abi::setScalarReg(ctx->r[2], 0u);
        ctx->branch_pc = kAddr_Axl_InitSkinClump_C04988 + 0x14u;
        ctx->in_delay_slot = false;
        ctx->pc = low(31u);
    }
    return 0u;
}

// orig zettai 0x190640, mugen-1 0x19dd04, mugen-2 0x1920e0, eigou-1 0x1a31a8, eigou-2 0x19e890; cluster C02353
// Searches backward for a live collision record, transforms its matrix by the record vector, and returns its index.
uint64_t Game_TransformCollisionToRescache_C02353(::ga2::gptr<void> self, ::ga2::gptr<void> output,
                                                   int64_t indexArg)
{
    uint32_t entry, entryBranch, body, loopBranch, returnJr, failureJr;
#if GA2_DISC_IS(ZETTAI)
    entry = 0x00190640u; entryBranch = entry; body = 0x001905e8u; loopBranch = 0x001905f8u;
    returnJr = 0x00190634u; failureJr = 0x00190648u;
#elif GA2_DISC_IS(MUGEN_1)
    entry = 0x0019dd04u; entryBranch = 0x0019dd08u; body = 0x0019dcb0u; loopBranch = 0x0019dcc0u;
    returnJr = 0x0019dcfcu; failureJr = 0x0019dd10u;
#elif GA2_DISC_IS(MUGEN_2)
    entry = 0x001920e0u; entryBranch = entry; body = 0x00192088u; loopBranch = 0x00192098u;
    returnJr = 0x001920d4u; failureJr = 0x001920e8u;
#elif GA2_DISC_IS(EIGOU_1)
    entry = 0x001a31a8u; entryBranch = entry; body = 0x001a3150u; loopBranch = 0x001a3160u;
    returnJr = 0x001a319cu; failureJr = 0x001a31b0u;
#else
    entry = 0x0019e890u; entryBranch = entry; body = 0x0019e838u; loopBranch = 0x0019e848u;
    returnJr = 0x0019e884u; failureJr = 0x0019e898u;
#endif
    auto *ctx = atEntry(entry);
    const bool direct = ctx != nullptr;
    uint32_t root = direct ? low(4u) : self.addr;
    uint32_t destination = direct ? low(5u) : output.addr;
    uint64_t rawIndex = direct ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[6u]))
                               : static_cast<uint64_t>(indexArg); // bgezl tests the whole register
    if (direct && entry != entryBranch) dispatchBlock(ctx, entryBranch);
    const auto signedIndex = [](uint64_t n) { return static_cast<int64_t>(n); };

    for (;;)
    {
        if (signedIndex(rawIndex) < 0)
        {
            if (direct)
            {
                ctx = ::ga2::g_env.ctx;
                dispatchBlock(ctx, failureJr);
                ctx = ::ga2::g_env.ctx;
                set32(ctx, 2u, 0xffffffffu);
                ctx->branch_pc = failureJr;
                ctx->in_delay_slot = false;
                ctx->pc = low(31u);
            }
            return UINT64_MAX;
        }

        // bgezl's taken delay slot reloads the table root each time the backward branch resumes.
        const uint32_t table = ::ga2::load<uint32_t>(root + 4u);
        if (direct)
        {
            ctx = ::ga2::g_env.ctx;
            set32(ctx, 2u, table);
            ctx->branch_pc = entryBranch;
            ctx->in_delay_slot = false;
            dispatchBlock(ctx, body);
            ctx = ::ga2::g_env.ctx;
        }
        const uint32_t scaled = static_cast<uint32_t>(static_cast<uint32_t>(rawIndex) << 2);
        const uint32_t slot = table + scaled;
        const uint32_t record = ::ga2::load<uint32_t>(slot);
        const uint32_t live = ::ga2::load<uint32_t>(record + 0x8cu);
        if (direct)
        {
            set32(ctx, 2u, table);
            set32(ctx, 3u, scaled);
            set32(ctx, 2u, slot);
            set32(ctx, 7u, record);
            set32(ctx, 3u, live);
        }

        if (static_cast<int32_t>(live) > 0)
        {
            const uint32_t matrix = ::ga2::load<uint32_t>(record + 8u);
            const uint32_t matrixAddress = matrix + 0x90u;
            const uint32_t vectorAddress = record + 0xd0u;
            ::ga2::vu0::Vec vf4 = ::ga2::vu0::lqc2(matrixAddress);
            ::ga2::vu0::Vec vf5 = ::ga2::vu0::lqc2(matrixAddress + 0x10u);
            ::ga2::vu0::Vec vf6 = ::ga2::vu0::lqc2(matrixAddress + 0x20u);
            ::ga2::vu0::Vec vf7 = ::ga2::vu0::lqc2(matrixAddress + 0x30u);
            ::ga2::vu0::Vec vf8 = ::ga2::vu0::lqc2(vectorAddress);
            __m128 acc = ::ga2::vu0::mul<::ga2::vu0::XYZW>(_mm_setzero_ps(), vf4,
                                                           ::ga2::vu0::bc<::ga2::vu0::x>(vf8));
            acc = ::ga2::vu0::madda<::ga2::vu0::XYZW>(acc, vf5, ::ga2::vu0::bc<::ga2::vu0::y>(vf8));
            acc = ::ga2::vu0::madda<::ga2::vu0::XYZW>(acc, vf6, ::ga2::vu0::bc<::ga2::vu0::z>(vf8));
            const ::ga2::vu0::Vec vf9 = ::ga2::vu0::madd<::ga2::vu0::XYZW>(_mm_setzero_ps(), acc, vf7,
                                                                            ::ga2::vu0::bc<::ga2::vu0::w>(vf8));
            ::ga2::vu0::sqc2(destination, vf9);
            if (direct)
            {
                ctx = ::ga2::g_env.ctx;
                ::ga2::vu0::set(4u, vf4); ::ga2::vu0::set(5u, vf5); ::ga2::vu0::set(6u, vf6);
                ::ga2::vu0::set(7u, vf7); ::ga2::vu0::set(8u, vf8); ::ga2::vu0::setAcc(acc);
                ::ga2::vu0::set(9u, vf9);
                set32(ctx, 3u, vectorAddress);
                ::ga2::abi::setScalarReg(ctx->r[2u], rawIndex);
                ctx->branch_pc = returnJr;
                ctx->in_delay_slot = false;
                ctx->pc = low(31u);
            }
            return rawIndex;
        }

        // blezl takes its delay-slot decrement and returns to the entry's bgezl.
        rawIndex = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(rawIndex) - 1u)));
        if (direct)
        {
            ctx = ::ga2::g_env.ctx;
            set32(ctx, 6u, static_cast<uint32_t>(rawIndex));
            ctx->branch_pc = loopBranch;
            ctx->in_delay_slot = false;
            dispatchBlock(ctx, entryBranch);
            ctx = ::ga2::g_env.ctx;
            rawIndex = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[6u]));
            root = low(4u);
            destination = low(5u);
        }
    }
}
GA2_END_DISC_NS
