#include "ga2gen.h"

#include "ga2/field.h"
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
    void put(R5900Context &ctx, unsigned r, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[r], value);
    }
    void word(R5900Context &ctx, unsigned r, uint32_t value)
    {
        put(ctx, r, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }
    void finish(R5900Context &ctx, uint32_t entry, uint32_t jrOffset, uint32_t stack)
    {
        word(ctx, 29u, stack);
        ctx.branch_pc = entry + jrOffset;
        ctx.in_delay_slot = false;
        ctx.pc = addr(ctx, 31u);
    }

    template <class Fn>
    void dispatchCall(uint32_t entry, uint32_t callOffset, uint32_t returnOffset, uint32_t target, Fn &&call)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto *runtime = ::ga2::g_env.runtime;
        if (!ctx || ctx->pc != entry || !runtime)
        {
            call();
            return;
        }
        auto &scheduler = runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        word(*ctx, 31u, entry + returnOffset);
        ctx->pc = target;
        ctx->branch_pc = entry + callOffset;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        call();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + returnOffset;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

}

// orig zettai 0x264650, mugen-1 0x280258, mugen-2 0x266100, eigou-1 0x28cfd8, eigou-2 0x2812c8; cluster C05607
// Compare the pointed-to names, then return the sign bit of strcmp's signed result.
int32_t Abi_C05607(::ga2::gptr<const void> lhs, ::ga2::gptr<const void> rhs)
{
    constexpr uint32_t entry = kAddr_Abi_C05607;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, 31u));
    const uint32_t a = static_cast<uint32_t>(::ga2::load<int32_t>(lhs.addr));
    const uint32_t b = static_cast<uint32_t>(::ga2::load<int32_t>(rhs.addr));
    word(*ctx, 4u, a);
    word(*ctx, 5u, b); // JAL delay-slot lw sign-extends
    int32_t compared = 0;
    dispatchCall(entry, 0x0cu, 0x14u, kAddr_Libc_strcmp, [&] {
        compared = Libc_strcmp(::ga2::gptr<const char>(addr(*::ga2::g_env.ctx, 4u)),
                               ::ga2::gptr<const char>(addr(*::ga2::g_env.ctx, 5u)));
    });
    ctx = ::ga2::g_env.ctx;
    put(*ctx, 2u, static_cast<uint32_t>(compared) >> 31u);
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    finish(*ctx, entry, 0x1cu, frame + 0x10u);
    return static_cast<int32_t>(low(*ctx, 2u));
}

// orig zettai 0x25fd50, mugen-1 0x27b8b8, mugen-2 0x261800, eigou-1 0x288638, eigou-2 0x27c928; cluster C05516
// __throw_type_match returns its third argument only when the two pointed-to names compare equal.
uint64_t Abi_C05516(::ga2::gptr<const char> lhs, ::ga2::gptr<const char> rhs, uint64_t candidate)
{
    constexpr uint32_t entry = kAddr_Abi_C05516;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, 16u));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, 31u));
    put(*ctx, 16u, candidate); // JAL delay slot
    put(*ctx, 4u, lhs.addr);
    put(*ctx, 5u, rhs.addr);
    int32_t compared = 0;
    dispatchCall(entry, 0x0cu, 0x14u, kAddr_Libc_strcmp, [&] {
        compared = Libc_strcmp(::ga2::gptr<const char>(addr(*::ga2::g_env.ctx, 4u)),
                               ::ga2::gptr<const char>(addr(*::ga2::g_env.ctx, 5u)));
    });
    ctx = ::ga2::g_env.ctx;
    if (compared != 0)
        put(*ctx, 16u, 0u);
    put(*ctx, 2u, low(*ctx, 16u));
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, 16u, ::ga2::load<uint64_t>(frame));
    finish(*ctx, entry, 0x24u, frame + 0x10u);
    return low(*ctx, 2u);
}

// orig zettai 0x26ff20, mugen-1 0x28bb20, mugen-2 0x2719e0, eigou-1 0x2988a0, eigou-2 0x28cba0; cluster C05806
// Load errno through the common leaf, store the fixed value, and return -1.
int32_t Abi_C05806()
{
    constexpr uint32_t entry = kAddr_Abi_C05806;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, 31u));
    word(*ctx, 31u, entry + 0x10u);
    int32_t address = 0;
    dispatchCall(entry, 8u, 0x10u, kAddr_Common_ReadGlobalWord_C06062,
                 [&] { address = Common_ReadGlobalWord_C06062(); });
    ctx = ::ga2::g_env.ctx;
    word(*ctx, 3u, 5u); // generated continuation after the leaf has left its LUI in v1
    ::ga2::store<uint32_t>(static_cast<uint32_t>(address), 5u);
    word(*ctx, 2u, 0xffffffffu);
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    finish(*ctx, entry, 0x20u, frame + 0x10u);
    return -1;
}

// orig zettai 0x26ff48, mugen-1 0x28bb48, mugen-2 0x271a08, eigou-1 0x2988c8, eigou-2 0x28cbc8; cluster C05807
// The adjacent wrapper has the same generated body at its own addresses.
int32_t Abi_C05807()
{
    constexpr uint32_t entry = kAddr_Abi_C05807;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = addr(*ctx, 29u) - 0x10u;
    word(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, low(*ctx, 31u));
    word(*ctx, 31u, entry + 0x10u);
    int32_t address = 0;
    dispatchCall(entry, 8u, 0x10u, kAddr_Common_ReadGlobalWord_C06062,
                 [&] { address = Common_ReadGlobalWord_C06062(); });
    ctx = ::ga2::g_env.ctx;
    word(*ctx, 3u, 5u);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(address), 5u);
    word(*ctx, 2u, 0xffffffffu);
    put(*ctx, 31u, ::ga2::load<uint64_t>(frame));
    finish(*ctx, entry, 0x20u, frame + 0x10u);
    return -1;
}
GA2_END_DISC_NS
