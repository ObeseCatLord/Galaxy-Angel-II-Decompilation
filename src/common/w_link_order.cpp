// The common link-order routine and its two local argument wrappers.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t lane(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg]));
    }

    void put(unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
    }

    void word(unsigned reg, uint32_t value)
    {
        put(reg, static_cast<int32_t>(value));
    }

    void nestedCall(uint32_t site, uint32_t target)
    {
        put(31, site + 8u);
        auto &ctx = *::ga2::g_env.ctx;
        ctx.branch_pc = site;
        ctx.pc = target;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8);
    }

    void finish(uint32_t site, uint32_t sp)
    {
        word(29, sp);
        auto &ctx = *::ga2::g_env.ctx;
        ctx.branch_pc = site;
        ctx.pc = static_cast<uint32_t>(lane(31));
        ctx.in_delay_slot = false;
    }

    bool orderedLess(float left, float right)
    {
        return left < right;
    }

    void setFpuCondition(bool value)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        ctx->fcr31 = value ? (ctx->fcr31 | 0x800000u) : (ctx->fcr31 & ~0x800000u);
    }
}

// orig zettai 0x00114f38, mugen-1 0x00115000, mugen-2 0x00114fb8, eigou-1 0x00115000, eigou-2 0x00115000; cluster C00371
// Updates the first matching entry using its integer or float bounds and reports whether it found one.
int32_t Common_C00371(gptr<void> list, gptr<const char> key, gptr<const void> value)
{
    constexpr uint32_t pc = kAddr_Common_C00371;
    const uint32_t sp = static_cast<uint32_t>(lane(29)) - 0x40u;
    word(29, sp);
    constexpr unsigned saved[] = {16, 17, 18, 19, 20, 21, 22, 31};
    for (unsigned i = 0; i < 8; ++i)
        ::ga2::store<uint64_t>(sp + i * 8, lane(saved[i]));
    put(18, lane(4));
    put(19, lane(6));
    put(20, lane(5));
    uint32_t cursor = field<uint32_t>(list, 4);
    word(16, cursor);
    word(2, field<uint32_t>(list, 8));
    int32_t found = 0;
    while (cursor != field<uint32_t>(list, 8))
    {
        put(21, 1);
        put(22, 2);
        const gptr<void> entry(::ga2::load<uint32_t>(cursor));
        word(17, entry.addr);
        cursor += 4;
        word(16, cursor);
        const gptr<const char> entryKey(field<uint32_t>(entry, 4));
        put(5, lane(20));
        word(4, entryKey.addr);
        nestedCall(pc + 0x50u, kAddr_Libc_strcmp);
        if (Libc_strcmp(entryKey, key) != 0)
        {
            word(2, field<uint32_t>(list, 8));
            if (cursor != field<uint32_t>(list, 8))
            {
                word(17, ::ga2::load<uint32_t>(cursor));
                ::ga2::g_env.ctx->branch_pc = pc + 0x128u;
                ::ga2::g_env.ctx->pc = pc + 0x48u;
                ::ga2::abi::spin(32);
            }
            continue;
        }

        const int32_t kind = field<int32_t>(entry, 0);
        word(3, kind);
        if (kind == 1)
        {
            const int32_t input = field<int32_t>(value, 0);
            const int32_t bound10 = field<int32_t>(entry, 0x10);
            word(6, input);
            word(3, bound10);
            field<int32_t>(entry, 8) = input;
            if (bound10 < input)
                field<int32_t>(entry, 8) = field<int32_t>(entry, 0x0c);
            else if (input < field<int32_t>(entry, 0x0c))
                field<int32_t>(entry, 8) = bound10;
        }
        else if (kind == 2)
        {
            const float input = field<float>(value, 0);
            const float bound10 = field<float>(entry, 0x10);
            const float bound0c = field<float>(entry, 0x0c);
            R5900Context *const ctx = ::ga2::g_env.ctx;
            ctx->f[1] = input;
            ctx->f[2] = bound10;
            field<float>(entry, 8) = input;

            const bool below = orderedLess(input, bound10);
            setFpuCondition(below);
            ctx->f[0] = bound0c;
            const bool useLower = orderedLess(below ? input : bound10, bound0c);
            setFpuCondition(useLower);
            if (!useLower)
            {
                ctx->f[0] = field<float>(entry, 8);
                const bool keep = orderedLess(ctx->f[0], bound10);
                setFpuCondition(keep);
                if (!keep)
                    ctx->f[0] = bound10;
            }
            field<float>(entry, 8) = ctx->f[0];
        }
        else if (kind == 0)
            field<int32_t>(entry, 8) = field<int32_t>(value, 0);
        // Other kinds acknowledge the match without touching the value.
        found = 1;
        break;
    }
    put(2, found);
    for (unsigned i = 0; i < 8; ++i)
        put(saved[i], ::ga2::load<uint64_t>(sp + i * 8));
    finish(pc + 0x154u, sp + 0x40u);
    return found;
}

namespace
{
    template<class T>
    int32_t updateFromSlot(uint32_t pc, gptr<void> list, gptr<const char> key, T value)
    {
        const uint32_t sp = static_cast<uint32_t>(lane(29)) - 0x20u;
        word(29, sp);
        ::ga2::store<uint64_t>(sp + 0x10u, lane(31));
        ::ga2::store<T>(sp, value);
        put(6, lane(29));
        nestedCall(pc + 0xcu, kAddr_Common_C00371);
        const int32_t result = Common_C00371(list, key, gptr<const void>(sp));
        put(31, ::ga2::load<uint64_t>(sp + 0x10u));
        finish(pc + 0x18u, sp + 0x20u);
        return result;
    }
}

// orig zettai 0x00116108, mugen-1 0x001161d0, mugen-2 0x00116188, eigou-1 0x001161d0, eigou-2 0x001161d0; cluster C00386
// Stores the integer argument in the wrapper's 0x20-byte guest frame and passes its address to C00371.
int32_t Common_C00386(gptr<void> list, gptr<const char> key, int32_t value)
{
    return updateFromSlot(kAddr_Common_C00386, list, key, value);
}

// orig zettai 0x00116128, mugen-1 0x001161f0, mugen-2 0x001161a8, eigou-1 0x001161f0, eigou-2 0x001161f0; cluster C00387
// Stores the float argument in the wrapper's 0x20-byte guest frame and passes its address to C00371.
int32_t Common_C00387(gptr<void> list, gptr<const char> key, float value)
{
    return updateFromSlot(kAddr_Common_C00387, list, key, value);
}
GA2_END_DISC_NS
