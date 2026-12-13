#include "ga2gen.h"

GA2_BEGIN_DISC_NS
namespace
{
    inline uint64_t reg64(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    inline void setReg(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    inline uint32_t guestSp()
    {
        return static_cast<uint32_t>(reg64(29));
    }

    void checkpointBeforeCall(uint32_t target, uint32_t continuation)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = target;
        ctx->branch_pc = continuation - 8u;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
    }

    void returnFromSelectedWord(uint32_t continuation)
    {
        // The selector branches out of its block to a separate JR after the store.
        // Publish the LUI result and the branch site before that dispatcher pass.
        constexpr uint32_t wordBases[]{0x00800000u, 0x00510000u, 0x00800000u, 0x00520000u, 0x00510000u};
        const uint32_t selector = static_cast<uint32_t>(reg64(4));
        setReg(2, wordBases[GA2_DISC]);
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = kAddr_Axl_CopySelectedWord_C04624 + 0x30u + selector * 16u;
        ctx->pc = kAddr_Axl_CopySelectedWord_C04624 + 0x120u;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        // JR delay slot sets the result before the caller is dispatched again.
        setReg(2, 1u);
        ::ga2::g_env.ctx->pc = continuation;
        ::ga2::g_env.ctx->branch_pc = kAddr_Axl_CopySelectedWord_C04624 + 0x120u;
        ::ga2::g_env.ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
    }
}

// orig zettai 0x00241e18, mugen-1 0x0025ba18, mugen-2 0x002438c8, eigou-1 0x00268718, eigou-2 0x0025ca88; cluster C04989
// Four selected words drive the flag update; the optional second store follows the unconditional output store and wins on alias.
int32_t Axl_FrontierFlag_C04989(uint64_t output, uint64_t flags, uint64_t optional)
{
    auto *const entryCtx = ::ga2::g_env.ctx;
    const bool directEntry = entryCtx && entryCtx->pc == kAddr_Axl_FrontierFlag_C04989;
    ::ga2::GuestFrame frame(0x40u);
    setReg(4, output);
    setReg(5, flags);
    setReg(6, optional);
    // Guest save slots are the state preserved across each possible checkpoint park.
    ::ga2::store<uint64_t>(guestSp() + 0x10u, reg64(16));
    setReg(16, reg64(5)); // s0 = a1
    ::ga2::store<uint64_t>(guestSp() + 0x28u, reg64(19));
    setReg(19, reg64(4)); // s3 = a0, full 64-bit value
    setReg(5, guestSp());
    setReg(4, 6u);
    ::ga2::store<uint64_t>(guestSp() + 0x18u, reg64(17));
    setReg(17, reg64(16)); // s1 = s0
    ::ga2::store<uint64_t>(guestSp() + 0x20u, reg64(18));
    ::ga2::store<uint64_t>(guestSp() + 0x30u, reg64(31));
    setReg(18, reg64(6)); // first JAL delay slot: s2 = a2

    // Each eight-cycle JAL path checks at its target before entering the now-native selected-word leaf.
    const uint32_t selectedWord = kAddr_Axl_CopySelectedWord_C04624;
    uint32_t continuation = kAddr_Axl_FrontierFlag_C04989 + 0x34u;
    setReg(31, continuation);
    checkpointBeforeCall(selectedWord, continuation);
    Axl_CopySelectedWord_C04624(6u, ::ga2::gptr<void>(guestSp()));
    returnFromSelectedWord(continuation);

    setReg(5, guestSp() + 4u);
    setReg(4, 7u); // second JAL delay slot
    continuation = kAddr_Axl_FrontierFlag_C04989 + 0x40u;
    setReg(31, continuation);
    checkpointBeforeCall(selectedWord, continuation);
    Axl_CopySelectedWord_C04624(7u, ::ga2::gptr<void>(guestSp() + 4u));
    returnFromSelectedWord(continuation);

    setReg(4, 8u);
    setReg(5, guestSp() + 8u); // third JAL delay slot
    continuation = kAddr_Axl_FrontierFlag_C04989 + 0x4cu;
    setReg(31, continuation);
    checkpointBeforeCall(selectedWord, continuation);
    Axl_CopySelectedWord_C04624(8u, ::ga2::gptr<void>(guestSp() + 8u));
    returnFromSelectedWord(continuation);

    setReg(4, 11u);
    setReg(5, guestSp() + 12u); // fourth JAL delay slot
    continuation = kAddr_Axl_FrontierFlag_C04989 + 0x58u;
    setReg(31, continuation);
    checkpointBeforeCall(selectedWord, continuation);
    Axl_CopySelectedWord_C04624(11u, ::ga2::gptr<void>(guestSp() + 12u));
    returnFromSelectedWord(continuation);

    // addiu v0,1; andi v1,s1,1; andi t0,s0,0x100; addiu a3,1; branch-delay andi s0,0x800.
    setReg(2, 1u);
    setReg(3, reg64(17) & 1u);
    setReg(8, reg64(16) & 0x100u);
    setReg(7, 1u);
    setReg(16, reg64(16) & 0x800u);

    if (reg64(3) == 0u)
    {
        setReg(3, static_cast<uint64_t>(static_cast<int64_t>(-4)));
        setReg(6, static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(guestSp()))));
        setReg(17, reg64(17) & reg64(3));
        setReg(4, reg64(17) | 2u);
        setReg(5, reg64(17) | 1u);
        setReg(3, reg64(6) ^ reg64(7));
        setReg(17, reg64(4));
        if (reg64(6) != reg64(7) && reg64(3) != 0u)
            setReg(17, reg64(5)); // movn in the bne delay slot
        if (reg64(6) == reg64(7))
        {
            setReg(3, static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(guestSp() + 4u))) ^ reg64(6));
            setReg(4, reg64(17) | 4u);
            if (reg64(3) == 0u)
                setReg(17, reg64(4)); // movz is reached only when word6 == 1
        }
    }

    setReg(4, static_cast<uint64_t>(static_cast<int64_t>(-0x801))); // beqz delay slot always executes
    if (reg64(16) != 0u)
    {
        setReg(3, static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(guestSp() + 8u))));
        setReg(17, reg64(17) & reg64(4));
        setReg(3, reg64(3) ^ 1u);
        setReg(4, reg64(17) | 0x800u);
        if (reg64(3) == 0u)
            setReg(17, reg64(4));
    }
    setReg(4, static_cast<uint64_t>(static_cast<int64_t>(-0x101))); // second beqz delay slot always executes
    if (reg64(8) != 0u)
    {
        setReg(3, static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(guestSp() + 12u))));
        setReg(17, reg64(17) & reg64(4));
        setReg(3, reg64(3) ^ 1u);
        setReg(4, reg64(17) | 0x100u);
        if (reg64(3) == 0u)
            setReg(17, reg64(4));
    }

    // beqz s2's delay-slot sw is unconditional; the following store is later and wins if addresses alias.
    ::ga2::store<uint32_t>(static_cast<uint32_t>(reg64(19)), static_cast<uint32_t>(reg64(17)));
    if (reg64(18) != 0u)
    {
        setReg(3, 1u);
        ::ga2::store<uint32_t>(static_cast<uint32_t>(reg64(18)), static_cast<uint32_t>(reg64(3)));
    }

    // Mirror the original epilogue loads; GuestFrame restores the entry SP after the return value is set.
    setReg(16, ::ga2::load<uint64_t>(guestSp() + 0x10u));
    setReg(17, ::ga2::load<uint64_t>(guestSp() + 0x18u));
    setReg(18, ::ga2::load<uint64_t>(guestSp() + 0x20u));
    setReg(19, ::ga2::load<uint64_t>(guestSp() + 0x28u));
    setReg(31, ::ga2::load<uint64_t>(guestSp() + 0x30u));
    if (directEntry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = kAddr_Axl_FrontierFlag_C04989 + 0x100u;
        ctx->in_delay_slot = false;
    }
    return 1;
}

GA2_END_DISC_NS
