#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t low(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
    }
    uint32_t addr(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint32_t>(low(ctx, r));
    }
    void put(R5900Context &ctx, unsigned r, uint64_t x)
    {
        ::ga2::abi::setScalarReg(ctx.r[r], x);
    }
    void word(R5900Context &ctx, unsigned r, uint32_t x)
    {
        put(ctx, r, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))));
    }
    void returnAt(R5900Context &ctx, uint32_t entry, uint32_t jrOffset, uint32_t newSp)
    {
        word(ctx, 29u, newSp);
        ctx.branch_pc = entry + jrOffset;
        ctx.in_delay_slot = false;
        ctx.pc = addr(ctx, 31u);
    }

    template<class Fn>
    void dispatchCall(uint32_t entry, uint32_t site, uint32_t resume, uint32_t target, Fn &&fn)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto *runtime = ::ga2::g_env.runtime;
        if (!ctx || ctx->pc != entry || !runtime)
        {
            fn();
            return;
        }
        auto &scheduler = runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        word(*ctx, 31u, entry + resume);
        ctx->pc = target;
        ctx->branch_pc = entry + site;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        fn();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + resume;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    template<class Fn>
    void dispatchTail(uint32_t entry, uint32_t site, uint32_t target, Fn &&fn)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto *runtime = ::ga2::g_env.runtime;
        if (!ctx || ctx->pc != entry || !runtime)
        {
            fn();
            return;
        }
        auto &scheduler = runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ctx->pc = target;
        ctx->branch_pc = entry + site;
        ctx->in_delay_slot = false;
        fn();
        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    uint32_t rngNextGuest(uint32_t callerFrame, uint32_t callerLink)
    {
        auto *ctx = ::ga2::g_env.ctx;
        constexpr uint32_t wrapper = kAddr_Axl_NextRandomFromGlobalState;
        constexpr uint32_t rng = kAddr_Rng_Next;
        const uint32_t state = kData_RngState_7fd890;
        const uint32_t wrapperFrame = callerFrame - 0x10u;

        // C04817's 16-byte frame and tail J into Rng_Next; J carries no dispatch charge.
        word(*ctx, 29u, wrapperFrame);
        word(*ctx, 4u, state);
        ::ga2::store<uint64_t>(wrapperFrame, callerLink);
        put(*ctx, 31u, ::ga2::load<uint64_t>(wrapperFrame));
        word(*ctx, 29u, callerFrame);
        ctx->pc = rng;
        ctx->branch_pc = wrapper + 0x14u;
        ctx->in_delay_slot = false;

        // Rng_Next: increment the index and execute the taken refill loops with a 32-cycle
        // checkpoint on each backedge. Reload the loop cursor and countdown from the live
        // guest context after every spin, as the dispatcher resumes at that loop header.
        const uint32_t nextIndex = static_cast<uint32_t>(::ga2::load<int32_t>(state)) + 1u;
        word(*ctx, 2u, nextIndex);
        const bool refill = !(static_cast<int64_t>(static_cast<int32_t>(nextIndex)) < 521);
        put(*ctx, 3u, refill ? 0u : 1u); // slti $v1,$v0,521
        ctx->branch_pc = rng + 0x0cu;
        ::ga2::store<uint32_t>(state, nextIndex); // bnez delay slot
        ctx->pc = refill ? rng + 0x10u : rng + 0x70u;
        ctx->in_delay_slot = false;

        if (refill)
        {
            word(*ctx, 7u, state + 4u);
            word(*ctx, 6u, 0x1fu);
            word(*ctx, 5u, state + 4u);
            for (;;)
            {
                const uint32_t cursor = addr(*ctx, 5u);
                word(*ctx, 3u, static_cast<uint32_t>(::ga2::load<int32_t>(cursor)));
                word(*ctx, 6u, addr(*ctx, 6u) - 1u);
                word(*ctx, 2u, static_cast<uint32_t>(::ga2::load<int32_t>(cursor + 0x7a4u)));
                word(*ctx, 3u, static_cast<uint32_t>(low(*ctx, 3u) ^ low(*ctx, 2u)));
                ::ga2::store<uint32_t>(cursor, addr(*ctx, 3u));
                ctx->branch_pc = rng + 0x34u;
                word(*ctx, 5u, cursor + 4u); // bgez delay slot
                if (static_cast<int64_t>(low(*ctx, 6u)) < 0)
                    break;
                ctx->pc = rng + 0x20u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
            }

            word(*ctx, 5u, addr(*ctx, 7u) + 0x80u);
            word(*ctx, 6u, 0x1e8u);
            ctx->pc = rng + 0x48u;
            for (;;)
            {
                const uint32_t cursor = addr(*ctx, 5u);
                word(*ctx, 3u, static_cast<uint32_t>(::ga2::load<int32_t>(cursor)));
                word(*ctx, 6u, addr(*ctx, 6u) - 1u);
                word(*ctx, 2u, static_cast<uint32_t>(::ga2::load<int32_t>(cursor - 0x80u)));
                word(*ctx, 3u, static_cast<uint32_t>(low(*ctx, 3u) ^ low(*ctx, 2u)));
                ::ga2::store<uint32_t>(cursor, addr(*ctx, 3u));
                ctx->branch_pc = rng + 0x5cu;
                word(*ctx, 5u, cursor + 4u); // bgez delay slot
                if (static_cast<int64_t>(low(*ctx, 6u)) < 0)
                    break;
                ctx->pc = rng + 0x48u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
            }

            // The unconditional branch's delay store resets the index before the final load.
            ctx->branch_pc = rng + 0x64u;
            ::ga2::store<uint32_t>(state, 0u);
            ctx->pc = rng + 0x74u;
            ctx->in_delay_slot = false;
        }
        else
        {
            word(*ctx, 7u, state + 4u);
        }

        if (!refill)
            word(*ctx, 7u, state + 4u); // addiu $a3,$a0,4 at the no-refill branch target
        word(*ctx, 3u, static_cast<uint32_t>(::ga2::load<int32_t>(state)));
        word(*ctx, 3u, addr(*ctx, 3u) << 2u);
        word(*ctx, 3u, addr(*ctx, 7u) + addr(*ctx, 3u));
        word(*ctx, 2u, static_cast<uint32_t>(::ga2::load<int32_t>(addr(*ctx, 3u))));
        const uint32_t result = addr(*ctx, 2u) >> 1u; // Rng_Next's JR delay slot
        word(*ctx, 2u, result);
        ctx->branch_pc = rng + 0x84u;
        ctx->in_delay_slot = false;
        ctx->pc = addr(*ctx, 31u);
        return result;
    }

}

// orig zettai 0x0028b4c8, mugen-1 0x002a7758, mugen-2 0x0028cfd8, eigou-1 0x002b5608, eigou-2 0x002a87d8; cluster C06389
// Mask the three byte arguments, load the nested object pointer, then call the packed-word setter.
void Game_C06389(::ga2::gptr<void> self, uint32_t value, uint32_t a, uint32_t b, uint32_t c)
{
    constexpr uint32_t entry = kAddr_Game_C06389;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, 31u));
    word(*ctx, 6u, a & 0xffu);
    word(*ctx, 7u, b & 0xffu);
    word(*ctx, 8u, c & 0xffu);
    word(*ctx, 4u, static_cast<uint32_t>(::ga2::load<int32_t>(self.addr + 4u))); // JAL delay lw
    dispatchCall(entry, 0x14u, 0x1cu, kAddr_Common_SetWordECAndPackedF0, [] {
        Common_SetWordECAndPackedF0(::ga2::gptr<void>(addr(*::ga2::g_env.ctx, 4u)),
                                    static_cast<uint32_t>(low(*::ga2::g_env.ctx, 5u)),
                                    static_cast<uint32_t>(low(*::ga2::g_env.ctx, 6u)),
                                    static_cast<uint32_t>(low(*::ga2::g_env.ctx, 7u)),
                                    static_cast<uint32_t>(low(*::ga2::g_env.ctx, 8u)));
    });
    ctx = ::ga2::g_env.ctx;
    const uint32_t a2 = ((a & 0xffu) << 16u) + ((b & 0xffu) << 8u) + (c & 0xffu);
    word(*ctx, 6u, a2);
    word(*ctx, 7u, (b & 0xffu) << 8u);
    word(*ctx, 8u, c & 0xffu);
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    returnAt(*ctx, entry, 0x20u, frame + 0x10u);
}

// orig zettai 0x00159968, mugen-2 0x0015b408; cluster C06785
// Initialize the eight save bytes and clear the following byte after the nested initializer returns.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void Game_C06785(::ga2::gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_C06785;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, 16u));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, 31u));
    put(*ctx, 16u, low(*ctx, 4u)); // JAL delay slot
    dispatchCall(entry, 0x0cu, 0x18u, kAddr_Game_InitializeSceneSaveBytes_C06786,
                 [&] { Game_InitializeSceneSaveBytes_C06786(self); });
    ctx = ::ga2::g_env.ctx;
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
    ::ga2::store<uint8_t>(addr(*ctx, 16u) + 8u, 0u);
    put(*ctx, 16u, ::ga2::load<uint64_t>(frame));
    returnAt(*ctx, entry, 0x20u, frame + 0x10u);
}
#endif

// orig zettai 0x002018a8, mugen-2 0x00203350; cluster C07230
// Construct the embedded FixString30 and clear the three following words in stock order.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void Game_C07230(::ga2::gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_C07230;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x20u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, 16u));
    // Direct callers pass the new list in self while a0 can still hold the allocator's argument.
    word(*ctx, 16u, self.addr);
    put(*ctx, 4u, addr(*ctx, 16u) + 0x30u);
    ::ga2::store<uint64_t>(frame + 0x18u, low(*ctx, 31u));
    put(*ctx, 16u, addr(*ctx, 16u) + 0x58u); // JAL delay slot
    dispatchCall(entry, 0x14u, 0x1cu, kAddr_Common_FixString30_Init,
                 [&] { Common_FixString30_Init(::ga2::gptr<void>(addr(*::ga2::g_env.ctx, 4u))); });
    ctx = ::ga2::g_env.ctx;
    put(*ctx, 2u, kData_VtblFixString30); // live v0 from Common_FixString30_Init
    ::ga2::store<uint32_t>(addr(*ctx, 16u) + 0x0cu, 0u);
    ::ga2::store<uint32_t>(addr(*ctx, 16u) + 4u, 0u);
    ::ga2::store<uint32_t>(addr(*ctx, 16u) + 8u, 0u);
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame + 0x18u));
    put(*ctx, 16u, ::ga2::load<uint64_t>(frame + 0x10u));
    returnAt(*ctx, entry, 0x30u, frame + 0x20u);
}
#endif

// orig zettai 0x0023c7e8, mugen-1 0x00256268, mugen-2 0x0023e298, eigou-1 0x00262f68, eigou-2 0x002572d8; cluster C04898
// If the embedded pointer is nonzero, tail-call the native signed-displacement halfword getter.
uint32_t Axl_C04898(::ga2::gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Axl_C04898;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    put(*ctx, 2u, 0u);
    ::ga2::store<uint64_t>(frame, low(*ctx, 31u));
    const uint32_t nested = static_cast<uint32_t>(::ga2::load<int32_t>(self.addr + 0x1cu));
    word(*ctx, 3u, nested);
    put(*ctx, 4u, low(*ctx, 3u)); // beqz delay slot runs on both arms
    if (nested != 0u)
    {
        put(*ctx, 31u, ::ga2::load<uint64_t>(frame));
        word(*ctx, 29u, frame + 0x10u); // j delay slot
        // Nested native calls receive the leaf result directly, without a guest v0 write.
        uint32_t frames = 0;
        dispatchTail(entry, 0x1cu, kAddr_Unknown_C04901,
                     [&] { frames = Unknown_C04901(::ga2::gptr<void>(addr(*::ga2::g_env.ctx, 4u))); });
        return frames;
    }
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    ctx->pc = entry + 0x28u;
    ctx->in_delay_slot = false;
    returnAt(*ctx, entry, 0x2cu, frame + 0x10u);
    return 0u;
}

// orig zettai 0x001c8218, mugen-1 0x001cc8c0, mugen-2 0x001c9cb8, eigou-1 0x001d3f40, eigou-2 0x001cd458; cluster C03052
// Return the signed global random word scaled by the stock 0x4effffff float denominator.
float Game_C03052()
{
    constexpr uint32_t entry = kAddr_Game_C03052;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, 31u));
    uint32_t random = 0;
    dispatchCall(entry, 8u, 0x10u, kAddr_Axl_NextRandomFromGlobalState,
                 [&] { random = rngNextGuest(frame, entry + 0x10u); });
    ctx = ::ga2::g_env.ctx;
    const float signedRandom = static_cast<float>(static_cast<int32_t>(random));
    const float denominator = ::ga2::floatFromBits(0x4effffffu);
    word(*ctx, 1u, 0x4effffffu);
    ctx->f[0] = ::ga2::fdivS(signedRandom, denominator);
    ctx->f[1] = denominator;
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    returnAt(*ctx, entry, 0x34u, frame + 0x10u);
    return ctx->f[0];
}
GA2_END_DISC_NS
