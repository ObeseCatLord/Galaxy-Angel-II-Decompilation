#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2gen.h"
#include "ps2_runtime_macros.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
uint64_t reg64(unsigned n)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n]));
}
void put64(unsigned n, uint64_t v)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], v);
}
void put32(unsigned n, uint32_t v)
{
    put64(n, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))));
}
uint32_t low32(uint64_t v)
{
    return static_cast<uint32_t>(v);
}
uint32_t add32(uint32_t a, uint32_t b)
{
    return a + b;
}
bool dispatchContinuation(uint32_t pc)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
        return false;
    ctx->pc = pc;
    ctx->in_delay_slot = false;
    auto *rt = ::ga2::g_env.runtime;
    if (!rt)
        return false;
    auto &scheduler = rt->eeScheduler();
    if (!scheduler.fiberBoundaries(ctx))
        return false;
    if (!scheduler.fiberVirtualPass(ctx))
    {
        scheduler.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
    return true;
}
void branchReturn(uint32_t entry, uint32_t branchOffset)
{
    auto *c = ::ga2::g_env.ctx;
    c->branch_pc = entry + branchOffset;
    c->in_delay_slot = false;
    c->pc = low32(reg64(31));
}
void checkpoint(uint32_t entry, uint32_t branchOffset, uint32_t headOffset)
{
    auto *ctx = ::ga2::g_env.ctx;
    auto *rt = ::ga2::g_env.runtime;
    if (!ctx || !rt)
        return;
    auto &scheduler = rt->eeScheduler();
    const uint64_t epoch = scheduler.fiberEpoch();
    ctx->pc = entry + headOffset;
    ctx->branch_pc = entry + branchOffset;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(32u);
    ctx = ::ga2::g_env.ctx;
    if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
    {
        scheduler.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}
void store128(uint32_t addr, __m128i value)
{
    std::memcpy(&::ga2::at<uint8_t>(addr & ~0x0fu), &value, 16);
}
uint64_t sx32(uint32_t v)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
}
} // namespace

// orig zettai 0x001037f8, mugen-1 0x00103858, mugen-2 0x00103880, eigou-1 0x00103858, eigou-2 0x00103858; cluster
// C00055 Return the indexed word from the reverse-growing scene-control table, preserving its stack scratch write.
int32_t CSceneControl_vfn_8_C00055(::ga2::gptr<void> self, uint32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_CSceneControl_vfn_8_C00055;
    const bool guest = ctx && ctx->pc == e;
    uint32_t a0 = add32(self.addr, 0x14u);
    if (guest)
        put32(4, a0);
    uint32_t a2 = index << 3u;
    if (guest)
        put32(6, a2);
#if GA2_DISC_IS(MUGEN_2)
    // Mugen-2 splits the two-instruction prologue from the table calculation at +8.
    if (guest)
        dispatchContinuation(e + 0x08u);
#endif
    const uint32_t a3 = ::ga2::at<uint32_t>(a0 + 4u);
    if (guest)
        put32(7, a3);
    uint32_t sp = guest ? add32(low32(reg64(29)), 0xfffffff0u) : 0u;
    if (guest)
        put32(29, sp);
    const uint32_t v1 = ::ga2::at<uint32_t>(a0 + 8u);
    if (guest)
        put32(3, v1);
    a0 = v1 - a2;
    if (guest)
        put32(4, a0);
    const uint32_t diff = v1 - a3;
    const int32_t shifted = static_cast<int32_t>(diff) >> 3;
    if (guest)
        put32(3, static_cast<uint32_t>(shifted));
    const bool valid = static_cast<uint64_t>(index) < sx32(static_cast<uint32_t>(shifted));
    if (guest)
    {
        put64(5, valid ? 1u : 0u);
        ctx->branch_pc = e + 0x24u;
        ctx->in_delay_slot = false;
        put32(2, 0xffffffffu);
    }
    int32_t result = -1;
    if (valid)
    {
        if (guest)
            ::ga2::at<uint32_t>(sp) = a0;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // These discs enter their return/load block after the stack scratch store.
        if (guest)
            dispatchContinuation(e + 0x30u);
#endif
        const uint32_t loaded = ::ga2::at<uint32_t>(a0 - 4u);
        result = static_cast<int32_t>(loaded);
        if (guest)
            put32(2, loaded);
    }
    else
    {
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // Out-of-range branches resume at the JR, skipping the load block.
        if (guest)
            dispatchContinuation(e + 0x34u);
#endif
    }
    if (guest)
    {
        put32(29, add32(sp, 0x10u));
        branchReturn(e, 0x34u);
    }
    return result;
}

// orig zettai 0x002406c0, mugen-1 0x0025a2d0, mugen-2 0x00242170, eigou-1 0x00266fd0, eigou-2 0x0025b340; cluster
// C04966 Store the source word and, when requested, its 1/2 classification based on bit 0x80.
uint32_t Axl_C04966(::ga2::gptr<uint32_t> destination, uint32_t value, uint64_t classificationReg)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Axl_C04966;
    const bool guest = ctx && ctx->pc == e;
    // beqz a2 tests the whole register; the store goes through its low word.
    const ::ga2::gptr<uint32_t> classification(static_cast<uint32_t>(classificationReg));
    const uint32_t flag = value & 0x80u;
    if (guest)
        put64(7, flag);
    ::ga2::at<uint32_t>(destination.addr) = value;
    if (guest)
    {
        put32(2, 0);
        ctx->branch_pc = e + 4u;
        ctx->in_delay_slot = false;
    }
    if (classificationReg != 0u)
    {
        const uint32_t cls = flag ? 2u : 1u;
        ::ga2::at<uint32_t>(classification.addr) = cls;
        if (guest)
        {
            put32(3, 1);
            put32(2, 2);
            if (!flag)
                put64(2, 1);
        }
    }
    if (guest)
    {
        put32(2, 1);
        dispatchContinuation(e + 0x1cu);
        branchReturn(e, 0x1cu);
    }
    return 1;
}

// orig zettai 0x0017c970, mugen-1 0x001876a0, mugen-2 0x0017e410, eigou-1 0x0018b5e8, eigou-2 0x001881c0; cluster
// C02106 Add elapsed time to the object timer and clear its group when the active event's threshold is exceeded.
void Game_C02106(float elapsed, ::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Game_C02106;
    const bool guest = ctx && ctx->pc == e;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t acc = 0x9b4u, state = 0x9bcu, clear = 0x338u, baseClear = 0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t acc = 0xba4u, state = 0xbacu, clear = 0x398u, baseClear = 0xba0u;
#else
    constexpr uint32_t acc = 0xaa4u, state = 0xaacu, clear = 0x378u, baseClear = 0xaa0u;
#endif
    float old = ::ga2::at<float>(self.addr + acc);
    float next = FPU_ADD_S(old, elapsed);
    const uint32_t event = ::ga2::at<uint32_t>(self.addr + state);
    const int32_t mode = ::ga2::at<int32_t>(event + 4u);
    ::ga2::at<float>(self.addr + acc) = next;
    if (guest)
    {
        std::memcpy(&ctx->f[0], &old, 4);
        put32(2, 7);
        put32(5, event);
        std::memcpy(&ctx->f[1], &next, 4);
        put32(3, static_cast<uint32_t>(mode));
        ctx->branch_pc = e + 0x14u;
        ctx->in_delay_slot = false;
    }
    if (mode == 7)
    {
        const float threshold = ::ga2::at<float>(event + 0x18u);
        if (guest)
            std::memcpy(&ctx->f[0], &threshold, 4);
        const bool less = FPU_C_OLT_S(threshold, next);
        if (guest)
            ctx->fcr31 = less ? (ctx->fcr31 | 0x800000u) : (ctx->fcr31 & ~0x800000u);
        if (less)
        {
            ::ga2::at<uint32_t>(self.addr + clear) = 0;
            ::ga2::at<uint32_t>(self.addr + baseClear) = 0;
            ::ga2::at<uint32_t>(self.addr + acc) = 0;
            ::ga2::at<uint32_t>(self.addr + baseClear + 8u) = 0;
        }
    }
    if (guest)
        ctx->pc = low32(reg64(31));
}

// orig zettai 0x0021bce0, mugen-1 0x002357e8, mugen-2 0x0021d790, eigou-1 0x002424e8, eigou-2 0x00236858; cluster
// C04475 Hash signed bytes with the stock 997 multiplier and signed-shift finalization.
int32_t Common_C04475(::ga2::gptr<const char> text)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Common_C04475;
    const bool guest = ctx && ctx->pc == e;
    uint32_t ptr = text.addr;
    int32_t ch = static_cast<int8_t>(::ga2::at<uint8_t>(ptr));
    ++ptr;
    int32_t hash = 0;
    uint32_t mult = 0;
    int32_t accum = 0;
    if (guest)
    {
        put32(2, static_cast<uint32_t>(ch));
        put32(4, ptr);
        ctx->branch_pc = e + 8u;
        ctx->in_delay_slot = false;
        put64(3, 0);
    }
    if (ch != 0)
    {
        mult = 997u;
        if (guest)
        {
            put32(5, mult);
            if (dispatchContinuation(e + 0x18u))
            {
                ctx = ::ga2::g_env.ctx;
                ptr = low32(reg64(4));
                hash = static_cast<int32_t>(reg64(3));
                ch = static_cast<int32_t>(reg64(2));
                mult = low32(reg64(5));
            }
        }
    }
    if (ch != 0)
    {
        for (;;)
        {
            const int64_t product = static_cast<int64_t>(hash) * static_cast<int32_t>(mult);
            const uint32_t lo = static_cast<uint32_t>(product);
            if (guest)
            {
                ctx->lo = sx32(lo);
                ctx->hi = sx32(static_cast<uint32_t>(product >> 32));
                put32(6, lo);
            }
            hash = lo + static_cast<uint32_t>(ch);
            if (guest)
                put32(3, hash);
            ch = static_cast<int8_t>(::ga2::at<uint8_t>(ptr));
            if (guest)
                put32(2, static_cast<uint32_t>(ch));
            ++ptr;
            if (guest)
                put32(4, ptr);
            if (ch == 0)
                break;
            if (guest)
            {
                checkpoint(e, 0x2cu, 0x18u);
                ctx = ::ga2::g_env.ctx;
                ptr = low32(reg64(4));
                hash = static_cast<int32_t>(reg64(3));
                ch = static_cast<int32_t>(reg64(2));
                mult = low32(reg64(5));
                (void)mult;
            }
        }
    }
    if (guest)
        dispatchContinuation(e + 0x34u);
    const int32_t shifted = hash >> 5;
    const uint32_t result = hash + static_cast<uint32_t>(shifted);
    if (guest)
    {
        put32(3, hash);
        put32(2, static_cast<uint32_t>(shifted));
        ctx->branch_pc = e + 0x38u;
        ctx->in_delay_slot = false;
        put32(2, result);
        ctx->pc = low32(reg64(31));
    }
    return static_cast<int32_t>(result);
}

// orig zettai 0x00278e48, mugen-1 0x00294a48, mugen-2 0x0027a908, eigou-1 0x002a17c8, eigou-2 0x00295ac8; cluster
// C05964 Search the half-open word range; the source loads once at end before selecting the null result.
::ga2::gptr<const int32_t> Sce_kFindAddress_C05964(::ga2::gptr<const int32_t> first, ::ga2::gptr<const int32_t> end,
                                                   int64_t value)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Sce_kFindAddress_C05964;
    const bool guest = ctx && ctx->pc == e;
    uint32_t p = first.addr;
    uint64_t limit = end.addr;
    int32_t word = ::ga2::at<int32_t>(p);
    if (guest)
        put32(2, static_cast<uint32_t>(word));
    bool equal = guest ? (reg64(2) == reg64(6)) : (static_cast<int64_t>(word) == value); // beq compares the sign-extended word with the whole a2
    bool inRange = static_cast<uint64_t>(p) < limit;
    if (guest)
    {
        put64(2, inRange ? 1u : 0u);
        ctx->branch_pc = e + 4u;
        ctx->in_delay_slot = false;
    }
    if (equal)
    {
        if (!inRange)
            p = 0;
        if (guest)
        {
            if (!inRange)
                put64(4, 0);
            dispatchContinuation(e + 0x34u);
        }
    }
    else if (!inRange)
    {
        p = 0;
        if (guest)
        {
            ctx->branch_pc = e + 0x0cu;
            ctx->in_delay_slot = false;
            put64(4, 0);
            dispatchContinuation(e + 0x38u);
        }
    }
    else
    {
        // The entry block's addiu advances to the first scan block at +0x18.
        p += 4u;
        if (guest)
        {
            put32(4, p);
            if (dispatchContinuation(e + 0x18u))
            {
                ctx = ::ga2::g_env.ctx;
                p = low32(reg64(4));
                limit = reg64(5);
                value = static_cast<int32_t>(reg64(6));
            }
        }
        for (;;)
        {
            word = ::ga2::at<int32_t>(p);
            if (guest)
                put32(2, static_cast<uint32_t>(word));
            equal = guest ? (reg64(2) == reg64(6)) : (word == value);
            inRange = static_cast<uint64_t>(p) < limit;
            if (guest)
            {
                put64(2, inRange ? 1u : 0u);
                ctx->branch_pc = e + 0x1cu;
                ctx->in_delay_slot = false;
            }
            if (equal)
            {
                if (!inRange)
                    p = 0;
                if (guest)
                {
                    if (!inRange)
                        put64(4, 0);
                    dispatchContinuation(e + 0x34u);
                }
                break;
            }
            if (!inRange)
            {
                p = 0;
                if (guest)
                {
                    ctx->branch_pc = e + 0x2cu;
                    ctx->in_delay_slot = false;
                    put64(4, 0);
                    dispatchContinuation(e + 0x38u);
                }
                break;
            }
            p += 4u;
            if (guest)
            {
                put32(4, p);
                checkpoint(e, 0x24u, 0x18u);
                ctx = ::ga2::g_env.ctx;
                p = low32(reg64(4));
                limit = reg64(5);
                value = static_cast<int32_t>(reg64(6));
            }
        }
    }
    // A hit executes MOVZ in its own block before reaching the shared JR.
    if (guest && equal)
        dispatchContinuation(e + 0x38u);
    if (guest)
    {
        put32(4, p);
        ctx->branch_pc = e + 0x38u;
        ctx->in_delay_slot = false;
        put64(2, p);
        ctx->pc = low32(reg64(31));
    }
    return ::ga2::gptr<const int32_t>(p);
}

// orig zettai 0x00289fe0, mugen-1 0x002a6288, mugen-2 0x0028baf0, eigou-1 0x002b4028, eigou-2 0x002a7308; cluster
// C06356 Store VF0's aligned quadword three times, then install the disc's scalar identity fields.
void CSlgParticleObj_vfn_2_C06356(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_CSlgParticleObj_vfn_2_C06356;
    const bool guest = ctx && ctx->pc == e;
    const uint32_t a0 = guest ? low32(reg64(4)) : self.addr;
    const __m128i vf = ctx ? _mm_castps_si128(ctx->vu0_vf[0]) : _mm_set_epi32(0x3f800000, 0, 0, 0);
    store128(a0, vf);
    if (guest) put32(2, a0 + 0x10u);
    store128(a0 + 0x10u, vf);
    if (guest) put32(3, a0 + 0x20u);
    store128(a0 + 0x20u, vf);
    if (guest) put32(1, 0x3f800000u);
    const uint32_t one = 0x3f800000u;
#if GA2_DISC_IS(ZETTAI)
    if (guest) dispatchContinuation(e + 0x18u);
    ctx = ::ga2::g_env.ctx;
#endif
    if (guest) std::memcpy(&ctx->f[0], &one, 4);
    ::ga2::at<uint32_t>(a0 + 0x30u) = 0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    ::ga2::at<uint32_t>(a0 + 0x4cu) = one;
    ::ga2::at<uint32_t>(a0 + 0x34u) = one;
    ::ga2::at<uint32_t>(a0 + 0x38u) = 0;
    ::ga2::at<uint32_t>(a0 + 0x3cu) = one;
    ::ga2::at<uint32_t>(a0 + 0x40u) = 0;
    ::ga2::at<uint32_t>(a0 + 0x44u) = one;
    constexpr uint32_t jr = 0x38u, slot = 0x3cu, slotOff = 0x48u;
#else
    ::ga2::at<uint32_t>(a0 + 0x48u) = one;
#if GA2_DISC_IS(ZETTAI)
    if (guest) dispatchContinuation(e + 0x24u);
    ctx = ::ga2::g_env.ctx;
#endif
    ::ga2::at<uint32_t>(a0 + 0x34u) = one;
    ::ga2::at<uint32_t>(a0 + 0x38u) = 0;
    ::ga2::at<uint32_t>(a0 + 0x3cu) = one;
    ::ga2::at<uint32_t>(a0 + 0x40u) = 0;
    constexpr uint32_t jr = 0x34u, slot = 0x38u, slotOff = 0x44u;
#endif
    ::ga2::at<uint32_t>(a0 + slotOff) = one;
    if (!guest) return;
    ctx->branch_pc = e + jr;
    ctx->in_delay_slot = false;
    ctx->pc = low32(reg64(31));
    (void)slot;
}
GA2_END_DISC_NS
