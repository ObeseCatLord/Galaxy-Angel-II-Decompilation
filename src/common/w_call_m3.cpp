#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "ps2_syscalls.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t m3Reg(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t m3Low(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[index]));
    }

    uint64_t m3Word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void m3Set(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], value);
    }

    void m3SetWord(R5900Context &ctx, unsigned index, uint32_t value)
    {
        m3Set(ctx, index, m3Word(value));
    }

    void m3DispatchJal(R5900Context *&ctx, uint32_t entry, uint32_t offset, uint32_t target)
    {
        m3SetWord(*ctx, 31u, entry + offset + 8u);
        ctx->branch_pc = entry + offset;
        ctx->in_delay_slot = false;
        ctx->pc = target;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    }

    void m3WaitSema(R5900Context *&ctx, uint32_t entry, uint32_t offset, uint64_t id,
                    uint32_t delayRegister = 0u, uint32_t delayValue = 0u)
    {
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
        if (delayRegister != 0u)
            m3SetWord(*ctx, delayRegister, delayValue); // JAL delay instruction executes before WaitSema.
        m3SetWord(*ctx, 4u, static_cast<uint32_t>(id));
        m3DispatchJal(ctx, entry, offset, kAddr_WaitSema);
        (void)WaitSema(m3Reg(*ctx, 4u));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + offset + 8u; // JAL+8 resumes only after the callee returns.
        if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void m3TailSignalSema(R5900Context *&ctx, uint32_t entry, uint32_t jumpOffset, uint32_t target)
    {
        // The J tail transfer preserves the caller's restored RA. Its delay
        // slot has already restored SP before this separate generated callee.
        ctx->branch_pc = entry + jumpOffset;
        ctx->in_delay_slot = false;
        // This is a tail J, not a JAL. The generated SignalSema shim issues
        // the syscall with the caller's existing v1/a0 and adds no call frame.
        ctx->pc = target;
        ::ps2_syscalls::SignalSema(::ga2::g_env.rdram, ctx, ::ga2::g_env.runtime);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = target;
    }
}

// orig zettai 0x00237748, mugen-1 0x002511a8, mugen-2 0x002391f8, eigou-1 0x0025dea8, eigou-2 0x00252218; cluster C04835
// Sets the per-disc wait flag, waits on the AXL semaphore, then returns the signed DSRA32 result of GS_CSR bit 13.
int32_t Game_C04835()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSemaphoreGlobal = 0x002cf77cu;
    constexpr uint32_t kWaitFlag = 0x002cf770u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSemaphoreGlobal = 0x002ebd7cu;
    constexpr uint32_t kWaitFlag = 0x002ebd70u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSemaphoreGlobal = 0x002d127cu;
    constexpr uint32_t kWaitFlag = 0x002d1270u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSemaphoreGlobal = 0x002f9e7cu;
    constexpr uint32_t kWaitFlag = 0x002f9e70u;
#else
    constexpr uint32_t kSemaphoreGlobal = 0x002ece3cu;
    constexpr uint32_t kWaitFlag = 0x002ece30u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_C04835;
    const uint32_t originalSp = m3Low(*ctx, 29u);
    const uint32_t frame = originalSp - 0x10u;

    // LUI globals are followed by ADDIU/LW before the call frame and flag store.
    const uint32_t semaphore = ::ga2::load<uint32_t>(kSemaphoreGlobal);
    m3SetWord(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, m3Reg(*ctx, 31u));
    m3SetWord(*ctx, 4u, semaphore); // lw a0, per-disc semaphore global
    m3SetWord(*ctx, 3u, 1u);
    ::ga2::store<uint32_t>(kWaitFlag, 1u);

    // The stock resumes at JAL+8: LUI v1,0x1200; ORI v1,v1,0x1000.
    m3WaitSema(ctx, entry, 0x20u, semaphore);
    m3SetWord(*ctx, 3u, 0x12000000u);
    m3SetWord(*ctx, 3u, 0x12001000u);
    const uint64_t csr = ::ga2::load<uint64_t>(0x12001000u);
    const uint32_t bit = static_cast<uint32_t>((csr >> 13u) & 1u);
    const int32_t result = bit ? -1 : 0; // DSLL32 followed by DSRA32 sign-extends bit 31.
    m3SetWord(*ctx, 2u, static_cast<uint32_t>(result));
    const uint64_t savedRa = ::ga2::load<uint64_t>(frame);
    m3Set(*ctx, 31u, savedRa);
    m3SetWord(*ctx, 29u, frame + 0x10u);
    ctx->branch_pc = entry + 0x48u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(savedRa);
    return result;
}

// orig zettai 0x00246480, mugen-1 0x00260080, mugen-2 0x00247f30, eigou-1 0x0026cdc0, eigou-2 0x002610f0; cluster C05083
// Waits, updates the 32-bit item count and 64-bit total, then tail-jumps to SignalSema with the restored caller frame.
void Game_C05083(::ga2::gptr<void> self, uint64_t amount)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_C05083;
    const uint32_t object = self.addr;
    const uint32_t originalSp = m3Low(*ctx, 29u);
    const uint32_t frame = originalSp - 0x20u;
    const uint64_t savedS0 = m3Reg(*ctx, 16u);
    const uint64_t savedS1 = m3Reg(*ctx, 17u);
    const uint64_t savedRa = m3Reg(*ctx, 31u);
    m3SetWord(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, savedS0);
    ::ga2::store<uint64_t>(frame + 8u, savedS1);
    ::ga2::store<uint64_t>(frame + 0x10u, savedRa);
    m3Set(*ctx, 16u, m3Reg(*ctx, 4u)); // daddu s0,a0,zero
    m3Set(*ctx, 17u, amount);          // daddu s1,a1,zero

    const uint64_t semaphore = m3Word(::ga2::load<uint32_t>(object + 0x40u));
    m3WaitSema(ctx, entry, 0x18u, semaphore);

    const uint32_t oldCount = ::ga2::load<uint32_t>(object + 0x14u);
    const uint64_t oldTotal = ::ga2::load<uint64_t>(object + 0x48u);
    const uint32_t newCount = oldCount + static_cast<uint32_t>(amount);
    const uint64_t newTotal = amount + oldTotal;
    m3SetWord(*ctx, 3u, newCount); // addu v1,v1,s1 (32-bit, sign-extended)
    m3Set(*ctx, 2u, newTotal);     // daddu v0,s1,v0 (full 64-bit)
    m3SetWord(*ctx, 4u, static_cast<uint32_t>(semaphore));
    ::ga2::store<uint32_t>(object + 0x14u, newCount);
    ::ga2::store<uint64_t>(object + 0x48u, newTotal);

    m3Set(*ctx, 17u, ::ga2::load<uint64_t>(frame + 8u));
    m3Set(*ctx, 31u, ::ga2::load<uint64_t>(frame + 0x10u));
    m3Set(*ctx, 16u, ::ga2::load<uint64_t>(frame));
    const uint32_t returnPc = m3Low(*ctx, 31u);
    m3SetWord(*ctx, 29u, frame + 0x20u); // J delay slot restores SP before the tail target.
    m3TailSignalSema(ctx, entry, 0x48u, returnPc);
}

// orig zettai 0x0027e530, mugen-1 0x0029a090, mugen-2 0x0027fff0, eigou-1 0x002a6e10, eigou-2 0x0029b110; cluster C06100
// Clears the indexed slot, then appends in place or grows the full buffer through C06103.
void Game_C06100(::ga2::gptr<void> self, uint64_t value)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_C06100;
    const uint32_t originalSp = m3Low(*ctx, 29u);
    const uint32_t frame = originalSp - 0x20u;
    const uint64_t savedRa = m3Reg(*ctx, 31u);
    m3SetWord(*ctx, 29u, frame);
    ::ga2::store<uint32_t>(frame, static_cast<uint32_t>(value)); // sw a1,0(sp)
    m3SetWord(*ctx, 10u, self.addr + 0x20u);                    // t2 = a0 + 0x20
    m3SetWord(*ctx, 12u, frame + 4u);                           // t4 = sp + 4
    ::ga2::store<uint64_t>(frame + 0x10u, savedRa);
    m3Set(*ctx, 6u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(frame + 4u))));
    m3SetWord(*ctx, 8u, ::ga2::load<uint16_t>(frame));          // t0 = lhu 0(sp)
    m3SetWord(*ctx, 2u, ::ga2::load<uint32_t>(self.addr + 0x14u));
    m3SetWord(*ctx, 4u, m3Low(*ctx, 10u));
    m3SetWord(*ctx, 9u, ::ga2::load<uint32_t>(m3Low(*ctx, 10u) + 8u));
    m3SetWord(*ctx, 7u, m3Low(*ctx, 8u) << 2u);
    m3SetWord(*ctx, 3u, ::ga2::load<uint32_t>(m3Low(*ctx, 10u) + 0x0cu));
    m3SetWord(*ctx, 2u, m3Low(*ctx, 2u) + m3Low(*ctx, 7u));
    ::ga2::store<uint32_t>(frame + 4u, m3Low(*ctx, 8u));
    m3SetWord(*ctx, 11u, m3Low(*ctx, 9u) + 4u);                // t3 = end + 4
    m3SetWord(*ctx, 5u, m3Low(*ctx, 9u));                     // a1 = end

    const bool full = m3Reg(*ctx, 9u) == m3Reg(*ctx, 3u);
    ::ga2::store<uint32_t>(m3Low(*ctx, 2u), 0u);              // beq delay slot on both paths
    if (full)
    {
        // C06103 receives (self+0x20, old end, &stack index). It owns the
        // resize/allocate/move/release sequence; enter it as the generated
        // JAL does and preserve the resumed continuation after its return.
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
        m3SetWord(*ctx, 31u, entry + 0x68u);
        ctx->branch_pc = entry + 0x60u;
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_C06103;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        C06103(::ga2::gptr<void>(m3Low(*ctx, 4u)), ::ga2::gptr<void>(m3Low(*ctx, 5u)),
               ::ga2::gptr<const uint32_t>(m3Low(*ctx, 6u)));
        ctx = ::ga2::g_env.ctx;
        if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx->pc = entry + 0x68u; // JAL+8: restore RA only after C06103 returns.
    }
    else if (m3Reg(*ctx, 9u) == 0u)
    {
        ::ga2::store<uint32_t>(m3Low(*ctx, 10u) + 8u, m3Low(*ctx, 11u)); // beql delay slot
    }
    else
    {
        const uint32_t item = ::ga2::load<uint32_t>(frame + 4u);
        m3SetWord(*ctx, 2u, item); // LW v0,0(t4) before appending the index.
        ::ga2::store<uint32_t>(m3Low(*ctx, 9u), item);
        ::ga2::store<uint32_t>(m3Low(*ctx, 10u) + 8u, m3Low(*ctx, 11u)); // branch delay slot
    }

    m3Set(*ctx, 31u, ::ga2::load<uint64_t>(frame + 0x10u));
    const uint64_t returnRa = m3Reg(*ctx, 31u);
    m3SetWord(*ctx, 29u, frame + 0x20u); // JR delay slot
    ctx->branch_pc = entry + 0x6cu;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(returnRa);
}

// orig zettai 0x002741f0, mugen-1 0x0028fdf0, mugen-2 0x00275cb0, eigou-1 0x0029cb70, eigou-2 0x00290e70; cluster C05890
// SDK symbol match _sceFsSemInit: creates the SceStdioFioSema only when its disc-specific global remains -1.
void SceFsSemInit_C05890()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSegment = 0x002d0000u;
    constexpr uint32_t kGlobal = 0x002d25c4u;
    constexpr uint32_t kLabel = 0x004e5b08u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSegment = 0x002f0000u;
    constexpr uint32_t kGlobal = 0x002eebc4u;
    constexpr uint32_t kLabel = 0x005036d8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSegment = 0x002d0000u;
    constexpr uint32_t kGlobal = 0x002d40c4u;
    constexpr uint32_t kLabel = 0x004e77a8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSegment = 0x00300000u;
    constexpr uint32_t kGlobal = 0x002fccc4u;
    constexpr uint32_t kLabel = 0x00511f48u;
#else
    constexpr uint32_t kSegment = 0x002f0000u;
    constexpr uint32_t kGlobal = 0x002efc84u;
    constexpr uint32_t kLabel = 0x00504b68u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_SceFsSemInit_C05890;
    const uint32_t originalSp = m3Low(*ctx, 29u);
    const uint32_t frame = originalSp - 0x40u;
    const uint64_t savedS0 = m3Reg(*ctx, 16u);
    const uint64_t savedRa = m3Reg(*ctx, 31u);
    m3SetWord(*ctx, 29u, frame);
    m3SetWord(*ctx, 3u, 0xffffffffu);
    ::ga2::store<uint64_t>(frame + 0x20u, savedS0);
    m3SetWord(*ctx, 16u, kSegment);
    ::ga2::store<uint64_t>(frame + 0x30u, savedRa);
    const uint32_t current = ::ga2::load<uint32_t>(kGlobal);
    m3SetWord(*ctx, 2u, current); // lw v0, global
    const bool create = current == 0xffffffffu;
    ctx->branch_pc = entry + 0x18u;

    if (create)
    {
        // Descriptor words are prepared before CreateSema. JAL+4 stores the
        // second init count; JAL+8 begins the global write after return.
        m3SetWord(*ctx, 2u, kLabel);
        m3SetWord(*ctx, 3u, 1u);
        ::ga2::store<uint32_t>(frame + 4u, 1u);
        m3SetWord(*ctx, 2u, kLabel);
        ::ga2::store<uint32_t>(frame + 0x14u, kLabel);
        m3SetWord(*ctx, 4u, frame);
        ::ga2::store<uint32_t>(frame + 8u, 1u); // sw v1,8(sp), the JAL delay slot
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
        m3DispatchJal(ctx, entry, 0x38u, kAddr_CreateSema);
        const int32_t id = CreateSema(m3Reg(*ctx, 4u));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + 0x40u;
        if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + 0x40u;
        m3SetWord(*ctx, 2u, static_cast<uint32_t>(id));
        ::ga2::store<uint32_t>(kGlobal, static_cast<uint32_t>(id));
        // The callee syscall leaves v1=0x40 and a0 pointing at the descriptor.
    }

    m3Set(*ctx, 31u, ::ga2::load<uint64_t>(frame + 0x30u));
    m3Set(*ctx, 16u, ::ga2::load<uint64_t>(frame + 0x20u));
    const uint64_t returnRa = m3Reg(*ctx, 31u);
    m3SetWord(*ctx, 29u, frame + 0x40u);
    ctx->branch_pc = entry + 0x4cu;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(returnRa);
}

GA2_END_DISC_NS
