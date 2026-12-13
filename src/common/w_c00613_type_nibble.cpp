#include "ga2gen.h"

#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x001225c8, mugen-1 0x001227e0, mugen-2 0x00122648, eigou-1 0x001227e0, eigou-2 0x001227e0; cluster C00613
// Sets the type nibble at +0x10 when the signed kind word at +8 is 0, 1, or 2.
uint32_t Common_SetTypeNibble_C00613(int64_t, uint64_t object, uint32_t type)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t kEntry = kAddr_Common_SetTypeNibble_C00613;

    auto setU64 = [ctx](unsigned reg, uint64_t value) {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    };
    auto setS32 = [&setU64](unsigned reg, int32_t value) {
        setU64(reg, static_cast<uint64_t>(static_cast<int64_t>(value)));
    };
    auto finish = [ctx, &setS32, kEntry](uint32_t lastBranch, uint32_t result) {
        setS32(2, static_cast<int32_t>(result));
        ctx->branch_pc = kEntry + lastBranch;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        return result;
    };

    if (object == 0u)
    {
        if (ctx != nullptr)
            return finish(0u, 0u);
        return 0u;
    }

    const uint32_t objectAddress = static_cast<uint32_t>(object);
    const int32_t kind = ::ga2::load<int32_t>(objectAddress + 8u);

    if (ctx != nullptr)
    {
        setS32(2, kind); // lw v0, 8(a1)
        setU64(7, 0u);   // daddu a3, zero, zero
    }

    if (kind != 0 && kind != 1 && kind != 2)
    {
        if (ctx != nullptr)
        {
            const uint64_t kindLane = static_cast<uint64_t>(static_cast<int64_t>(kind));
            setU64(3, kindLane ^ 1u); // xori v1, v0, 1 in the beqz delay slot
            setS32(2, static_cast<int32_t>(kindLane ^ 2u));
            setU64(7, 1u); // sltu a3, zero, v0
            return finish(0x24u, 0u); // bnez a3; its delay slot clears v0
        }
        return 0u;
    }

    const uint32_t oldWord = ::ga2::load<uint32_t>(objectAddress + 0x10u);
    const uint32_t nibble = (type << 4u) & 0xf0u;
    const uint32_t newWord = (oldWord & 0xffffff0fu) | nibble;
    ::ga2::store<uint32_t>(objectAddress + 0x10u, newWord);

    if (ctx != nullptr)
    {
        setU64(3, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(newWord))));
        setS32(4, static_cast<int32_t>(nibble)); // sll a0, a2, 4; andi a0, a0, 0xf0
        setS32(2, 1); // addiu v0, zero, 1
        setU64(7, 0u);
        return finish(0x24u, 1u);
    }
    return 1u;
}

GA2_END_DISC_NS
