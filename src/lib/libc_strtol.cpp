#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/ee.h"
#include "ga2/libc_host.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    template<bool unsignedResult>
    uint64_t parseGuestLong()
    {
        constexpr uint32_t entry = unsignedResult ? kAddr_Libc_strtoul_r : kAddr_Libc_strtol_r;
        constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
        constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, s7 = 23u;
        constexpr unsigned sp = 29u, fp = 30u, ra = 31u;
        constexpr unsigned conversion = unsignedResult ? s0 : a2;
        constexpr unsigned radix = unsignedResult ? s7 : s0;
        constexpr uint64_t negativeLimit = 0x8000000000000000ull, positiveLimit = 0x7fffffffffffffffull;
        auto *ctx = ::ga2::g_env.ctx;

        const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
        const auto put = [&](unsigned reg, uint64_t value) {
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        };
        const auto byte = [](uint32_t address) {
            return word(static_cast<uint32_t>(::ga2::load<int8_t>(address)));
        };
        const auto type = [&](unsigned reg) {
            return ::ga2::load<uint8_t>(kData_CtypeTable + addr(reg));
        };
        const auto step = [&](uint32_t site, uint32_t target, uint32_t cycles) {
            ctx->branch_pc = entry + site;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(cycles);
            ctx = ::ga2::g_env.ctx;
        };
        const auto dispatch = [&](uint32_t site, uint32_t target) {
            put(ra, entry + site + 8u);
            step(site, target, 8u);
        };

        const uint32_t frame = addr(sp) - 0x60u;
        put(sp, word(frame));
        for (unsigned reg = s0; reg <= s7; ++reg)
            ::ga2::store<uint64_t>(frame + 0x10u + (reg - s0) * 8u, get(reg));
        ::ga2::store<uint64_t>(frame + 0x50u, get(fp));
        ::ga2::store<uint64_t>(frame + 0x58u, get(ra));
        ::ga2::store<uint32_t>(frame, addr(a0));
        put(s5, get(a1));
        put(s2, get(s5));
        put(s3, get(a3));
        if constexpr (unsignedResult)
            ::ga2::store<uint32_t>(frame + 4u, 0u);
        else
            put(s7, 0u);
        put(fp, get(a2));

        do
        {
            put(s1, byte(addr(s2)));
            put(v0, type(s1) & 8u);
            put(s2, word(addr(s2) + 1u));
            if (get(v0))
                step(0x64u, entry + 0x48u, 32u);
        } while (get(v0));

        if (get(s1) == '-')
        {
            put(s1, byte(addr(s2)));
            put(s2, word(addr(s2) + 1u));
            if constexpr (unsignedResult)
                ::ga2::store<uint32_t>(frame + 4u, 1u);
            else
                put(s7, 1u);
        }
        else if (get(s1) == '+')
        {
            put(s1, byte(addr(s2)));
            put(s2, word(addr(s2) + 1u));
        }
        if ((!get(s3) || get(s3) == 16u) && get(s1) == '0')
        {
            const auto prefix = byte(addr(s2));
            if (prefix == 'x' || prefix == 'X')
            {
                put(s1, byte(addr(s2) + 1u));
                put(s2, word(addr(s2) + 2u));
                put(s3, 16u);
            }
        }
        if (!get(s3))
            put(s3, get(s1) == '0' ? 8u : 10u);

        if constexpr (unsignedResult)
        {
            put(s0, get(s3));
            put(a0, UINT64_MAX);
            put(a1, get(s0));
            put(s7, get(s0));
            dispatch(0x100u, kAddr_Libgcc_udivdi3);
            Libgcc_udivdi3(get(a0), get(a1));
            ctx = ::ga2::g_env.ctx;
            put(a0, UINT64_MAX);
            put(a1, get(s0));
            put(s0, 0u);
            put(s4, get(v0));
            dispatch(0x114u, kAddr_Libgcc_umoddi3);
            Libgcc_umoddi3(get(a0), get(a1));
            ctx = ::ga2::g_env.ctx;
            put(s6, word(addr(v0)));
        }
        else
        {
            put(s4, get(s7) ? negativeLimit : positiveLimit);
            put(s0, get(s3));
            put(a0, get(s4));
            put(a1, get(s0));
            dispatch(0x104u, kAddr_Libgcc_umoddi3);
            Libgcc_umoddi3(get(a0), get(a1));
            ctx = ::ga2::g_env.ctx;
            put(a0, get(s4));
            put(s6, word(addr(v0)));
            put(a1, get(s0));
            dispatch(0x118u, kAddr_Libgcc_udivdi3);
            Libgcc_udivdi3(get(a0), get(a1));
            ctx = ::ga2::g_env.ctx;
            put(a2, 0u);
            put(s4, get(v0));
        }
        put(a1, 0u);

        for (;;)
        {
            put(a0, type(s1));
            put(v0, get(a0) & 3u);
            if ((get(a0) & 4u) != 0u)
            {
                put(s1, word(addr(s1) - 0x30u));
                step(0x198u, entry + 0x130u, 32u);
            }
            else
            {
                put(v0, word(addr(s1) - 0x37u));
                if ((get(a0) & 3u) == 0u)
                    break;
                put(v1, word(addr(s1) - 0x57u));
                put(a0, get(a0) & 1u);
                put(s1, get(a0) ? get(v0) : get(v1));
                step(0x1b4u, entry + 0x130u, 32u);
            }
            put(v0, static_cast<int64_t>(get(s1)) < static_cast<int64_t>(get(s3)));
            if (!get(v0))
                break;

            put(v0, get(s4) < get(a1));
            if (static_cast<int64_t>(get(conversion)) < 0 || get(v0))
                put(conversion, UINT64_MAX);
            else
            {
                put(a0, get(a1));
                if (get(a1) == get(s4))
                {
                    put(v0, static_cast<int64_t>(get(s6)) < static_cast<int64_t>(get(s1)));
                    if (get(v0))
                        put(conversion, UINT64_MAX);
                }
                if (static_cast<int64_t>(get(conversion)) >= 0)
                {
                    put(a1, get(radix));
                    dispatch(0x168u, kAddr_Libc_muldi3);
                    Libc_muldi3(get(a0), get(a1));
                    ctx = ::ga2::g_env.ctx;
                    put(conversion, 1u);
                    put(a1, get(s1) + get(v0));
                }
            }
            put(s1, byte(addr(s2)));
            put(s2, word(addr(s2) + 1u));
        }
        if constexpr (unsignedResult)
        {
            put(v1, word(::ga2::load<uint32_t>(frame + 4u)));
            if (static_cast<int64_t>(get(conversion)) < 0)
            {
                put(v1, word(::ga2::load<uint32_t>(frame)));
                put(a1, UINT64_MAX);
                ::ga2::store<uint32_t>(addr(v1), 34u);
            }
            else if (get(v1))
                put(a1, 0u - get(a1));
        }
        else
        {
            put(v0, 0u - get(a1));
            if (static_cast<int64_t>(get(conversion)) < 0)
            {
                put(a1, get(s7) ? negativeLimit : positiveLimit);
                put(v1, word(::ga2::load<uint32_t>(frame)));
                ::ga2::store<uint32_t>(addr(v1), 34u);
            }
            else if (get(s7))
                put(a1, get(v0));
        }
        if (get(fp))
        {
            if (get(conversion))
                put(s5, word(addr(s2) - 1u));
            ::ga2::store<uint32_t>(addr(fp), addr(s5));
        }
        const auto result = get(a1);
        put(v0, get(a1));
        for (unsigned reg = s0; reg <= s7; ++reg)
            put(reg, ::ga2::load<uint64_t>(frame + 0x10u + (reg - s0) * 8u));
        put(fp, ::ga2::load<uint64_t>(frame + 0x50u));
        put(ra, ::ga2::load<uint64_t>(frame + 0x58u));
        put(sp, word(frame + 0x60u));
        ctx->branch_pc = entry + (unsignedResult ? 0x224u : 0x230u);
        ctx->pc = addr(ra);
        ctx->in_delay_slot = false;
        return result;
    }

    template<uint32_t entry, uint32_t target>
    gptr<int32_t> prepareGuestLongTail()
    {
        const auto reent = gptr<int32_t>(::ga2::load<uint32_t>(kData_ReentVar));
        if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == entry)
        {
            constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, sp = 29u, ra = 31u;
            const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
            const auto put = [&](unsigned reg, uint64_t value) {
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
            };
            const uint32_t frame = static_cast<uint32_t>(get(sp)) - 16u;
            put(sp, word(frame));
            put(v1, (kData_ReentVar + 0x8000u) & 0xffff0000u);
            ::ga2::store<uint64_t>(frame, get(ra));
            put(v0, get(a1));
            put(a1, get(a0));
            put(a0, word(reent.addr));
            put(ra, ::ga2::load<uint64_t>(frame));
            put(a3, get(a2));
            put(a2, get(v0));
            put(sp, word(frame + 16u));
            ctx->branch_pc = entry + 0x24u;
            ctx->pc = target;
            ctx->in_delay_slot = false;
        }
        return reent;
    }

    // A call from C++ (any pc but the function's entry): the caller's whole register file, hi/lo, pc, branch_pc and
    // delay-slot flag are saved, the argument registers and pc are set up as a guest caller would leave them, the single
    // guest-entry implementation runs on the caller's own sp and ra, and the saved state is put back afterwards. Not
    // restored when the call unwinds (a scheduler transfer): the frame is gone then.
    struct NativeEntry
    {
        R5900Context *ctx;
        __m128i regs[32];
        uint64_t hi, lo;
        uint32_t pc, branchPc;
        bool inDelaySlot;

        NativeEntry() : ctx(::ga2::g_env.ctx)
        {
            std::memcpy(regs, ctx->r, sizeof regs);
            hi = ctx->hi;
            lo = ctx->lo;
            pc = ctx->pc;
            branchPc = ctx->branch_pc;
            inDelaySlot = ctx->in_delay_slot;
        }
        void arg(unsigned reg, uint32_t value) const
        {
            ::ga2::abi::setScalarReg(ctx->r[reg], word(value));
        }
        void arg64(unsigned reg, uint64_t value) const { ::ga2::abi::setScalarReg(ctx->r[reg], value); }
        void enter(uint32_t target) const
        {
            ctx->pc = target;
            ctx->in_delay_slot = false;
        }
        void restore() const
        {
            R5900Context *now = ::ga2::g_env.ctx;
            std::memcpy(now->r, regs, sizeof regs);
            now->hi = hi;
            now->lo = lo;
            now->pc = pc;
            now->branch_pc = branchPc;
            now->in_delay_slot = inDelaySlot;
        }
    };

    bool atGuestEntry(uint32_t address)
    {
        const R5900Context *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == address;
    }
} // namespace

// The guest-entry body: it reads its arguments from the guest registers and finishes as the stock code does (frame
// popped, ra, pc and branch_pc at the JR), so it is only valid for a call at the function's guest entry.
static int64_t strtolRGuestEntry()
{
    constexpr uint32_t entry = kAddr_Libc_strtol_r;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, s7 = 23u;
    constexpr unsigned sp = 29u, fp = 30u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;

    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto put = [&](unsigned reg, uint64_t value) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto byte = [](uint32_t address) {
        return word(static_cast<uint32_t>(::ga2::load<int8_t>(address)));
    };
    const auto type = [&](unsigned reg) {
        return ::ga2::load<uint8_t>(kData_CtypeTable + addr(reg));
    };
    const auto step = [&](uint32_t site, uint32_t target, uint32_t cycles) {
        ctx->branch_pc = entry + site;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(cycles);
        ctx = ::ga2::g_env.ctx;
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        step(site, target, 8u);
    };

    const uint32_t frame = addr(sp) - 0x60u;
    put(sp, word(frame));
    for (unsigned reg = s0; reg <= s7; ++reg)
        ::ga2::store<uint64_t>(frame + 0x10u + (reg - s0) * 8u, get(reg));
    ::ga2::store<uint64_t>(frame + 0x50u, get(fp));
    ::ga2::store<uint64_t>(frame + 0x58u, get(ra));
    ::ga2::store<uint32_t>(frame, addr(a0));
    put(s5, get(a1));
    put(s2, get(s5));
    put(s3, get(a3));
    put(s7, 0u);
    put(fp, get(a2));

    do
    {
        put(s1, byte(addr(s2)));
        put(v0, type(s1) & 8u);
        put(s2, word(addr(s2) + 1u));
        if (get(v0))
            step(0x64u, entry + 0x48u, 32u);
    } while (get(v0));

    if (get(s1) == '-')
    {
        put(s1, byte(addr(s2)));
        put(s2, word(addr(s2) + 1u));
        put(s7, 1u);
    }
    else if (get(s1) == '+')
    {
        put(s1, byte(addr(s2)));
        put(s2, word(addr(s2) + 1u));
    }
    if ((!get(s3) || get(s3) == 16u) && get(s1) == '0')
    {
        const auto prefix = byte(addr(s2));
        if (prefix == 'x' || prefix == 'X')
        {
            put(s1, byte(addr(s2) + 1u));
            put(s2, word(addr(s2) + 2u));
            put(s3, 16u);
        }
    }
    if (!get(s3))
        put(s3, get(s1) == '0' ? 8u : 10u);

    constexpr uint64_t negativeLimit = 0x8000000000000000ull, positiveLimit = 0x7fffffffffffffffull;
    put(s4, get(s7) ? negativeLimit : positiveLimit);
    put(s0, get(s3));
    put(a0, get(s4));
    put(a1, get(s0));
    dispatch(0x104u, kAddr_Libgcc_umoddi3);
    Libgcc_umoddi3(get(a0), get(a1));
    ctx = ::ga2::g_env.ctx;
    put(a0, get(s4));
    put(s6, word(addr(v0)));
    put(a1, get(s0));
    dispatch(0x118u, kAddr_Libgcc_udivdi3);
    Libgcc_udivdi3(get(a0), get(a1));
    ctx = ::ga2::g_env.ctx;
    put(a2, 0u);
    put(s4, get(v0));
    put(a1, 0u);

    for (;;)
    {
        put(a0, type(s1));
        put(v0, get(a0) & 3u);
        if ((get(a0) & 4u) != 0u)
        {
            put(s1, word(addr(s1) - 0x30u));
            step(0x198u, entry + 0x130u, 32u);
        }
        else
        {
            put(v0, word(addr(s1) - 0x37u));
            if ((get(a0) & 3u) == 0u)
                break;
            put(v1, word(addr(s1) - 0x57u));
            put(a0, get(a0) & 1u);
            put(s1, get(a0) ? get(v0) : get(v1));
            step(0x1b4u, entry + 0x130u, 32u);
        }
        put(v0, static_cast<int64_t>(get(s1)) < static_cast<int64_t>(get(s3)));
        if (!get(v0))
            break;

        put(v0, get(s4) < get(a1));
        if (static_cast<int64_t>(get(a2)) < 0 || get(v0))
            put(a2, UINT64_MAX);
        else
        {
            put(a0, get(a1));
            if (get(a1) == get(s4))
            {
                put(v0, static_cast<int64_t>(get(s6)) < static_cast<int64_t>(get(s1)));
                if (get(v0))
                    put(a2, UINT64_MAX);
            }
            if (static_cast<int64_t>(get(a2)) >= 0)
            {
                put(a1, get(s0));
                dispatch(0x168u, kAddr_Libc_muldi3);
                Libc_muldi3(get(a0), get(a1));
                ctx = ::ga2::g_env.ctx;
                put(a2, 1u);
                put(a1, get(s1) + get(v0));
            }
        }
        put(s1, byte(addr(s2)));
        put(s2, word(addr(s2) + 1u));
    }
    put(v0, 0u - get(a1));
    if (static_cast<int64_t>(get(a2)) < 0)
    {
        put(a1, get(s7) ? negativeLimit : positiveLimit);
        put(v1, word(::ga2::load<uint32_t>(frame)));
        ::ga2::store<uint32_t>(addr(v1), 34u);
    }
    else if (get(s7))
        put(a1, get(v0));
    if (get(fp))
    {
        if (get(a2))
            put(s5, word(addr(s2) - 1u));
        ::ga2::store<uint32_t>(addr(fp), addr(s5));
    }
    const auto result = static_cast<int64_t>(get(a1));
    put(v0, get(a1));
    for (unsigned reg = s0; reg <= s7; ++reg)
        put(reg, ::ga2::load<uint64_t>(frame + 0x10u + (reg - s0) * 8u));
    put(fp, ::ga2::load<uint64_t>(frame + 0x50u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x58u));
    put(sp, word(frame + 0x60u));
    ctx->branch_pc = entry + 0x230u;
    ctx->pc = addr(ra);
    ctx->in_delay_slot = false;
    return result;
}

// orig zettai 0x26a300, mugen-1 0x285f08, mugen-2 0x26bdb0, eigou-1 0x292c88, eigou-2 0x286f78; cluster C05679
// Converts a signed 64-bit long with the guest's character table, end pointer and errno. Entered as the guest function
// (ctx->pc at its entry) it reads a0-a3 and finishes as the original; called from C++ it parses the typed arguments and
// leaves the caller's guest state as it was.
int64_t Libc_strtol_r(gptr<int32_t> reent, gptr<const char> string, gptr<gptr<const char>> end, int64_t base)
{
    if (atGuestEntry(kAddr_Libc_strtol_r))
        return strtolRGuestEntry();
    const NativeEntry saved;
    saved.arg(4u, reent.addr);
    saved.arg(5u, string.addr);
    saved.arg(6u, end.addr);
    saved.arg64(7u, static_cast<uint64_t>(base));
    saved.enter(kAddr_Libc_strtol_r);
    const int64_t result = strtolRGuestEntry();
    saved.restore();
    return result;
}

// orig zettai 0x26a538, mugen-1 0x286140, mugen-2 0x26bfe8, eigou-1 0x292ec0, eigou-2 0x2871b0; cluster C05680
// Converts using the current guest reentrancy structure; called from C++ it parses the typed arguments and leaves the
// caller's guest state as it was.
int64_t Libc_strtol(gptr<const char> string, gptr<gptr<const char>> end, int64_t base)
{
    if (atGuestEntry(kAddr_Libc_strtol))
    {
        prepareGuestLongTail<kAddr_Libc_strtol, kAddr_Libc_strtol_r>();
        return strtolRGuestEntry();
    }
    const NativeEntry saved;
    saved.arg(4u, string.addr);
    saved.arg(5u, end.addr);
    saved.arg64(6u, static_cast<uint64_t>(base));
    saved.enter(kAddr_Libc_strtol);
    prepareGuestLongTail<kAddr_Libc_strtol, kAddr_Libc_strtol_r>();
    const int64_t result = strtolRGuestEntry();
    saved.restore();
    return result;
}

// orig zettai 0x26a568, mugen-1 0x286170, mugen-2 0x26c018, eigou-1 0x292ef0, eigou-2 0x2871e0; cluster C05681
// Converts an unsigned 64-bit long with the guest's character table, end pointer and errno.
uint64_t Libc_strtoul_r(gptr<int32_t> reent, gptr<const char> string, gptr<gptr<const char>> end, int64_t base)
{
    if (atGuestEntry(kAddr_Libc_strtoul_r))
        return parseGuestLong<true>();
    const NativeEntry saved;
    saved.arg(4u, reent.addr);
    saved.arg(5u, string.addr);
    saved.arg(6u, end.addr);
    saved.arg64(7u, static_cast<uint64_t>(base));
    saved.enter(kAddr_Libc_strtoul_r);
    const uint64_t result = parseGuestLong<true>();
    saved.restore();
    return result;
}

// orig zettai 0x26a798, mugen-1 0x2863a0, mugen-2 0x26c248, eigou-1 0x293120, eigou-2 0x287410; cluster C05682
// Tail-enters the unsigned parser using the default guest reentrancy structure. Called from C++ it parses the typed
// arguments and leaves the caller's guest state as it was.
uint64_t Libc_strtoul(gptr<const char> string, gptr<gptr<const char>> end, int64_t base)
{
    if (atGuestEntry(kAddr_Libc_strtoul))
    {
        prepareGuestLongTail<kAddr_Libc_strtoul, kAddr_Libc_strtoul_r>();
        return parseGuestLong<true>();
    }
    const NativeEntry saved;
    saved.arg(4u, string.addr);
    saved.arg(5u, end.addr);
    saved.arg64(6u, static_cast<uint64_t>(base));
    saved.enter(kAddr_Libc_strtoul);
    prepareGuestLongTail<kAddr_Libc_strtoul, kAddr_Libc_strtoul_r>();
    const uint64_t result = parseGuestLong<true>();
    saved.restore();
    return result;
}

GA2_END_DISC_NS
