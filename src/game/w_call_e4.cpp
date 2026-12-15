#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg64(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t reg32(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(reg64(ctx, index));
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setReg(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], value);
    }

    template <typename Prepare, typename Delay, typename Invoke>
    void runDirectCallWrapper(uint32_t entry, uint32_t jalOffset, uint32_t jrOffset,
                              uint32_t target, Prepare &&prepare, Delay &&delay, Invoke &&invoke)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
        {
            invoke(nullptr);
            return;
        }

        const uint32_t entrySp = reg32(*ctx, 29);
        const uint64_t entryRa = reg64(*ctx, 31);
        const uint32_t frameSp = entrySp - 0x10u;
        setReg(*ctx, 29, sign32(frameSp)); // ADDIU sp,sp,-0x10 sign-extends.
        ::ga2::store<uint64_t>(frameSp, entryRa);

        prepare(*ctx);
        const uint32_t jalPc = entry + jalOffset;
        const uint32_t continuation = jalPc + 8u;
        ctx->pc = jalPc;
        setReg(*ctx, 31, continuation); // JAL link is a 32-bit register write.
        ctx->pc = jalPc + 4u;
        ctx->branch_pc = jalPc;
        ctx->in_delay_slot = true;
        delay(*ctx);
        ctx->in_delay_slot = false;
        ctx->pc = target;

        // The original JAL dispatch charge is a checkpoint.  The called native sees
        // the resumed context and the argument registers established above.
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        invoke(ctx);

        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }

        // Reacquire after a virtual dispatcher pass before applying the parent return.
        ctx = ::ga2::g_env.ctx;
        ctx->pc = continuation;
        ctx->in_delay_slot = false;
        const uint32_t liveSp = reg32(*ctx, 29);
        const uint64_t restoredRa = ::ga2::load<uint64_t>(liveSp);
        setReg(*ctx, 31, restoredRa); // LD ra,0(sp).
        const uint32_t returnPc = static_cast<uint32_t>(restoredRa);
        setReg(*ctx, 29, sign32(liveSp + 0x10u)); // JR delay-slot ADDIU.
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = returnPc;
    }

    uint64_t signedResult(uint32_t value)
    {
        return sign32(value);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x15b470, mugen-2 0x157d00, eigou-1 0x15d468, eigou-2 0x15bea0; cluster C01452
// Calls the event-word leaf with (1, 0xffff), preserving its v0 result through the parent return.
void Game_ResetStaticBlendEvent_C01452()
{
    runDirectCallWrapper(kAddr_Game_ResetStaticBlendEvent_C01452, 0x0cu, 0x18u,
                         kAddr_Game_ClearEventWord_C01439,
                         [](R5900Context &ctx) { setReg(ctx, 4, 1u); },
                         [](R5900Context &ctx) { setReg(ctx, 5, 0xffffu); },
                         [](R5900Context *ctx)
                         {
                             const uint32_t result = Game_ClearEventWord_C01439(
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 4)) : 1,
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 5)) : 0xffff);
                             if (ctx) setReg(*ctx, 2, signedResult(result));
                         });
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1bda90, eigou-1 0x1c35b8, eigou-2 0x1be628; cluster C02780
// Calls the event-word leaf with (1, 0xffff), preserving its v0 result through the parent return.
void Game_ResetEventWord_C02780()
{
    runDirectCallWrapper(kAddr_Game_ResetEventWord_C02780, 0x0cu, 0x18u,
                         kAddr_Game_ClearEventWord_C02777,
                         [](R5900Context &ctx) { setReg(ctx, 4, 1u); },
                         [](R5900Context &ctx) { setReg(ctx, 5, 0xffffu); },
                         [](R5900Context *ctx)
                         {
                             const uint32_t result = Game_ClearEventWord_C02777(
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 4)) : 1,
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 5)) : 0xffff);
                             if (ctx) setReg(*ctx, 2, signedResult(result));
                         });
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d0760, eigou-1 0x1d7ea8, eigou-2 0x1d12f8; cluster C03076
// Calls the two-word event leaf and reproduces its final a0/v1 values as well as v0.
void Game_ResetEventWords_C03076()
{
    runDirectCallWrapper(kAddr_Game_ResetEventWords_C03076, 0x0cu, 0x18u,
                         kAddr_Game_ClearEventWords_C03074,
                         [](R5900Context &ctx) { setReg(ctx, 4, 1u); },
                         [](R5900Context &ctx) { setReg(ctx, 5, 0xffffu); },
                         [](R5900Context *ctx)
                         {
                             const uint32_t result = Game_ClearEventWords_C03074(
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 4)) : 1,
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 5)) : 0xffff);
                             if (ctx)
                             {
                                 setReg(*ctx, 2, signedResult(result));
                                 // The stock leaf ends with LUI a0,0x51; daddu v1,zero,zero.
                                 setReg(*ctx, 4, sign32(0x00510000u));
                                 setReg(*ctx, 3, 0u);
                             }
                         });
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x185d58, mugen-1 0x192ac0, mugen-2 0x1877f8, eigou-2 0x193620; cluster C06927
// Calls the event-word leaf with (1, 0xffff), preserving its v0 result through the parent return.
void Game_ResetEventWord_C06927()
{
    runDirectCallWrapper(kAddr_Game_ResetEventWord_C06927, 0x0cu, 0x18u,
                         kAddr_Game_ClearEventWord_C06918,
                         [](R5900Context &ctx) { setReg(ctx, 4, 1u); },
                         [](R5900Context &ctx) { setReg(ctx, 5, 0xffffu); },
                         [](R5900Context *ctx)
                         {
                             const uint32_t result = Game_ClearEventWord_C06918(
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 4)) : 1,
                                 ctx ? std::bit_cast<int64_t>(reg64(*ctx, 5)) : 0xffff);
                             if (ctx) setReg(*ctx, 2, signedResult(result));
                         });
}
#endif

// orig zettai 0x289d20, mugen-1 0x2a5f90, mugen-2 0x28b830, eigou-1 0x2b3d30, eigou-2 0x2a7010; cluster C06352
// Loads the child pointer in the JAL delay slot and forwards the live f12 value to C02281.
void Game_SetFloat90StartFromChild_C06352(::ga2::gptr<void> self, float value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t childOffset = 0x80cu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t childOffset = 0xcc4u;
#else
    constexpr uint32_t childOffset = 0xeb0u;
#endif
    runDirectCallWrapper(kAddr_Game_SetFloat90StartFromChild_C06352, 0x08u, 0x14u,
                         kAddr_Game_SetFloat90Start_C02281,
                         [](R5900Context &) {},
                         [self](R5900Context &ctx)
                         {
                             const uint32_t parent = reg32(ctx, 4);
                             setReg(ctx, 4, sign32(::ga2::load<uint32_t>(parent + childOffset)));
                         },
                         [self, value](R5900Context *ctx)
                         {
                             const uint32_t child = ctx ? reg32(*ctx, 4)
                                                        : ::ga2::load<uint32_t>(self.addr + childOffset);
                             const float liveValue = ctx ? ctx->f[12] : value;
                             Game_SetFloat90Start_C02281(::ga2::gptr<void>(child), liveValue);
                         });
}

// orig zettai 0x28b488, mugen-1 0x2a7718, mugen-2 0x28cf98, eigou-1 0x2b55c8, eigou-2 0x2a8798; cluster C06387
// Loads the child pointer in the JAL delay slot and preserves C00408's v0 result.
void Game_StoreChildReturn_C06387(::ga2::gptr<void> self)
{
    runDirectCallWrapper(kAddr_Game_StoreChildReturn_C06387, 0x08u, 0x14u,
                         kAddr_Common_StoreReturnValue_C00408,
                         [](R5900Context &) {},
                         [](R5900Context &ctx)
                         {
                             const uint32_t parent = reg32(ctx, 4);
                             setReg(ctx, 4, sign32(::ga2::load<uint32_t>(parent + 4u)));
                         },
                         [self](R5900Context *ctx)
                         {
                             const uint32_t child = ctx ? reg32(*ctx, 4)
                                                        : ::ga2::load<uint32_t>(self.addr + 4u);
                             const int32_t result = Common_StoreReturnValue_C00408(::ga2::gptr<void>(child));
                             if (ctx) setReg(*ctx, 2, sign32(static_cast<uint32_t>(result)));
                         });
}

// orig zettai 0x28b4a8, mugen-1 0x2a7738, mugen-2 0x28cfb8, eigou-1 0x2b55e8, eigou-2 0x2a87b8; cluster C06388
// Loads the child pointer in the JAL delay slot and leaves the incoming v0 unchanged.
void Game_ClearChildWord_C06388(::ga2::gptr<void> self)
{
    runDirectCallWrapper(kAddr_Game_ClearChildWord_C06388, 0x08u, 0x14u,
                         kAddr_Common_ClearWord_C00409,
                         [](R5900Context &) {},
                         [](R5900Context &ctx)
                         {
                             const uint32_t parent = reg32(ctx, 4);
                             setReg(ctx, 4, sign32(::ga2::load<uint32_t>(parent + 4u)));
                         },
                         [self](R5900Context *ctx)
                         {
                             const uint32_t child = ctx ? reg32(*ctx, 4)
                                                        : ::ga2::load<uint32_t>(self.addr + 4u);
                             Common_ClearWord_C00409(::ga2::gptr<void>(child));
                         });
}

GA2_END_DISC_NS
