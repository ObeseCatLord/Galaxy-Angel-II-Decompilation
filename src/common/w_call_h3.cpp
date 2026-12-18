#include "ga2/field.h"
#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
uint64_t rr(unsigned n)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n]));
}
void put(unsigned n, uint64_t v)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], v);
}
void s32(unsigned n, uint32_t v)
{
    put(n, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))));
}
void ret(uint32_t entry, uint32_t jr)
{
    auto *c = ::ga2::g_env.ctx;
    c->branch_pc = entry + jr;
    c->in_delay_slot = false;
    c->pc = static_cast<uint32_t>(rr(31));
}
// The generated code returns to the dispatcher at split block boundaries.
void nextBlock(uint32_t pc)
{
    auto *c = ::ga2::g_env.ctx;
    c->pc = pc;
    c->in_delay_slot = false;
    if (::ga2::g_env.runtime)
        ::ga2::abi::spin(8u);
}
void checkLoop(uint32_t entry, uint32_t branch, uint32_t head)
{
    auto *c = ::ga2::g_env.ctx;
    auto *rt = ::ga2::g_env.runtime;
    if (!c || !rt)
        return;
    auto &sc = rt->eeScheduler();
    auto epoch = sc.fiberEpoch();
    c->pc = entry + head;
    if (branch != 0xffffffffu)
        c->branch_pc = entry + branch;
    c->in_delay_slot = false;
    ::ga2::abi::spin(32u);
    c = ::ga2::g_env.ctx;
    if (sc.fiberEpoch() != epoch && !sc.fiberVirtualPass(c))
    {
        sc.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}
} // namespace
// orig zettai 0x22e8e0, mugen-1 0x248338, mugen-2 0x230390, eigou-1 0x255038, eigou-2 0x2493a8; cluster C04700
// Round both dimensions up to their stock block sizes, then preserve the MULT result in LO/HI and v0.
uint32_t Axl_C04700(uint64_t unused, int32_t width, int32_t height)
{
    (void)unused;
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Axl_C04700;
    if (c && c->pc == e)
    {
        s32(3, static_cast<uint32_t>(width) + 63u);
        s32(2, static_cast<uint32_t>(height) + 63u);
        s32(3, (static_cast<uint32_t>(width) + 63u) >> 6u);
        c->branch_pc = e + 8u;
        nextBlock(e + 0x1cu);
        c = ::ga2::g_env.ctx;
        s32(2, static_cast<uint32_t>(rr(2)) >> 6u);
        const int64_t product = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(rr(3)))) *
                                static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(rr(2))));
        c->lo = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(product)));
        c->hi = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(product >> 32)));
        s32(2, static_cast<uint32_t>(product));
        ret(e, 0x20u);
    }
    return ((static_cast<uint32_t>(width) + 63u) >> 6u) * ((static_cast<uint32_t>(height) + 63u) >> 6u);
}

// orig zettai 0x295788, mugen-1 0x2b1c38, mugen-2 0x297298, eigou-1 0x2bfc80, eigou-2 0x2b2cb8; cluster C06607
// The two stock families differ in their JR delay instruction.
void Game_C06607(::ga2::gptr<void> self, uint32_t value)
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Game_C06607;
    if (c && c->pc == e)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        s32(2, ::ga2::at<int32_t>(self.addr + 0x24u));
#else
        ::ga2::at<uint32_t>(self.addr + 0x7cu) = value;
#endif
        ret(e, 0u);
    }
    else
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        ::ga2::at<uint32_t>(self.addr + 0x7cu) = value;
#endif
    }
}

// orig zettai 0x1e1450, mugen-1 0x1f9a30, mugen-2 0x1e2ef8, eigou-1 0x2041c0, eigou-2 0x1fa610; cluster C03622
// Expand signed halfwords to words; taken inner branches checkpoint after the a1 delay-slot increment.
void Game_C03622(::ga2::gptr<void> self, ::ga2::gptr<int32_t> output)
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Game_C03622;
    const bool guest = c && c->pc == e;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t co = 0x9cu, so = 0x65au;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t co = 0xc8u, so = 0x686u;
#else
    constexpr uint32_t co = 0xa0u, so = 0x65eu;
#endif
    int32_t n = ::ga2::at<int32_t>(self.addr + co);
    if (guest)
    {
        s32(2, static_cast<uint32_t>(n));
        if (n <= 0)
        {
            put(6, 0);
            c->branch_pc = e + 4;
            c->in_delay_slot = false;
            c->pc = static_cast<uint32_t>(rr(31));
            return;
        }
        put(6, 0);
        s32(3, self.addr + so);
    }
    uint32_t src = self.addr + so, dst = output.addr;
    int32_t i = 0;
    while (i < n)
    {
        const int16_t v = ::ga2::at<int16_t>(src);
        src += 2u;
        ++i;
        if (guest)
        {
            s32(2, static_cast<uint16_t>(v));
            s32(3, src);
            s32(6, static_cast<uint32_t>(i));
        }
        ::ga2::at<int32_t>(dst) = static_cast<int32_t>(v);
        dst += 4u;
        if (guest)
        {
            s32(5, dst);
            n = ::ga2::at<int32_t>(self.addr + co);
            s32(2, static_cast<uint32_t>(n));
            s32(2, static_cast<uint32_t>(i < n ? 1 : 0));
            if (i < n)
            {
                checkLoop(e, 0x28u, 0x10u);
                src = static_cast<uint32_t>(rr(3));
                dst = static_cast<uint32_t>(rr(5));
                i = static_cast<int32_t>(rr(6));
            }
        }
    }
    if (guest)
        ret(e, 0x28u);
}

// orig zettai 0x1e1488, mugen-1 0x1f9a68, mugen-2 0x1e2f30, eigou-1 0x2041f8, eigou-2 0x1fa648; cluster C03623
// Copy unsigned halfwords to the object's tail, stepping source words and destination halfwords.
void Game_C03623(::ga2::gptr<void> self, ::ga2::gptr<const uint16_t> source)
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Game_C03623;
    const bool guest = c && c->pc == e;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t co = 0x9cu, so = 0x65au;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t co = 0xc8u, so = 0x686u;
#else
    constexpr uint32_t co = 0xa0u, so = 0x65eu;
#endif
    int32_t n = ::ga2::at<int32_t>(self.addr + co);
    uint32_t src = source.addr, dst = self.addr + so;
    if (guest)
    {
        s32(3, static_cast<uint32_t>(n));
        if (n <= 0)
        {
            c->in_delay_slot = false;
            c->pc = static_cast<uint32_t>(rr(31));
            return;
        }
        s32(4, dst);
    }
    for (int32_t i = 0; i < n; ++i)
    {
        uint16_t v = ::ga2::at<uint16_t>(src);
        src += 4u;
        if (guest)
        {
            put(2, v);
            s32(5, src);
            s32(3, static_cast<uint32_t>(n - i - 1));
        }
        ::ga2::at<uint16_t>(dst) = v;
        dst += 2u;
        if (guest)
        {
            s32(4, dst);
            if (i + 1 < n)
            {
                checkLoop(e, 0x24u, 0x10u);
                src = static_cast<uint32_t>(rr(5));
                dst = static_cast<uint32_t>(rr(4));
                i = n - static_cast<int32_t>(rr(3)) - 1;
            }
        }
    }
    if (guest)
        ret(e, 0x24u);
}

// orig zettai 0x2791c8, mugen-1 0x294dc8, mugen-2 0x27ac88, eigou-1 0x2a1b48, eigou-2 0x295e48; cluster C05977
// Byte copy continuation is a separate dispatcher block on every disc; checkpoints resume at its loop head.
uint64_t Sce_kCopy_C05977(::ga2::gptr<uint8_t> dst, ::ga2::gptr<const uint8_t> src, uint32_t length)
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Sce_kCopy_C05977;
    const bool guest = c && c->pc == e;
    const uint64_t limit = guest ? rr(6) : length;
    if (!guest && !limit)
        return 0;
    if (guest)
    {
        s32(7, 0);
        if (limit == 0)
        {
            c->branch_pc = e;
            c->in_delay_slot = false;
            nextBlock(e + 0x28u);
            c = ::ga2::g_env.ctx;
            s32(2, 0);
            c->branch_pc = e + 0x28u;
            c->in_delay_slot = false;
            c->pc = static_cast<uint32_t>(rr(31));
            return 0;
        }
        c->branch_pc = e;
        c->in_delay_slot = false;
    }
    if (guest)
        nextBlock(e + 8u);
    uint32_t d = dst.addr, s = src.addr, i = 0;
    while (true)
    {
        uint8_t b = ::ga2::at<uint8_t>(s);
        if (guest)
        {
            s32(3, b);
            s32(7, i + 1u);
            s32(5, s + 1u);
            s32(2, static_cast<uint32_t>(rr(7) < rr(6)));
        }
        ::ga2::at<uint8_t>(d) = b;
        ++d;
        ++s;
        ++i;
        const bool more = guest ? (rr(7) < rr(6)) : (static_cast<uint64_t>(i) < limit);
        if (guest)
        {
            s32(4, d);
            if (more)
            {
                checkLoop(e, 0xffffffffu, 8u);
                d = static_cast<uint32_t>(rr(4));
                s = static_cast<uint32_t>(rr(5));
                i = static_cast<uint32_t>(rr(7));
            }
        }
        if (!more)
            break;
    }

    if (guest)
    {
        nextBlock(e + 0x28u);
        c = ::ga2::g_env.ctx;
        s32(2, 0);
        c->branch_pc = e + 0x28u;
        c->in_delay_slot = false;
        c->pc = static_cast<uint32_t>(rr(31));
    }
    return 0;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x257fc4; cluster C04768
// The entry NOP falls into the following FPU store block; values arrive in f12-f15.
void Axl_C04768(float a, float b, float cval, float d)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool guest = ctx && ctx->pc == kAddr_Axl_C04768;
    if (guest)
        nextBlock(kAddr_Axl_C04768 + 4u);
    ctx = ::ga2::g_env.ctx;
    // The four swc1 stores happen on every path; only the register/pc bookkeeping belongs to the guest entry.
    ::ga2::at<uint32_t>(0x00529bfcu) = std::bit_cast<uint32_t>(d);
    ::ga2::at<uint32_t>(0x00529bf0u) = std::bit_cast<uint32_t>(a);
    ::ga2::at<uint32_t>(0x00529bf4u) = std::bit_cast<uint32_t>(b);
    ::ga2::at<uint32_t>(0x00529bf8u) = std::bit_cast<uint32_t>(cval);
    if (guest)
    {
        s32(2, 0x00527eb0u);
        ctx->branch_pc = kAddr_Axl_C04768 + 0x18u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(rr(31));
    }
}
#endif
GA2_END_DISC_NS
