#include "ga2/leaf_branch.h"
#include "ga2gen.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t b6r(unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r]));
    }
    void b6w(unsigned r, uint64_t v)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], v);
    }
    uint64_t sx32(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void b6ret(uint32_t entry, uint32_t off, bool delay)
    {
        auto *c = ::ga2::g_env.ctx;
        if (delay)
            c->branch_pc = entry + off;
        c->in_delay_slot = false;
        c->pc = static_cast<uint32_t>(b6r(31));
    }
} // namespace

// orig zettai 0x213698, mugen-1 0x22cec8, mugen-2 0x215148, eigou-1 0x239bc8,
// eigou-2 0x22df38; cluster C04318

// Signed byte table lookup with the listing's
// out-of-range sentinel.
int64_t Common_C04318(uint64_t index)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t table = 0x2ce160;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t table = 0x2ea760;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t table = 0x2cfc60;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t table = 0x2f8860;
#else
    constexpr uint32_t table = 0x2eb820;
#endif
    auto *c = ::ga2::g_env.ctx;
    const uint64_t n = (c && c->pc == kAddr_Common_C04318) ? b6r(4) : index;
    int64_t out = -2;
    uint64_t xorResult = 0;
    if (n < 0x30)
    {
        const int8_t byte = static_cast<int8_t>(::ga2::load<uint8_t>(table + static_cast<uint32_t>(n)));
        out = byte;
        if (byte == -1)
            out = -1;
        xorResult = static_cast<uint64_t>(static_cast<int64_t>(byte)) ^ 0xffu;
    }
    if (c && c->pc == kAddr_Common_C04318)
    {
        if (n < 0x30)
            b6w(4, sx32(0xffffffffu));
        b6w(3, n < 0x30 ? xorResult : 0u);
        b6w(2, static_cast<uint64_t>(out));
        c->branch_pc = kAddr_Common_C04318 + 4u;
        b6ret(kAddr_Common_C04318, 0, false);
    }
    return out;
}

// orig zettai 0x216750, mugen-1 0x22ff80, mugen-2 0x218200, eigou-1 0x23cc80,
// eigou-2 0x230ff0; cluster C04387

// Returns the prior global counter and wraps
// the incremented -1 value to zero.
int32_t Common_C04387()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t addr = 0x2ce3f8;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t addr = 0x2ea9f8;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t addr = 0x2cfef8;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t addr = 0x2f8af8;
#else
    constexpr uint32_t addr = 0x2ebab8;
#endif
    auto *c = ::ga2::g_env.ctx;
    int32_t old = ::ga2::load<int32_t>(addr);
    uint32_t inc = static_cast<uint32_t>(old) + 1u;
    ::ga2::store<uint32_t>(addr, inc == 0xffffffffu ? 0u : inc);
    if (c && c->pc == kAddr_Common_C04387)
    {
        b6w(4, sx32(0xffffffffu));
        b6w(5, addr);
        b6w(3, sx32(inc));
        b6w(2, sx32(static_cast<uint32_t>(old)));
        c->branch_pc = kAddr_Common_C04387 + 0x18u;
        b6ret(kAddr_Common_C04387, 0x24, false);
    }
    return old;
}

// orig zettai 0x2722d0, mugen-1 0x28ded0, mugen-2 0x273d90, eigou-1 0x29ac50,
// eigou-2 0x28ef50; cluster C05850

// Stores the object's value into the indexed
// output word.
void Common_C05850(::ga2::gptr<void> obj, ::ga2::gptr<void> table)
{
    auto *c = ::ga2::g_env.ctx;
    uint32_t a = (c && c->pc == kAddr_Common_C05850) ? static_cast<uint32_t>(b6r(4)) : obj.addr;
    uint32_t b = (c && c->pc == kAddr_Common_C05850) ? static_cast<uint32_t>(b6r(5)) : table.addr;
    uint32_t idx = ::ga2::load<uint32_t>(a + 0x10), val = ::ga2::load<uint32_t>(a + 0x14),
             base = ::ga2::load<uint32_t>(b + 0x1c), dst = base + idx * 4u;
    ::ga2::store<uint32_t>(dst, val);
    if (c && c->pc == kAddr_Common_C05850)
    {
        b6w(6, sx32(base));
        b6w(3, sx32(val));
        b6w(2, sx32(dst));
        b6ret(kAddr_Common_C05850, 0x14, true);
    }
}

// orig zettai 0x221930, mugen-1 0x23b388, mugen-2 0x2233e0, eigou-1 0x248088,
// eigou-2 0x23c3f8; cluster C04539

// Follows the linked nodes while the halfword
// flag is set, then adds the final displacement.
int32_t Common_C04539(uint64_t, ::ga2::gptr<void> node)
{
    auto *c = ::ga2::g_env.ctx;
    const bool direct = c && c->pc == kAddr_Common_C04539;
    uint32_t p = direct ? static_cast<uint32_t>(b6r(5)) : node.addr;
    for (;;)
    {
        const uint32_t flag = ::ga2::load<uint16_t>(p + 8) & 2u;
        if (direct)
            b6w(2, flag);
        if (flag == 0)
            break;
        const uint32_t next = ::ga2::load<uint32_t>(p + 0x14);
        if (direct)
        {
            b6w(2, 2u);
            b6w(5, sx32(next));
            c->branch_pc = kAddr_Common_C04539 + 0x1cu;
            c->in_delay_slot = false;
            c->pc = kAddr_Common_C04539 + 4u;
            ::ga2::abi::spin(32u);
            c = ::ga2::g_env.ctx;
            p = static_cast<uint32_t>(b6r(5));
        }
        else
            p = next;
    }
    uint32_t disp = ::ga2::load<uint32_t>(p + 0xc), result = p + disp;
    if (direct)
    {
        b6w(5, sx32(p));
        b6w(2, sx32(result));
        b6ret(kAddr_Common_C04539, 0x28, true);
    }
    return static_cast<int32_t>(result);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x27af28, eigou-1 0x287ca8, eigou-2 0x27bf98; cluster C05501
// SDK symbol match: fabs; clears only the sign bit of the high word of a double bit pattern.
uint64_t Common_C05501(uint64_t value)
{
    auto *c = ::ga2::g_env.ctx;
    uint64_t x = (c && c->pc == kAddr_Common_C05501) ? b6r(4) : value;
    uint64_t out = x & 0xffffffffull | ((x >> 32) & 0x7fffffffull) << 32;
    if (c && c->pc == kAddr_Common_C05501)
    {
        b6w(3, 0x7fffffffull);
        b6w(5, 0xffffffffull);
        b6w(4, out);
        b6w(2, out);
        b6ret(kAddr_Common_C05501, 0x2c, false);
    }
    return out;
}
#endif

// orig zettai 0x27e420, mugen-1 0x299f80, mugen-2 0x27fee0, eigou-1 0x2a6d00,
// eigou-2 0x29b000; cluster C06091

// Sets or clears bit zero at object offset
// 0x3c.
void Common_C06091(::ga2::gptr<void> self, int64_t flag)
{
    auto *c = ::ga2::g_env.ctx;
    uint32_t p = (c && c->pc == kAddr_Common_C06091) ? static_cast<uint32_t>(b6r(4)) : self.addr;
    int64_t f = (c && c->pc == kAddr_Common_C06091) ? static_cast<int64_t>(b6r(5)) : flag;
    uint32_t val = ::ga2::load<uint32_t>(p + 0x3c);
    val = f ? val | 1u : val & ~1u;
    ::ga2::store<uint32_t>(p + 0x3c, val);
    if (c && c->pc == kAddr_Common_C06091)
    {
        b6w(2, sx32(val));
        if (!f)
            b6w(3, sx32(0xfffffffeu));
        b6ret(kAddr_Common_C06091, f ? 0x0c : 0x20, true);
    }
}

// orig zettai 0x26f1f0, mugen-1 0x28adf8, mugen-2 0x270ca0, eigou-1 0x297b78,
// eigou-2 0x28be68; cluster C05727

// Tests whether the input's exponent magnitude
// reaches the infinity exponent.
uint32_t Common_C05727(uint64_t value)
{
    auto *c = ::ga2::g_env.ctx;
    uint64_t x = (c && c->pc == kAddr_Common_C05727) ? b6r(4) : value;
    uint32_t lo = static_cast<uint32_t>(x), hi = static_cast<uint32_t>(x >> 32),
             a0 = static_cast<uint32_t>(static_cast<int32_t>(lo)), v0 = static_cast<uint32_t>(static_cast<int32_t>(hi)),
             a1 = 0u - a0, v1 = 0x7fffffffu, a2 = 0x7ff00000u;
    a0 |= a1;
    a0 >>= 31;
    v0 &= v1;
    v0 |= a0;
    v0 = 0x7ff00000u - v0;
    uint32_t out = v0 >> 31;
    if (c && c->pc == kAddr_Common_C05727)
    {
        b6w(4, sx32(a0));
        b6w(5, sx32(a1));
        b6w(6, sx32(a2));
        b6w(3, sx32(v1));
        b6w(2, out);
        b6ret(kAddr_Common_C05727, 0x34, true);
    }
    return out;
}

// orig zettai 0x215310, mugen-1 0x22eb40, mugen-2 0x216dc0, eigou-1 0x23b840,
// eigou-2 0x22fbb0; cluster C04361

// Copies a changed source global to its
// destination global and reports whether it changed.
uint32_t Common_C04361()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t src = 0x207edd40, dst = 0x2cdc0c;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t src = 0x2050b880, dst = 0x2ea20c;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t src = 0x207ef9c0, dst = 0x2cf70c;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t src = 0x2051a100, dst = 0x2f830c;
#else
    constexpr uint32_t src = 0x2050cd00, dst = 0x2eb2cc;
#endif
    auto *c = ::ga2::g_env.ctx;
    uint32_t sv = ::ga2::load<uint32_t>(::ga2::ramOffset(src)), dv = ::ga2::load<uint32_t>(dst);
    uint32_t out = sv != dv ? 1u : 0u;
    if (out)
        ::ga2::store<uint32_t>(dst, sv);
    if (c && c->pc == kAddr_Common_C04361)
    {
        b6w(4, sv);
        b6w(5, src);
        b6w(6, dst);
        b6w(3, out ? sv : ((dst + 0xffffu) & 0xffff0000u));
        b6w(2, out);
        b6ret(kAddr_Common_C04361, out ? 0x30 : 0x38, true);
    }
    return out;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x27b500, eigou-1 0x288280, eigou-2 0x27c570; cluster C05506
// Combines the magnitude high word of the first operand with the second sign
// bit.
uint64_t Common_C05506(uint64_t a, int64_t second)
{
    auto *c = ::ga2::g_env.ctx;
    uint64_t b = static_cast<uint64_t>(second);
    if (c && c->pc == kAddr_Common_C05506)
    {
        a = b6r(4);
        b = b6r(5);
    }
    const uint64_t shiftedSecond = sx32(static_cast<uint32_t>(b >> 32));
    const uint64_t high = ((a >> 32) & 0x7fffffffull) | (shiftedSecond & 0xffffffff80000000ull);
    uint64_t out = (a & 0xffffffffull) | (high << 32);
    if (c && c->pc == kAddr_Common_C05506)
    {
        b6w(3, high << 32);
        b6w(6, a & 0xffffffffull);
        b6w(4, sx32(0x80000000u));
        b6w(5, shiftedSecond & 0xffffffff80000000ull);
        b6w(2, out);
        b6ret(kAddr_Common_C05506, 0x3c, true);
    }
    return out;
}
#endif

// orig zettai 0x26f1a8, mugen-1 0x28adb0, mugen-2 0x270c58, eigou-1 0x297b30,
// eigou-2 0x28be20; cluster C05726

// Returns one when the folded magnitude is exactly the infinity encoding.
uint32_t Common_C05726(uint64_t value)
{
    auto *c = ::ga2::g_env.ctx;
    uint64_t x = (c && c->pc == kAddr_Common_C05726) ? b6r(4) : value;
    uint32_t hi = static_cast<uint32_t>(x >> 32), lo = static_cast<uint32_t>(x),
             v1 = static_cast<uint32_t>(static_cast<int32_t>(lo)), a0 = static_cast<uint32_t>(static_cast<int32_t>(hi)),
             a1 = 0u - v1, mag = (hi & 0x7fffffffu) | ((lo | static_cast<uint32_t>(0u - lo)) >> 31),
             delta = 0x7ff00000u - mag, out = 1u - ((delta | static_cast<uint32_t>(0u - delta)) >> 31);
    v1 |= a1;
    v1 >>= 31;
    a0 = (a0 & 0x7fffffffu) | v1;
    uint32_t finalDelta = 0x7ff00000u - a0, negDelta = 0u - finalDelta;
    a0 = (finalDelta | negDelta) >> 31;
    if (c && c->pc == kAddr_Common_C05726)
    {
        b6w(4, sx32(a0));
        b6w(5, sx32(a1));
        b6w(6, sx32(0x7ff00000u));
        b6w(3, sx32(negDelta));
        b6w(2, out);
        b6ret(kAddr_Common_C05726, 0x40, true);
    }
    return out;
}

// orig zettai 0x2726a8, mugen-1 0x28e2a8, mugen-2 0x274168, eigou-1 0x29b028,
// eigou-2 0x28f328; cluster C05855

// SDK symbol match: sceSifRemoveCmdHandler; clears the selected 12-byte record word.
void Common_C05855(int32_t index)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t neg = 0x008309e4, pos = 0x008309ec, lui = 0x83;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t neg = 0x0054e524, pos = 0x0054e52c, lui = 0x55;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t neg = 0x00832664, pos = 0x0083266c, lui = 0x83;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t neg = 0x0055cda4, pos = 0x0055cdac, lui = 0x56;
#else
    constexpr uint32_t neg = 0x0054f9a4, pos = 0x0054f9ac, lui = 0x55;
#endif
    auto *c = ::ga2::g_env.ctx;
    const uint64_t a2 =
        (c && c->pc == kAddr_Common_C05855) ? b6r(4) : static_cast<uint64_t>(static_cast<int64_t>(index));
    const bool negative = static_cast<int64_t>(a2) < 0;
    uint32_t mulIn = static_cast<uint32_t>(a2);
    if (negative)
        mulIn &= 0x7fffffffu;
    uint32_t multiplier = 12u;
    uint32_t table = ::ga2::load<uint32_t>(negative ? neg : pos);
    int64_t product = static_cast<int64_t>(static_cast<int32_t>(mulIn)) * static_cast<int32_t>(multiplier);
    uint32_t offset = static_cast<uint32_t>(product);
    uint32_t dst = table + offset;
    ::ga2::store<uint32_t>(dst, 0);
    if (c && c->pc == kAddr_Common_C05855)
    {
        b6w(4, a2);
        b6w(6, a2);
        b6w(2, sx32(dst));
        if (negative)
        {
            b6w(4, sx32(table));
            b6w(5, 12u);
            b6w(3, sx32(lui << 16));
        }
        else
        {
            b6w(4, sx32(lui << 16));
            b6w(3, sx32(table));
        }
        c->lo = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(product)));
        c->hi = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(product >> 32)));
        b6ret(kAddr_Common_C05855, negative ? 0x2c : 0x44, true);
    }
}

GA2_END_DISC_NS
