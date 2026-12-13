// SDK syscall wrappers translated from wave t32.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t32.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00266300, mugen-1 0x00281f08, mugen-2 0x00267db0, eigou-1 0x0028ec88, eigou-2 0x00282f78; cluster C05630
// Calls the native record-clear helper after clearing its per-disc result word; only the -1 result and nonzero scratch result
// copy the scratch word to the caller's record.
int32_t Sce_StoreWord4_ConditionalClear_C05630(gptr<void> out, gptr<void> first, gptr<void> second)
{
    constexpr uint32_t entry = kAddr_Sce_StoreWord4_ConditionalClear_C05630;
    constexpr uint32_t scratch = kData_Word_4e6600;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    const auto reg = [&](unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[r])); };
    const auto put = [&](unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(ctx->r[r], v); };
    if (direct)
    {
        const uint32_t sp = static_cast<uint32_t>(reg(29)) - 32u;
        put(29, static_cast<int32_t>(sp));
        put(2, (scratch + 0x8000u) & 0xffff0000u);
        ::ga2::at<uint64_t>(sp) = reg(16);
        put(16, reg(4));
        ::ga2::at<uint64_t>(sp + 8) = reg(17);
        put(17, scratch);
        put(4, reg(5));
        put(5, reg(6));
        ::ga2::at<uint64_t>(sp + 16) = reg(31);
        put(31, entry + 0x2cu);
    }
    ::ga2::at<uint32_t>(scratch) = 0u;
    if (direct)
    {
        ctx->branch_pc = entry + 0x24u;
        ctx->pc = kAddr_Sce_StoreWord4_2000_Clear48;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8);
        ctx = ::ga2::g_env.ctx;
        first = gptr<void>(static_cast<uint32_t>(reg(4)));
        second = gptr<void>(static_cast<uint32_t>(reg(5)));
    }
    const int32_t result = Sce_StoreWord4_2000_Clear48(first, second);
    if (direct)
    {
        put(3, result);
        put(4, ~0ull);
    }
    if (result == -1)
    {
        const uint32_t value = ::ga2::at<uint32_t>(direct ? static_cast<uint32_t>(reg(17)) : scratch);
        if (direct)
        {
            put(3, static_cast<int32_t>(value));
            out = gptr<void>(static_cast<uint32_t>(reg(16)));
        }
        if (value)
            field<uint32_t>(out, 0) = value;
    }
    if (direct)
    {
        const uint32_t sp = static_cast<uint32_t>(reg(29));
        put(16, ::ga2::at<uint64_t>(sp));
        put(17, ::ga2::at<uint64_t>(sp + 8));
        put(31, ::ga2::at<uint64_t>(sp + 16));
        put(29, static_cast<int32_t>(sp + 32u));
        ctx->branch_pc = entry + 0x54u;
        ctx->in_delay_slot = false;
    }
    return result;
}

// C05630 with its guest frame and C05803 dispatch, for a self-timed stdio caller.
void Sce_StoreWord4_GuestEffects_C05630()
{
    constexpr uint32_t entry = kAddr_Sce_StoreWord4_ConditionalClear_C05630;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u;
    constexpr unsigned s0 = 16u, s1 = 17u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(low(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto putWord = [&](unsigned reg, uint32_t value) {
        put(reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    };

    const uint32_t frame = word(sp) - 0x20u;
    putWord(sp, frame);
    putWord(v0, (kData_Word_4e6600 + 0x8000u) & 0xffff0000u);
    ::ga2::store<uint64_t>(frame, low(s0));
    put(s0, low(a0));
    ::ga2::store<uint64_t>(frame + 8u, low(s1));
    putWord(s1, kData_Word_4e6600);
    put(a0, low(a1));
    put(a1, low(a2));
    ::ga2::store<uint64_t>(frame + 0x10u, low(ra));

    putWord(ra, entry + 0x2cu);
    ::ga2::store<uint32_t>(word(s1), 0u);
    ctx->pc = kAddr_Sce_StoreWord4_2000_Clear48;
    ctx->branch_pc = entry + 0x24u;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const int32_t result = Sce_StoreWord4_2000_Clear48(gptr<void>(word(a0)), gptr<void>(word(a1)));
    ctx = ::ga2::g_env.ctx;
    putWord(v0, static_cast<uint32_t>(result));
    ctx->pc = word(ra);
    ctx->branch_pc = kAddr_Sce_StoreWord4_2000_Clear48 + 0xcu;

    put(v1, low(v0));
    putWord(a0, 0xffffffffu);
    if (low(v1) == low(a0))
    {
        putWord(v1, ::ga2::load<uint32_t>(word(s1)));
        if (low(v1))
            ::ga2::store<uint32_t>(word(s0), word(v1));
    }
    put(s0, ::ga2::load<uint64_t>(frame));
    put(s1, ::ga2::load<uint64_t>(frame + 8u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x10u));
    putWord(sp, frame + 0x20u);
    ctx->pc = word(ra);
    ctx->branch_pc = entry + 0x54u;
    ctx->in_delay_slot = false;
}

GA2_END_DISC_NS
