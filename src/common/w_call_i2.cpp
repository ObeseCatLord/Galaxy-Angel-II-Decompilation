#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime_macros.h"

#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t i2word(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    uint64_t i2reg(unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r])); }
    void i2put(unsigned r, uint64_t x)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->r[r] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(x), _mm_srli_si128(ctx->r[r], 8));
    }
    void i2finish(uint64_t epoch)
    {
        auto *runtime = ::ga2::g_env.runtime;
        if (!runtime)
            return;
        auto &scheduler = runtime->eeScheduler();
        auto *ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        (void)::ga2::g_env.ctx;
    }
    uint64_t i2dispatch(uint32_t entry, uint32_t site, uint32_t target, uint32_t returnPc)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint64_t epoch = ::ga2::g_env.runtime ? ::ga2::g_env.runtime->eeScheduler().fiberEpoch() : 0u;
        i2put(31u, returnPc);
        ctx->branch_pc = entry + site;
        ctx->in_delay_slot = false;
        ctx->pc = target;
        ::ga2::abi::spin(8u);
        return epoch;
    }
    void i2tail(uint32_t entry, uint32_t site, uint32_t target)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = entry + site;
        ctx->in_delay_slot = false;
        ctx->pc = target;
    }
    void i2checkpoint(uint32_t pc, uint32_t branch)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto *runtime = ::ga2::g_env.runtime;
        const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
        ctx->pc = pc;
        ctx->branch_pc = branch;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
        if (runtime && runtime->eeScheduler().fiberEpoch() != epoch && !runtime->eeScheduler().fiberVirtualPass(ctx))
        {
            runtime->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    gptr<void> i2listGuest(uint32_t callee)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint64_t returnAddress = i2reg(31u);
        const uint32_t count = ::ga2::load<uint32_t>(static_cast<uint32_t>(i2reg(4u)) + 0x18u);
        i2put(3u, i2word(count));
        i2put(2u, i2reg(5u) < i2reg(3u) ? 1u : 0u);
        if (i2reg(2u) == 0u)
        {
            i2put(2u, 0u); // beqz delay slot; the terminal JR has no delay instruction
            ctx = ::ga2::g_env.ctx;
            ctx->branch_pc = callee + 8u;
            ctx->in_delay_slot = false;
            ctx->pc = static_cast<uint32_t>(returnAddress);
            return gptr<void>(0u);
        }

        const uint32_t list = static_cast<uint32_t>(i2reg(4u));
        const uint32_t sentinel = list + 0x10u;
        i2put(2u, count >> 1u);
        i2put(2u, i2reg(2u) < i2reg(5u) ? 1u : 0u);
        i2put(6u, sentinel); // bnez delay slot, used by both traversal directions

        bool front = i2reg(2u) == 0u;
        bool fellOutAtSentinel = false;
        if (front)
        {
            i2put(4u, i2word(::ga2::load<uint32_t>(sentinel)));
            i2put(3u, 0u); // beq sentinel delay slot
            if (static_cast<uint32_t>(i2reg(4u)) == sentinel)
            {
                i2put(2u, 0u);
                ctx = ::ga2::g_env.ctx;
                ctx->branch_pc = callee + 0x24u;
                ctx->in_delay_slot = false;
                ctx->pc = static_cast<uint32_t>(returnAddress);
                return gptr<void>(0u);
            }
            for (;;)
            {
                i2put(2u, i2reg(4u)); // beq v1,a1 delay slot: daddu v0,a0,zero
                if (i2reg(3u) == i2reg(5u))
                {
                    ctx = ::ga2::g_env.ctx;
                    ctx->branch_pc = callee + 0x30u;
                    ctx->in_delay_slot = false;
                    ctx->pc = static_cast<uint32_t>(returnAddress);
                    return gptr<void>(0u);
                }
                i2put(4u, i2word(::ga2::load<uint32_t>(static_cast<uint32_t>(i2reg(4u)))));
                const bool branch = static_cast<uint32_t>(i2reg(4u)) != sentinel;
                i2put(3u, i2word(static_cast<uint32_t>(i2reg(3u)) + 1u)); // bne delay slot
                if (!branch)
                {
                    fellOutAtSentinel = true;
                    i2put(2u, 0u); // terminal JR path after the BNE falls through
                    break;
                }
                i2checkpoint(callee + 0x30u, callee + 0x4cu);
            }
        }
        else
        {
            i2put(4u, i2word(::ga2::load<uint32_t>(list + 0x14u)));
            i2put(2u, i2word(count - static_cast<uint32_t>(i2reg(5u))));
            i2put(5u, i2word(static_cast<uint32_t>(i2reg(2u)) - 1u));
            i2put(3u, 0u); // beq sentinel delay slot
            if (static_cast<uint32_t>(i2reg(4u)) == sentinel)
            {
                i2put(2u, 0u);
                ctx = ::ga2::g_env.ctx;
                ctx->branch_pc = callee + 0x6cu;
                ctx->in_delay_slot = false;
                ctx->pc = static_cast<uint32_t>(returnAddress);
                return gptr<void>(0u);
            }
            for (;;)
            {
                i2put(2u, i2reg(4u)); // beq v1,a1 delay slot
                if (i2reg(3u) == i2reg(5u))
                {
                    ctx = ::ga2::g_env.ctx;
                    ctx->branch_pc = callee + 0x78u;
                    ctx->in_delay_slot = false;
                    ctx->pc = static_cast<uint32_t>(returnAddress);
                    return gptr<void>(0u);
                }
                i2put(4u, i2word(::ga2::load<uint32_t>(static_cast<uint32_t>(i2reg(4u)) + 4u)));
                const bool branch = static_cast<uint32_t>(i2reg(4u)) != sentinel;
                i2put(3u, i2word(static_cast<uint32_t>(i2reg(3u)) + 1u));
                if (!branch)
                {
                    i2put(2u, 0u); // terminal zero-result block after reverse traversal
                    break;
                }
                i2checkpoint(callee + 0x78u, callee + 0x94u);
            }
        }

        ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = callee + (front ? (fellOutAtSentinel ? 0x54u : 0x24u) : 0x94u);
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(returnAddress);
        return gptr<void>(0u);
    }

    void i2setRateGuest(uint32_t callee, uint32_t returnPc)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->f[0] = 0.0f; // mtc1 zero,f0
        const bool nonpositive = FPU_C_OLE_S(ctx->f[12], ctx->f[0]);
        ctx->fcr31 = nonpositive ? (ctx->fcr31 | 0x800000u) : (ctx->fcr31 & ~0x800000u);
        i2put(2u, 2u); // bc1f delay slot on either arm
        const uint32_t object = static_cast<uint32_t>(i2reg(4u));
        const uint64_t epoch = ::ga2::g_env.runtime ? ::ga2::g_env.runtime->eeScheduler().fiberEpoch() : 0u;
        ::ga2::g_env.ctx->pc = callee + (nonpositive ? 0x14u : 0x28u);
        ::ga2::g_env.ctx->branch_pc = callee + (nonpositive ? 0x14u : 0x28u);
        ::ga2::g_env.ctx->in_delay_slot = false;
        Game_SetRateOrClear1C08(ctx->f[12], gptr<void>(object)); // exactly one set of callee stores
        ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = callee + (nonpositive ? 0x14u : 0x28u);
        ctx->in_delay_slot = false;
        ctx->pc = returnPc;
    }
    void i2return(uint32_t entry, uint32_t jr, uint32_t stackBytes)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t frame = static_cast<uint32_t>(i2reg(29u));
        i2put(29u, i2word(frame + stackBytes));
        ctx->branch_pc = entry + jr;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(i2reg(31u));
    }
}

// orig zettai 0x201990, mugen-1 0x21b078, mugen-2 0x203438, eigou-1 0x227d30, eigou-2 0x21c0e8; cluster C04113
// Saves/restores its frame, then tail-jumps to the default allocator without a call charge.
gptr<void> Game_C04113()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C04113)
        return C00059(0x10u);
    constexpr uint32_t target[]{0x103928u,0x103988u,0x1039b0u,0x103988u,0x103988u};
    constexpr uint32_t site[]{0x10u,0x10u,0x10u,0x10u,0x10u};
    const uint32_t sp = static_cast<uint32_t>(i2reg(29u)) - 0x10u;
    i2put(29u, i2word(sp));
    i2put(4u, 0x10u);
    ::ga2::store<uint64_t>(sp, i2reg(31u));
    i2put(31u, ::ga2::load<uint64_t>(sp));
    i2put(29u, i2word(sp + 0x10u));
    i2tail(kAddr_Game_C04113, site[GA2_DISC], target[GA2_DISC]);
    // A suspended heap call resumes through a separate dispatcher pass.
    auto *runtime = ::ga2::g_env.runtime;
    const auto epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    const auto result = C00059(0x10u);
    i2finish(epoch);
    return result;
}

// orig zettai 0x188170, mugen-1 0x195660, mugen-2 0x189c10, eigou-1 0x19ad10, eigou-2 0x1961c0; cluster C02253
// Initializes the class word and allocates its four-byte child through the default heap.
void Game_C02253(gptr<void> self)
{
    constexpr uint32_t klass[]{0x2d57a0u,0x2f1f78u,0x2d72e8u,0x3001b8u,0x2f3038u};
    constexpr uint32_t target[]{0x103928u,0x103988u,0x1039b0u,0x103988u,0x103988u};
    constexpr uint32_t callSite = 0x1cu;
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C02253)
    {
        field<uint32_t>(self, 0u) = klass[GA2_DISC];
        field<uint32_t>(self, 4u) = C00059(4u).addr;
        return;
    }
    const uint32_t entry = kAddr_Game_C02253;
    const uint32_t frame = static_cast<uint32_t>(i2reg(29u)) - 0x10u;
    i2put(29u, i2word(frame));
    ::ga2::store<uint64_t>(frame, i2reg(16u));
    ::ga2::store<uint64_t>(frame + 8u, i2reg(31u));
    i2put(16u, i2reg(4u));
    i2put(2u, klass[GA2_DISC]);
    field<uint32_t>(self, 0u) = static_cast<uint32_t>(i2reg(2u));
    i2put(4u, 4u);
    const uint64_t epoch = i2dispatch(entry, callSite, target[GA2_DISC], entry + callSite + 8u);
    const uint32_t child = C00059(4u).addr;
    i2finish(epoch);
    i2put(2u, child);
    field<uint32_t>(gptr<void>(static_cast<uint32_t>(i2reg(16u))), 4u) = child;
    i2put(16u, ::ga2::load<uint64_t>(frame));
    i2put(31u, ::ga2::load<uint64_t>(frame + 8u));
    i2return(entry, 0x30u, 0x10u);
}

// orig zettai 0x1dbd40, mugen-1 0x1f43e0, mugen-2 0x1dd7e8, eigou-1 0x1fe718, eigou-2 0x1f4fc0; cluster C03528
// Releases the supplied payload with the disc's heap and source metadata.
void Game_C03528(gptr<void> payload)
{
    constexpr uint32_t heap[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t file[]{0x2e4ec8u,0x302598u,0x2e6b68u,0x310d10u,0x3039c8u};
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C03528)
    {
        (void)C00024(gptr<void>(heap[GA2_DISC]), payload, file[GA2_DISC], 0x235u);
        return;
    }
    const uint32_t entry = kAddr_Game_C03528;
    const uint32_t frame = static_cast<uint32_t>(i2reg(29u)) - 0x10u;
    i2put(29u, i2word(frame));
    const uint64_t livePayload = i2reg(4u);
    i2put(5u, livePayload);
    i2put(4u, heap[GA2_DISC]);
    i2put(6u, file[GA2_DISC]);
    i2put(7u, 0x235u);
    ::ga2::store<uint64_t>(frame, i2reg(31u));
    const uint64_t epoch = i2dispatch(entry, 0x1cu, kAddr_C00024, entry + 0x24u);
    (void)C00024(gptr<void>(heap[GA2_DISC]), payload, file[GA2_DISC], 0x235u);
    i2finish(epoch);
    i2put(31u, ::ga2::load<uint64_t>(frame));
    i2return(entry, 0x28u, 0x10u);
}

// orig zettai 0x1d4098, mugen-1 0x1ec2c8, mugen-2 0x1d5b38, eigou-1 0x1f62b8, eigou-2 0x1ecea8; cluster C03364
// Releases the payload on the set-bit arm with the original tail-jump state.
void Game_C03364(gptr<void> payload, uint64_t selector)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C03364)
    {
        if (selector & 1u)
            (void)C00060(payload);
        return;
    }
    constexpr uint32_t target[]{0x103968u,0x1039c8u,0x1039f0u,0x1039c8u,0x1039c8u};
    constexpr uint32_t callSite = 0x14u;
    const uint32_t entry = kAddr_Game_C03364;
    const uint32_t frame = static_cast<uint32_t>(i2reg(29u)) - 0x10u;
    i2put(29u, i2word(frame));
    ::ga2::store<uint64_t>(frame, i2reg(31u));
    i2put(5u, selector & 1u);
    if ((selector & 1u) == 0u)
    {
        i2put(31u, ::ga2::load<uint64_t>(frame));
        i2return(entry, 0x24u, 0x10u);
        return;
    }
    i2put(4u, static_cast<uint32_t>(i2reg(4u)));
    i2put(31u, ::ga2::load<uint64_t>(frame));
    i2put(29u, i2word(static_cast<uint32_t>(i2reg(29u)) + 0x10u));
    i2tail(entry, callSite, target[GA2_DISC]);
    // A suspended heap call resumes through a separate dispatcher pass.
    auto *runtime = ::ga2::g_env.runtime;
    const auto epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    (void)C00060(payload);
    i2finish(epoch);
}

// orig zettai 0x1e7e60, mugen-1 0x200540, mugen-2 0x1e9908, eigou-1 0x20aee8, eigou-2 0x201140; cluster C03720
// Tests whether the word at +0x30 of the object linked at self+8 is nonzero.
uint32_t Game_C03720(gptr<void> self)
{
    constexpr uint32_t target[]{0x220890u,0x23a2b0u,0x222340u,0x246fb0u,0x23b320u};
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C03720)
        return Common_GetWord30(gptr<void>(field<uint32_t>(self, 8u))) != 0u ? 1u : 0u;
    const uint32_t entry = kAddr_Game_C03720;
    const uint32_t frame = static_cast<uint32_t>(i2reg(29u)) - 0x10u;
    i2put(29u, i2word(frame));
    ::ga2::store<uint64_t>(frame, i2reg(31u));
    // jal delay slot: lw a0,8(a0), sign-extended.
    i2put(4u, i2word(::ga2::load<uint32_t>(static_cast<uint32_t>(i2reg(4u)) + 8u)));
    const uint64_t epoch = i2dispatch(entry, 8u, target[GA2_DISC], entry + 0x10u);
    const uint32_t value = Common_GetWord30(gptr<void>(static_cast<uint32_t>(i2reg(4u))));
    i2put(2u, i2word(value));
    // C04506 is `jr ra; lw v0,0x30(a0)`; its return branch PC is the callee entry.
    auto *live = ::ga2::g_env.ctx;
    live->branch_pc = target[GA2_DISC];
    live->in_delay_slot = false;
    live->pc = entry + 0x10u;
    i2finish(epoch);
    const uint32_t result = i2reg(2u) != 0u ? 1u : 0u;
    i2put(2u, result);
    i2put(31u, ::ga2::load<uint64_t>(frame));
    i2return(entry, 0x18u, 0x10u);
    return result;
}

// orig zettai 0x1fc508, mugen-1 0x215ab8, mugen-2 0x1fdfb0, eigou-1 0x222430, eigou-2 0x216818; cluster C04024
// Tail-jumps to the list walker; its terminal JR preserves the last branch and pointer result.
gptr<void> Game_C04024(gptr<void> self, int64_t index)
{
    constexpr uint32_t target[]{0x2217d8u,0x23b230u,0x223288u,0x247f30u,0x23c2a0u};
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C04024)
    {
        if (index < 0)
            return gptr<void>(0u);
        return Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4u)), static_cast<uint32_t>(index));
    }
    const uint32_t entry = kAddr_Game_C04024;
    const uint32_t frame = static_cast<uint32_t>(i2reg(29u)) - 0x10u;
    i2put(29u, i2word(frame));
    i2put(2u, 0u);
    ::ga2::store<uint64_t>(frame, i2reg(31u)); // sd ra in bltz delay slot
    if (static_cast<int64_t>(i2reg(5u)) < 0)
    {
        i2put(31u, ::ga2::load<uint64_t>(frame));
        i2return(entry, 0x24u, 0x10u);
        return gptr<void>(0u);
    }

    i2put(4u, i2word(::ga2::load<uint32_t>(static_cast<uint32_t>(i2reg(4u)) + 4u)));
    i2put(31u, ::ga2::load<uint64_t>(frame));
    i2put(29u, i2word(frame + 0x10u)); // J delay slot
    i2tail(entry, 0x18u, target[GA2_DISC]);
    (void)i2listGuest(target[GA2_DISC]);
    return gptr<void>(static_cast<uint32_t>(i2reg(2u)));
}

// orig zettai 0x1dd458, mugen-1 0x1f5ae0, mugen-2 0x1def00, eigou-1 0x1fff30, eigou-2 0x1f66c0; cluster C03563
// Selects one of four records and delegates the single memory update to C03275.
void Game_C03563(gptr<void> self, uint64_t index)
{
    constexpr uint32_t callee[]{0x1ce7b8u,0x1e62c0u,0x1d0258u,0x1f0200u,0x1e6ea0u};
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C03563)
    {
        if (index < 4u)
        {
            const uint32_t child = ::ga2::load<uint32_t>(self.addr + static_cast<uint32_t>(index) * 0xa0u + 0x50u);
            Game_SetRateOrClear1C08(ctx ? ctx->f[12] : 0.0f, gptr<void>(child));
        }
        return;
    }
    const uint32_t entry = kAddr_Game_C03563;
    const uint32_t frame = static_cast<uint32_t>(i2reg(29u)) - 0x10u;
    i2put(29u, i2word(frame));
    i2put(2u, i2word(static_cast<uint32_t>(i2reg(5u)) << 2u));
    i2put(3u, i2reg(5u) < 4u ? 1u : 0u); // sltiu compares the full unsigned GPR
    ::ga2::store<uint64_t>(frame, i2reg(31u));
    const bool valid = i2reg(3u) != 0u;
    i2put(2u, i2word(static_cast<uint32_t>(i2reg(2u)) + static_cast<uint32_t>(i2reg(5u)))); // beq delay slot
    if (!valid)
    {
        i2put(31u, ::ga2::load<uint64_t>(frame));
        i2return(entry, 0x2cu, 0x10u);
        return;
    }

    i2put(2u, i2word(static_cast<uint32_t>(i2reg(2u)) << 5u));
    i2put(2u, i2word(static_cast<uint32_t>(i2reg(2u)) + static_cast<uint32_t>(i2reg(4u))));
    i2put(4u, i2word(::ga2::load<uint32_t>(static_cast<uint32_t>(i2reg(2u)) + 0x50u))); // jal delay slot
    const uint64_t epoch = i2dispatch(entry, 0x20u, callee[GA2_DISC], entry + 0x28u);
    i2setRateGuest(callee[GA2_DISC], entry + 0x28u);
    i2finish(epoch);
    i2put(31u, ::ga2::load<uint64_t>(frame));
    i2return(entry, 0x2cu, 0x10u);
}

GA2_END_DISC_NS
