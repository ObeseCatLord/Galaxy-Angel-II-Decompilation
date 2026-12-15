#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t callReg(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    void callSet(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    uint64_t callSign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    template <auto BitGetter>
    uint32_t getChildBit(uint32_t entry, uint32_t callee, uint32_t calleeReturn, gptr<void> self)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
        {
            const uint32_t child = field<uint32_t>(self, 0x10u);
            return child == 0u ? 0u : BitGetter(gptr<void>(child));
        }

        const uint64_t entryRa = callReg(31u);
        const uint32_t frameSp = static_cast<uint32_t>(callReg(29u)) - 0x10u;
        callSet(29u, callSign32(frameSp)); // addiu sp,sp,-0x10
        ::ga2::store<uint64_t>(frameSp, entryRa); // sd ra,0(sp)

        // lw v0,0x10(a0) sign-extends; beqz's delay instruction copies v0 into a0.
        const uint32_t child = field<uint32_t>(self, 0x10u);
        callSet(2u, callSign32(child));
        callSet(4u, callSign32(child));
        if (child == 0u)
        {
            // Taken beqz reaches the local epilogue; its JR delay slot restores sp.
            callSet(31u, ::ga2::load<uint64_t>(frameSp));
            callSet(2u, 0u); // daddu v0,zero,zero
            callSet(29u, callSign32(frameSp + 0x10u));
            ctx->branch_pc = entry + 0x28u;
            ctx->in_delay_slot = false;
            ctx->pc = static_cast<uint32_t>(entryRa);
            return 0u;
        }

        // The nonzero path restores RA before tail-jumping; addiu sp,+0x10 is J's delay slot.
        callSet(31u, ::ga2::load<uint64_t>(frameSp));
        callSet(29u, callSign32(frameSp + 0x10u));
        ctx->branch_pc = entry + 0x18u;
        ctx->in_delay_slot = false;
        ctx->pc = callee;
        // The generated J falls through to a direct native C++ call: unlike JAL dispatches,
        // this edge has no scheduler checkpoint or explicit cycle charge.

        // The target only reads a0 and writes v0; preserve the direct-call live register state.
        ctx = ::ga2::g_env.ctx;
        const uint32_t liveChild = static_cast<uint32_t>(callReg(4u));
        const uint64_t liveRa = callReg(31u);
        const uint32_t result = BitGetter(gptr<void>(liveChild));
        callSet(2u, result); // final ANDI zero-extends its one-bit result
        ctx->branch_pc = calleeReturn;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(liveRa);
        return result;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001f0490, eigou-1 0x001fa620, eigou-2 0x001f1070; cluster C03439
// Return bit 1 of the word at +0 of the child pointer stored at self+0x10; null child returns zero.
uint32_t Game_GetBit1OfChildAt10_C03439(gptr<void> self)
{
    return getChildBit<Game_GetBit1OfWord0>(kAddr_Game_GetBit1OfChildAt10_C03439,
#if GA2_DISC_IS(MUGEN_1)
        kAddr_Game_GetBit1OfWord0, kAddr_Game_GetBit1OfWord0 + 8u,
#elif GA2_DISC_IS(EIGOU_1)
        kAddr_Game_GetBit1OfWord0, kAddr_Game_GetBit1OfWord0 + 8u,
#else
        kAddr_Game_GetBit1OfWord0, kAddr_Game_GetBit1OfWord0 + 8u,
#endif
        self);
}

// orig mugen-1 0x001f04e8, eigou-1 0x001fa678, eigou-2 0x001f10c8; cluster C03441
// Return bit 4 of the word at +0 of the child pointer stored at self+0x10; null child returns zero.
uint32_t Game_GetBit4OfChildAt10_C03441(gptr<void> self)
{
    return getChildBit<Game_GetBit4OfWord0>(kAddr_Game_GetBit4OfChildAt10_C03441,
        kAddr_Game_GetBit4OfWord0, kAddr_Game_GetBit4OfWord0 + 8u, self);
}

// orig mugen-1 0x001f0540, eigou-1 0x001fa6d0, eigou-2 0x001f1120; cluster C03443
// Return bit 2 of the word at +0 of the child pointer stored at self+0x10; null child returns zero.
uint32_t Game_GetBit2OfChildAt10_C03443(gptr<void> self)
{
    return getChildBit<Game_GetBit2>(kAddr_Game_GetBit2OfChildAt10_C03443,
        kAddr_Game_GetBit2, kAddr_Game_GetBit2 + 8u, self);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001fa728; cluster C03445
// Return bit 5 of the word at +0 of the child pointer stored at self+0x10; null child returns zero.
uint32_t Game_GetBit5OfChildAt10_C03445(gptr<void> self)
{
    return getChildBit<Game_GetBit5OfWord0>(kAddr_Game_GetBit5OfChildAt10_C03445,
        kAddr_Game_GetBit5OfWord0, kAddr_Game_GetBit5OfWord0 + 8u, self);
}
#endif

GA2_END_DISC_NS
